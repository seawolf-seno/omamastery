#include "backend.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QProcess>
#include <QThread>
#include <QStandardPaths>
#include <QUrl>

#include "documents.h"
#include "finishstrong.h"
#include "studentnotes.h"
#include "connect/connect.h"
#include "samples.h"

Backend::Backend(const QString &root, QObject *parent) : QObject(parent), m_book(root) {
    // Agents often save several files in a row; one reload covers them all.
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(150);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_debounce.start(); });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_debounce.start(); });
    connect(&m_debounce, &QTimer::timeout, this, &Backend::reload);

    // The class that's "now" moves with the clock, so check once a minute.
    m_minute.setInterval(60 * 1000);
    connect(&m_minute, &QTimer::timeout, this, [this] {
        const int before = m_now.index;
        const QString text = m_now.text;
        m_now = Classbook::now(m_classes, m_schedule, clock());
        if (m_now.index != before || m_now.text != text)
            emit changed();
    });
    m_minute.start();
    reload();
}

QDateTime Backend::clock() const {
    return m_fixedClock.isValid() ? m_fixedClock : QDateTime::currentDateTime();
}

void Backend::setClock(const QDateTime &when) {
    m_fixedClock = when;
    // A new "now" means opening the class happening then, as a fresh start would.
    m_currentId.clear();
    reload();
}

void Backend::reload() {
    m_error.clear();
    m_schedule = Schedule();
    if (m_book.exists()) {
        QString scheduleError;
        if (!m_schedule.load(m_book.schedulePath(), &scheduleError))
            m_error = scheduleError;
    }
    m_classes = m_book.loadClasses();
    m_today = clock().date();
    m_now = Classbook::now(m_classes, m_schedule, clock());

    // Stay on the class the teacher was looking at; otherwise open the one
    // that's happening now (or next), then the first.
    int index = -1;
    for (int i = 0; i < m_classes.size(); ++i)
        if (m_classes[i].id == m_currentId)
            index = i;
    if (index < 0)
        index = m_now.index >= 0 ? m_now.index : (m_classes.isEmpty() ? -1 : 0);
    m_current = index;
    m_currentId = index >= 0 ? m_classes[index].id : QString();
    if (m_error.isEmpty() && index >= 0)
        m_error = m_classes[index].error;

    loadCurrentFiles();
    rearmWatcher();
    emit changed();
}

void Backend::loadCurrentFiles() {
    m_mastery.clear();
    m_levelNotes.clear();
    m_notes.clear();
    loadStruggles();
    if (m_current < 0)
        return;
    const QString dir = m_classes[m_current].dir;
    m_mastery = Classbook::loadMastery(dir + "/mastery.csv");
    m_levelNotes = Classbook::loadMasteryNotes(dir + "/mastery.csv");
    QFile notes(dir + "/notes.md");
    if (notes.open(QIODevice::ReadOnly))
        m_notes = QString::fromUtf8(notes.readAll().left(200 * 1024));
}

void Backend::rearmWatcher() {
    const auto paths = m_watcher.files() + m_watcher.directories();
    if (!paths.isEmpty())
        m_watcher.removePaths(paths);
    // Editors and agents replace files rather than writing in place, which
    // drops a file watch, so watch the folders too and re-arm on every reload.
    QStringList watch{QFileInfo(m_book.root()).absolutePath()};
    if (QFileInfo::exists(m_book.root()))
        watch << m_book.root() << m_book.schedulePath();
    for (const auto &info : m_classes) {
        watch << info.dir;
        for (const char *name : {"class.toml", "plan.toml", "ideas.toml", "mastery.csv", "notes.md", "struggles.md", "struggles-summary.md"}) {
            const QString path = info.dir + "/" + name;
            if (QFileInfo::exists(path))
                watch << path;
        }
    }
    watch.removeDuplicates();
    watch.removeIf([](const QString &path) { return !QFileInfo::exists(path); });
    if (!watch.isEmpty())
        m_watcher.addPaths(watch);
}

QVariantList Backend::classes() const {
    QVariantList list;
    for (int i = 0; i < m_classes.size(); ++i) {
        const auto &info = m_classes[i];
        list.append(QVariantMap{{"id", info.id},
                                {"name", info.name},
                                {"day", info.day},
                                {"block", info.block},
                                {"sample", info.sample},
                                {"isNow", i == m_now.index && m_now.status == NowInfo::Now},
                                {"isNext", i == m_now.index && m_now.status == NowInfo::Next}});
    }
    return list;
}

QVariantMap Backend::current() const {
    if (m_current < 0)
        return {};
    const auto &info = m_classes[m_current];
    QVariantList ideas;
    for (const auto &idea : info.ideas)
        ideas.append(QVariantMap{{"name", idea.name}, {"description", idea.description}, {"joint", idea.joint}});
    return QVariantMap{{"id", info.id},
                       {"name", info.name},
                       {"day", info.day},
                       {"block", info.block},
                       {"room", info.room},
                       {"sample", info.sample},
                       {"dir", info.dir},
                       {"ideas", ideas},
                       {"hasLongRangePlan", !QDir(info.dir).entryList({"long-range-plan.*"}, QDir::Files).isEmpty()}};
}

QStringList Backend::students() const {
    return m_current < 0 ? QStringList() : m_classes[m_current].students;
}

QVariantList Backend::objectives() const {
    QVariantList list;
    if (m_current < 0)
        return list;
    const QDate week = Classbook::weekStart(m_today);
    const auto &info = m_classes[m_current];
    QHash<QString, QString> joints;
    for (const auto &idea : info.ideas)
        joints.insert(idea.name, idea.joint);
    for (const auto &objective : info.objectives) {
        list.append(QVariantMap{
            {"id", objective.id},
            {"title", objective.title},
            {"idea", objective.idea},
            {"group", objective.group},
            {"joint", joints.value(objective.idea)},
            {"week", objective.week.isValid() ? objective.week.toString(Qt::ISODate) : QString()},
            {"weekLabel", objective.week.isValid() ? objective.week.toString("MMM d") : QStringLiteral("Not scheduled")},
            {"taught", objective.week.isValid() && objective.week <= week},
            {"thisWeek", objective.week == week}});
    }
    return list;
}

QVariantMap Backend::levelNotes() const {
    QVariantMap map;
    for (auto it = m_levelNotes.begin(); it != m_levelNotes.end(); ++it) {
        QString key = it.key();
        key.replace(QChar(0x1f), '|');
        map.insert(key, it.value());
    }
    return map;
}

int Backend::fillObjective(const QString &objective, const QString &level) {
    if (m_current < 0 || !Classbook::levels().contains(level))
        return 0;
    QVector<Classbook::MasteryRow> rows;
    for (const auto &student : m_classes[m_current].students)
        if (!m_mastery.contains(Classbook::masteryKey(student, objective)))
            rows.append({student, objective, level, QStringLiteral("Set for the whole objective in OmaMastery")});
    if (rows.isEmpty()) {
        say(tr("Everyone already has a level for this objective."));
        return 0;
    }
    QString error;
    if (!Classbook::appendMasteryRows(m_classes[m_current].dir + "/mastery.csv", clock().date(), rows, &error)) {
        say(error);
        return 0;
    }
    for (const auto &row : rows) {
        m_mastery.insert(Classbook::masteryKey(row.student, objective), level);
        m_levelNotes.insert(Classbook::masteryKey(row.student, objective),
                            row.evidence + " · " + clock().date().toString("MMM d"));
    }
    say(tr("Set %n empty cells to %1", nullptr, int(rows.size())).arg(tr(level.toUtf8().constData())));
    emit changed();
    return int(rows.size());
}

QVariantMap Backend::groupLevels() const {
    QVariantMap map;
    if (m_current < 0)
        return map;
    const QDate week = Classbook::weekStart(m_today);
    const auto &info = m_classes[m_current];
    for (const auto &student : info.students) {
        QHash<QString, QStringList> byGroup;
        for (const auto &o : info.objectives)
            if (!o.group.isEmpty() && o.week.isValid() && o.week <= week)
                byGroup[o.group] << m_mastery.value(Classbook::masteryKey(student, o.id));
        for (auto it = byGroup.begin(); it != byGroup.end(); ++it) {
            const QString level = Classbook::rollUp(it.value());
            if (!level.isEmpty())
                map.insert(student + "|" + it.key(), level);
        }
    }
    return map;
}

QVariantMap Backend::studentReport(const QString &student) const {
    QVariantMap report;
    if (m_current < 0)
        return report;
    const auto &info = m_classes[m_current];
    const QDate week = Classbook::weekStart(m_today);
    const QStringList &names = Classbook::levels();
    const int proficient = names.indexOf("Proficient");

    struct Taught {
        const Objective *objective;
        QString level;
    };
    QVector<Taught> taught;
    QStringList groupOrder;
    QHash<QString, QVariantList> groupRows;
    QHash<QString, QStringList> groupLevels;
    QVariantList comingUp;
    for (const auto &o : info.objectives) {
        const bool isTaught = o.week.isValid() && o.week <= week;
        if (!isTaught) {
            if (comingUp.size() < 3 && o.week.isValid())
                comingUp.append(QVariantMap{{"id", o.id}, {"title", o.title}, {"group", o.group},
                                            {"weekLabel", o.week.toString("MMM d")}});
            continue;
        }
        const QString level = m_mastery.value(Classbook::masteryKey(student, o.id));
        taught.append({&o, level});
        if (!groupOrder.contains(o.group))
            groupOrder << o.group;
        groupRows[o.group].append(QVariantMap{
            {"id", o.id}, {"title", o.title}, {"level", level},
            {"note", m_levelNotes.value(Classbook::masteryKey(student, o.id))},
            {"weekLabel", o.week.toString("MMM d")}});
        groupLevels[o.group] << level;
    }
    // Ungrouped objectives go last, under "Other objectives".
    if (groupOrder.removeAll(QString()) > 0)
        groupOrder << QString();
    QVariantList groups;
    for (const auto &g : groupOrder)
        groups.append(QVariantMap{{"name", g}, {"level", Classbook::rollUp(groupLevels.value(g))},
                                  {"objectives", groupRows.value(g)}});

    // Next steps: the same rule as Finish Strong cards (finishstrong.h).
    QVariantList unassessed;
    int assessed = 0;
    int atProficient = 0;
    for (const auto &t : taught) {
        const int i = names.indexOf(t.level);
        if (i < 0) {
            unassessed.append(QVariantMap{{"id", t.objective->id}, {"title", t.objective->title}, {"group", t.objective->group}});
            continue;
        }
        ++assessed;
        if (i >= proficient)
            ++atProficient;
    }
    const FinishStrong::NextSteps next = FinishStrong::nextSteps(info, m_mastery, m_today, student);
    auto stepList = [](const QVector<FinishStrong::Step> &steps) {
        QVariantList list;
        for (const auto &s : steps)
            list.append(QVariantMap{{"id", s.id}, {"title", s.title}, {"group", s.group},
                                    {"level", s.level}, {"target", s.target}});
        return list;
    };
    const QVariantList focus = stepList(next.focus);
    const QVariantList stretch = stepList(next.stretch);

    report.insert("name", student);
    report.insert("groups", groups);
    report.insert("focus", focus);
    report.insert("stretch", stretch);
    report.insert("unassessed", unassessed);
    report.insert("comingUp", comingUp);
    report.insert("taught", taught.size());
    report.insert("assessed", assessed);
    report.insert("proficient", atProficient);
    return report;
}

QVariantMap Backend::levels() const {
    QVariantMap map;
    for (auto it = m_mastery.begin(); it != m_mastery.end(); ++it) {
        // QML can't use the 0x1f separator comfortably; it reads "student|objective".
        QString key = it.key();
        key.replace(QChar(0x1f), '|');
        map.insert(key, it.value());
    }
    return map;
}

void Backend::selectClass(int index) {
    if (index < 0 || index >= m_classes.size() || index == m_current)
        return;
    m_current = index;
    m_currentId = m_classes[index].id;
    m_error = m_classes[index].error;
    loadCurrentFiles();
    emit changed();
}

void Backend::selectClassId(const QString &id) {
    for (int i = 0; i < m_classes.size(); ++i)
        if (m_classes[i].id == id)
            selectClass(i);
}

void Backend::goToNow() {
    if (m_now.index >= 0)
        selectClass(m_now.index);
}

void Backend::setLevel(const QString &student, const QString &objective, const QString &level) {
    if (m_current < 0)
        return;
    QString error;
    if (!Classbook::appendMastery(m_classes[m_current].dir + "/mastery.csv", clock().date(), student, objective,
                                  level, QStringLiteral("Set in OmaMastery"), &error)) {
        say(error);
        return;
    }
    // Shown right away; the file watcher confirms it a moment later.
    m_mastery.insert(Classbook::masteryKey(student, objective), level);
    m_levelNotes.insert(Classbook::masteryKey(student, objective),
                        QStringLiteral("Set in OmaMastery · ") + clock().date().toString("MMM d"));
    emit changed();
}

void Backend::cycleLevel(const QString &student, const QString &objective, int step) {
    const auto &names = Classbook::levels();
    const QString now = m_mastery.value(Classbook::masteryKey(student, objective));
    int index = names.indexOf(now);
    // An empty cell steps to the first real judgment, not past it.
    index = index < 0 ? (step > 0 ? 1 : 0) : qBound(0, index + step, int(names.size()) - 1);
    setLevel(student, objective, names[index]);
}

QString Backend::agentPrompt(const QString &kind, const ClassInfo &info) {
    const QString intro = QStringLiteral(
        "I'm a teacher. You're in the folder for my class \"%1\" inside ~/Classes. "
        "Read ../AGENTS.md first and follow its rules. ").arg(info.name);
    // A real class: the agent works from the course plan only, never from
    // the roster, the mastery log or the teacher's notes about students.
    const QString plans = QStringLiteral(
        "the long-range plan (long-range-plan.*), the syllabus (syllabus*) and canvas-plan.md if they're here; "
        "for a .docx, read its .md copy");
    if (!info.sample) {
        const QString fence = QStringLiteral("This is a real class: never open roster.toml, mastery.csv or notes.md. ");
        if (kind == "space")
            return intro + fence + QStringLiteral(
                "Read %1, ideas.toml, plan.toml and ../schedule.toml. Space the learning objectives across the semester "
                "in plan.toml: one week per objective unless a topic needs more, skip days off, leave the week before "
                "finals for review, and tie every objective to a core idea. Show me the proposed schedule as a short "
                "list before you save it.").arg(plans);
        if (kind == "objectives")
            return intro + fence + QStringLiteral(
                "Read %1, ideas.toml and plan.toml. If ideas.toml is empty, draft the course's core ideas first. Then "
                "draft clear learning objectives for the units plan.toml doesn't cover yet (or turn its draft rows from "
                "Canvas modules into objectives), each one a thing a student can do, tied to a core idea. Keep existing "
                "ids. Show them to me before saving.").arg(plans);
        return intro + fence + QStringLiteral(
            "Read plan.toml and ideas.toml. Look at this week's and last week's objectives. Suggest two or three "
            "small, concrete next steps for this week: what to reteach, what practice or extension to give, and "
            "connections to other subjects through the core ideas' joints. Tell me them in a few lines; I'll decide "
            "which students they're for.");
    }
    if (kind == "space")
        return intro + QStringLiteral(
            "Then read the long-range plan in this folder (long-range-plan.*), ideas.toml, plan.toml and "
            "../schedule.toml. Space the learning objectives across the semester in plan.toml: one week per "
            "objective unless a topic needs more, skip days off, leave the week before finals for review, and "
            "tie every objective to a core idea. Show me the proposed schedule as a short list before you save it.");
    if (kind == "objectives")
        return intro + QStringLiteral(
            "Then read the long-range plan (long-range-plan.*) and ideas.toml. Draft clear learning objectives "
            "for the units that plan.toml doesn't cover yet, each one a thing a student can do, tied to a core "
            "idea. Show them to me before adding them to plan.toml.");
    return intro + QStringLiteral(
        "Then read plan.toml, mastery.csv, notes.md and struggles-summary.md if it's there (what students "
        "said they're stuck on this week). Look at this week's and last week's objectives and where students are. Suggest two or three small, concrete next steps for this week: what to reteach, "
        "which groups to pull together, what practice or extension to give, and connections to other "
        "subjects through the core ideas' joints. Add them to the top of notes.md under today's date, "
        "then tell me in a few lines what you added.");
}

void Backend::askAgent(const QString &kind) {
    if (m_current < 0)
        return;
    const auto &info = m_classes[m_current];
    const QString omarchy = QStandardPaths::findExecutable("omarchy");
    if (omarchy.isEmpty()) {
        say(tr("Omarchy's agent launcher isn't installed, so there's no agent to open."));
        return;
    }
    // Word plans get a Markdown copy first, so any agent can read them.
    Documents::convertForAgents(info.dir);
    // Started in the class folder, so the agent sees this class's files first.
    if (!QProcess::startDetached(omarchy, {"agent", "prompt", agentPrompt(kind, info)}, info.dir))
        say(tr("Couldn't start your agent."));
    else
        say(tr("Opened your agent in %1").arg(QDir::home().relativeFilePath(info.dir).prepend("~/")));
}

void Backend::openFolder() {
    const QString dir = m_current >= 0 ? m_classes[m_current].dir : m_book.root();
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void Backend::setUpSample() {
    QString report;
    QString error;
    if (!Samples::init(m_book.root(), true, &report, &error)) {
        say(error);
        return;
    }
    reload();
    say(tr("Set up sample classes in %1").arg(m_book.root()));
}

bool Backend::archiveClass(const QString &id) {
    QString movedTo, error;
    const QString name = [&] {
        for (const auto &info : m_classes)
            if (info.id == id)
                return info.name;
        return id;
    }();
    if (!m_book.archiveClass(id, &movedTo, &error)) {
        say(error);
        return false;
    }
    reload();
    say(tr("Archived %1 in %2").arg(name, QDir::home().relativeFilePath(movedTo).prepend("~/")));
    return true;
}

bool Backend::deleteClass(const QString &id) {
    QString error;
    QString name = id;
    for (const auto &info : m_classes)
        if (info.id == id)
            name = info.name;
    if (!m_book.deleteClass(id, &error)) {
        say(error);
        return false;
    }
    reload();
    say(tr("Moved %1 to the Trash").arg(name));
    return true;
}

void Backend::say(const QString &text) {
    m_status = text;
    emit statusChanged();
}

// ---- Finish Strong ----

namespace {
QString canvasToken() {
    const QString fromEnv = qEnvironmentVariable("OMAMASTERY_CANVAS_TOKEN");
    return fromEnv.isEmpty() ? Connect::Secrets::load("canvas") : fromEnv;
}
} // namespace

QVariantMap Backend::finishStrongPreview(const QString &when, const QString &note) const {
    QVariantMap preview;
    if (m_current < 0)
        return preview;
    const auto &info = m_classes[m_current];
    const auto cards = FinishStrong::cards(info, m_today);
    const auto counts = FinishStrong::count(cards);
    const FinishStrong::Options options{when, note};
    QString example;
    for (const auto &card : cards)
        if (card.kind != FinishStrong::Card::NoLevels) {
            example = FinishStrong::message(info, card, options);
            break;
        }
    preview.insert("cards", counts.cards());
    preview.insert("focus", counts.focus);
    preview.insert("stretch", counts.stretch);
    preview.insert("extending", counts.extending);
    preview.insert("noLevels", counts.noLevels);
    preview.insert("withCanvas", counts.withCanvas);
    preview.insert("sample", info.sample);
    preview.insert("canvas", !Connect::Settings::load().canvasUrl.isEmpty());
    preview.insert("subject", FinishStrong::subject(info));
    preview.insert("example", example);
    return preview;
}

bool Backend::printFinishStrong(const QString &when, const QString &note) {
    if (m_current < 0)
        return false;
    const auto &info = m_classes[m_current];
    const auto cards = FinishStrong::cards(info, m_today);
    QString error;
    const QString path = FinishStrong::writePrintable(info, cards, {when, note}, &error);
    if (path.isEmpty()) {
        say(tr("Couldn't make the cards: %1").arg(error));
        return false;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    say(tr("Opened %n card(s) to print. The file goes away when you log out.", nullptr,
           FinishStrong::count(cards).cards()));
    return true;
}

void Backend::sendFinishStrong(const QString &when, const QString &note) {
    if (m_current < 0 || m_sending)
        return;
    const ClassInfo info = m_classes[m_current];
    const auto cards = FinishStrong::cards(info, m_today);
    const QString url = Connect::Settings::load().canvasUrl;
    const FinishStrong::Options options{when, note};
    m_sending = true;
    emit sendingChanged();
    say(tr("Sending in Canvas…"));

    auto result = std::make_shared<FinishStrong::SendResult>();
    QThread *worker = QThread::create([this, info, cards, url, options, result] {
        *result = FinishStrong::send(url, canvasToken(), info, cards, options, [this](int done, int total) {
            QMetaObject::invokeMethod(this, [this, done, total] {
                say(tr("Sending in Canvas… %1 of %2").arg(done).arg(total));
            }, Qt::QueuedConnection);
        });
    });
    connect(worker, &QThread::finished, this, [this, worker, result] {
        worker->deleteLater();
        m_sending = false;
        emit sendingChanged();
        QString text = tr("Sent %n message(s) in Canvas", nullptr, result->sent);
        if (result->skipped)
            text += tr("; %n skipped (no levels yet, or no Canvas id)", nullptr, result->skipped);
        if (result->failed)
            text += tr("; %n failed: %1", nullptr, result->failed).arg(result->error);
        else if (result->sent == 0 && !result->error.isEmpty())
            text = result->error;
        say(text + ".");
    });
    worker->start();
}

// ---- Student notes ----

QString Backend::addStudentNote(const QString &student, const QString &text) {
    if (m_current < 0)
        return tr("Pick a class first.");
    QString error;
    const QString path = StudentNotes::add(m_book.root(), student, m_classes[m_current].name, m_today, text, &error);
    if (path.isEmpty())
        return error;
    say(tr("Note saved for %1.").arg(student));
    emit notesChanged();
    return {};
}

QVariantList Backend::studentNotes(const QString &student) const {
    QVariantList list;
    for (const auto &note : StudentNotes::read(StudentNotes::pathFor(m_book.root(), student)))
        list.append(QVariantMap{{"date", note.date.toString(Qt::ISODate)},
                                {"dateLabel", QLocale().toString(note.date, "MMM d")},
                                {"className", note.className},
                                {"text", note.text}});
    return list;
}

QVariantMap Backend::studentNotesPlace(const QString &student) const {
    const QString path = StudentNotes::pathFor(m_book.root(), student);
    const bool locker = !StudentNotes::teacherLocker().isEmpty();
    QString shown = path;
    const QString home = QDir::homePath();
    if (shown.startsWith(home + "/"))
        shown = "~" + shown.mid(home.size());
    return {{"path", path}, {"shown", shown}, {"locker", locker}};
}

void Backend::loadStruggles() {
    // A mastery click rewrites mastery.csv and reloads the class; the wall
    // is worked out again only when something it shows could have changed.
    const ClassInfo *info = m_current >= 0 ? &m_classes[m_current] : nullptr;
    const QDate today = clock().date();
    QString stamp;
    if (info) {
        const QFileInfo posts(Struggles::path(info->dir)), summary(Struggles::summaryPath(info->dir));
        stamp = QStringList{info->dir, today.toString(Qt::ISODate),
                            QString::number(posts.lastModified().toMSecsSinceEpoch()), QString::number(posts.size()),
                            QString::number(summary.lastModified().toMSecsSinceEpoch()), QString::number(summary.size()),
                            Struggles::aiAllowed(*info) ? "ai" : "code", QString::number(info->objectives.size())}
                    .join('|');
    }
    if (stamp == m_strugglesStamp)
        return;
    m_strugglesStamp = stamp;
    m_struggles.clear();
    if (!info) {
        emit strugglesChanged();
        return;
    }

    const QVector<Struggles::Post> all = Struggles::read(info->dir);
    const QDateTime last = Struggles::lastSummary(info->dir);
    const auto d = Struggles::digest(*info, all, today, last);
    QVariantList posts;
    const QLocale locale;
    for (const auto &post : all) {
        const QDate date = post.when.date();
        const QString day = date == today ? tr("Today")
                            : date == today.addDays(-1) ? tr("Yesterday")
                            : locale.toString(date, QStringLiteral("ddd MMM d"));
        posts.append(QVariantMap{{"day", day},
                                 {"time", locale.toString(post.when.time(), QLocale::ShortFormat)},
                                 {"text", post.text},
                                 {"forTeacher", Struggles::needsTeacher(post.text)},
                                 {"fresh", !last.isValid() || post.when > last}});
    }

    QString summary;
    QFile file(Struggles::summaryPath(info->dir));
    if (file.open(QIODevice::ReadOnly)) {
        summary = QString::fromUtf8(file.readAll().left(200 * 1024));
        // The marker line is for OmaMastery and the title repeats the class
        // name; the rest is shown as Markdown, with nothing in it that could
        // load or run: no images, no HTML.
        if (summary.startsWith(QStringLiteral("<!--")))
            summary = summary.mid(summary.indexOf('\n') + 1);
        if (summary.startsWith(QStringLiteral("# ")))
            summary = summary.mid(summary.indexOf('\n') + 1).trimmed();
        summary.replace('&', QStringLiteral("&amp;")).replace('<', QStringLiteral("&lt;"))
            .replace(QStringLiteral("!["), QStringLiteral("["));
    }

    m_struggles = QVariantMap{
        {"posts", posts},
        {"week", d.total},
        {"fresh", d.fresh},
        {"forTeacher", int(d.forTeacher.size())},
        {"summary", summary},
        {"summaryWhen", last.isValid() ? locale.toString(last, QStringLiteral("ddd MMM d, h:mm ap")) : QString()},
        {"ai", Struggles::aiAllowed(*info)},
        {"sample", info->sample}};
    emit strugglesChanged();
}

bool Backend::morningOn() const {
    // Asked of systemd once, in the background, so a slow systemctl never
    // holds up the window; the switch shows off until the answer comes.
    if (m_morning < 0 && !m_morningBusy) {
        m_morningBusy = true;
        auto *self = const_cast<Backend *>(this);
        QThread *worker = QThread::create([self] {
            const bool on = Struggles::morningEnabled();
            QMetaObject::invokeMethod(self, [self, on] {
                self->m_morning = on ? 1 : 0;
                self->m_morningBusy = false;
                emit self->morningChanged();
            }, Qt::QueuedConnection);
        });
        connect(worker, &QThread::finished, worker, &QObject::deleteLater);
        worker->start();
    }
    return m_morning == 1;
}

void Backend::setMorningOn(bool on) {
    if (m_morningBusy)
        return;
    m_morningBusy = true;
    QThread *worker = QThread::create([this, on] {
        QString error;
        const bool ok = Struggles::setMorning(on, &error);
        QMetaObject::invokeMethod(this, [this, on, ok, error] {
            m_morningBusy = false;
            if (!ok) {
                say(error);
            } else {
                m_morning = on ? 1 : 0;
                say(on ? tr("Struggle wall summaries are on: 6:30 each weekday morning, for every class with posts.")
                       : tr("Struggle wall summaries are off."));
            }
            emit morningChanged();
        }, Qt::QueuedConnection);
    });
    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    worker->start();
}

void Backend::summarizeStruggles() {
    if (m_current < 0 || m_summarizer)
        return;
    const auto &info = m_classes[m_current];
    // The same command the morning timer runs, so the app never waits on the agent.
    m_summarizer = new QProcess(this);
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("OMAMASTERY_HOME", m_book.root());
    m_summarizer->setProcessEnvironment(env);
    const QString name = info.name;
    connect(m_summarizer, &QProcess::finished, this, [this, name](int code, QProcess::ExitStatus status) {
        const bool ok = status == QProcess::NormalExit && code == 0;
        const QString output = QString::fromUtf8(m_summarizer->readAllStandardOutput());
        m_summarizer->deleteLater();
        m_summarizer = nullptr;
        emit summarizingChanged();
        say(!ok ? tr("Couldn't write the summary for %1.").arg(name)
            : output.contains("summary by your agent") ? tr("Your agent summarized %1's struggle wall.").arg(name)
                                                       : tr("Summarized %1's struggle wall (worked out by code).").arg(name));
        reload();
    });
    m_summarizer->start(QCoreApplication::applicationFilePath(), {"struggles", info.id, "--summarize"});
    emit summarizingChanged();
    say(Struggles::aiAllowed(info) ? tr("Your agent is reading %1's posts…").arg(name)
                                   : tr("Summarizing %1's posts…").arg(name));
}
