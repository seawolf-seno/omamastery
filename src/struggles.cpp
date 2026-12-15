#include "struggles.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QLocale>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>
#include <utility>
#include <toml++/toml.hpp>

#include "connect/connect.h"

namespace Struggles {
namespace {

const QFileDevice::Permissions ownerFile = QFileDevice::ReadOwner | QFileDevice::WriteOwner;
const QString kMarker = QStringLiteral("<!-- omamastery:struggles ");

QString readAll(const QString &path, qint64 limit = 4 * 1024 * 1024) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.read(limit));
}

const QRegularExpression &postLine() {
    static const QRegularExpression re(QStringLiteral(R"(^- (\d{4}-\d{2}-\d{2}) (\d{2}:\d{2}) · (.+)$)"));
    return re;
}

// Words too common in "I'm stuck" posts, or in objective titles, to say what
// a post is about.
const QSet<QString> &stopWords() {
    static const QSet<QString> words{
        "the", "and", "for", "are", "but", "not", "you", "all", "any", "can", "had", "her", "was", "one", "our",
        "out", "day", "get", "has", "him", "his", "how", "man", "new", "now", "old", "see", "two", "way", "who",
        "did", "its", "let", "put", "say", "she", "too", "use", "that", "with", "have", "this", "will", "your",
        "from", "they", "know", "want", "been", "good", "much", "some", "time", "very", "when", "come", "here",
        "just", "like", "long", "make", "many", "more", "only", "over", "such", "take", "than", "them", "well",
        "were", "what", "why", "into", "about", "after", "again", "because", "before", "being", "could", "does",
        "doesn", "don", "dont", "didn", "isn", "still", "really", "understand", "confused", "confusing", "lost",
        "stuck", "help", "hard", "idea", "ideas", "which", "where", "there", "their", "then", "these", "those",
        "would", "should", "thing", "things", "stuff", "class", "problem", "problems", "question", "questions",
        "work", "works", "working", "explain", "write", "need", "keep", "everything", "anything", "something",
        "each", "every", "across", "through", "under", "while", "between", "same", "other", "also", "yet", "ever", "never", "always", "sure",
        "think", "thought", "tell", "told", "said", "last", "next", "first", "part", "whole", "real", "able"};
    return words;
}

QString stem(QString word) {
    for (const char *suffix : {"ing", "ed", "es", "s"}) {
        const QString s = QString::fromLatin1(suffix);
        if (word.endsWith(s) && word.size() - s.size() >= 3) {
            word.chop(s.size());
            break;
        }
    }
    return word;
}

// The meaningful words of a text, stemmed, each once, in order. With
// `surface`, each stem's word as first written, for showing to people.
QStringList words(const QString &text, QHash<QString, QString> *surface = nullptr) {
    static const QRegularExpression split(QStringLiteral("[^a-z0-9]+"));
    QStringList out;
    for (const QString &raw : text.toLower().replace(QStringLiteral("'"), QString()).split(split, Qt::SkipEmptyParts)) {
        if (raw.size() < 3 || stopWords().contains(raw))
            continue;
        const QString word = stem(raw);
        if (!stopWords().contains(word) && !out.contains(word)) {
            out.append(word);
            if (surface && !surface->contains(word))
                surface->insert(word, raw);
        }
    }
    return out;
}

QString dateLabel(const QDate &date) {
    return QLocale(QLocale::English).toString(date, QStringLiteral("dddd, MMMM d, yyyy"));
}

QString postLabel(const Post &post) {
    return post.when.toString(QStringLiteral("yyyy-MM-dd HH:mm"));
}

// A post quoted in the summary: plain words, so nothing in it reads as a
// link, image or heading.
QString quoted(const QString &text) {
    static const QRegularExpression markup(QStringLiteral(R"([\[\]<>`*_#!|\\])"));
    QString clean = QString(text).replace(markup, QStringLiteral(" ")).simplified();
    return QStringLiteral("\"%1\"").arg(clean);
}

bool writeOwnerOnly(const QString &path, const QByteArray &bytes, QString *error) {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        *error = file.errorString();
        return false;
    }
    file.setPermissions(ownerFile);
    file.write(bytes);
    if (!file.commit()) {
        *error = file.errorString();
        return false;
    }
    QFile::setPermissions(path, ownerFile);
    return true;
}

// Objectives taught up to this week, oldest first.
QVector<Objective> taughtObjectives(const ClassInfo &info, const QDate &today) {
    const QDate week = Classbook::weekStart(today);
    QVector<Objective> taught;
    for (const auto &objective : info.objectives)
        if (objective.week.isValid() && objective.week <= week)
            taught.append(objective);
    std::stable_sort(taught.begin(), taught.end(), [](const Objective &a, const Objective &b) { return a.week < b.week; });
    return taught;
}

} // namespace

QString path(const QString &classDir) {
    return classDir + "/struggles.md";
}

QString summaryPath(const QString &classDir) {
    return classDir + "/struggles-summary.md";
}

QString cleanText(const QString &text) {
    static const QRegularExpression control(QStringLiteral("[\\x00-\\x1f\\x7f]+"));
    QString clean = QString(text).replace(control, QStringLiteral(" ")).simplified();
    clean.replace(QStringLiteral("<!--"), QStringLiteral("<! --"));
    return clean.left(500).trimmed();
}

bool add(const QString &classDir, const QDateTime &when, const QString &text, QString *error) {
    const QString post = cleanText(text);
    if (post.isEmpty()) {
        *error = QStringLiteral("Nothing to post.");
        return false;
    }
    if (!QFileInfo(classDir).isDir()) {
        *error = QStringLiteral("No class folder %1").arg(classDir);
        return false;
    }
    const QString file = path(classDir);
    QString body = readAll(file);
    if (body.isEmpty())
        body = QStringLiteral(
            "# Struggle wall\n\n"
            "Anonymous posts from students about what they're stuck on, oldest first.\n"
            "No names are kept. OmaMastery reads this file; delete a line to remove a post.\n\n");
    if (!body.endsWith('\n'))
        body += '\n';
    body += QStringLiteral("- %1 · %2\n").arg(when.toString(QStringLiteral("yyyy-MM-dd HH:mm")), post);
    return writeOwnerOnly(file, body.toUtf8(), error);
}

QVector<Post> read(const QString &classDir) {
    QVector<Post> posts;
    for (const QString &line : readAll(path(classDir)).split('\n')) {
        const auto m = postLine().match(line.trimmed());
        if (!m.hasMatch())
            continue;
        const QDateTime when(QDate::fromString(m.captured(1), Qt::ISODate),
                             QTime::fromString(m.captured(2), QStringLiteral("HH:mm")));
        if (when.isValid())
            posts.append({when, m.captured(3).trimmed()});
    }
    std::reverse(posts.begin(), posts.end());
    std::stable_sort(posts.begin(), posts.end(), [](const Post &a, const Post &b) { return a.when > b.when; });
    return posts;
}

bool needsTeacher(const QString &text) {
    static const QRegularExpression worry(
        QStringLiteral(R"(\b(kill(ing)? myself|suicid\w*|self[- ]?harm\w*|hurt(ing)? myself|cut(ting)? myself|)"
                       R"(want(ed)? to die|wanna die|end it all|no reason to live|abus\w*|hits? me|hitting me|)"
                       R"(touch(es|ed)? me|unsafe|not safe|scared to go home|afraid to go home|bull(y|ied|ying)|)"
                       R"(harass\w*|threat\w*|nobody cares|no one cares|hate myself|panic attacks?|can'?t stop crying)\b)"),
        QRegularExpression::CaseInsensitiveOption);
    return worry.match(text).hasMatch();
}

QVector<Post> window(const QVector<Post> &posts, const QDate &today) {
    QVector<Post> recent;
    for (const auto &post : posts)
        if (post.when.date() <= today && post.when.date() > today.addDays(-7))
            recent.append(post);
    return recent;
}

QDateTime lastSummary(const QString &classDir) {
    const QString head = readAll(summaryPath(classDir), 4096);
    const int at = head.indexOf(kMarker);
    if (at < 0)
        return {};
    const int end = head.indexOf(QStringLiteral(" -->"), at);
    return QDateTime::fromString(head.mid(at + kMarker.size(), end - at - kMarker.size()).trimmed(), Qt::ISODate);
}

Digest digest(const ClassInfo &info, const QVector<Post> &posts, const QDate &today, const QDateTime &since) {
    Digest d;
    const QVector<Objective> objectives = taughtObjectives(info, today);
    QVector<QStringList> objectiveWords;
    for (const auto &objective : objectives)
        objectiveWords.append(words(objective.title + " " + QString(objective.id).replace('-', ' ') + " " + objective.group));

    QHash<QString, int> themeIndex;
    Theme other;
    QHash<QString, int> wordCounts;
    QHash<QString, QString> surface;
    QStringList wordOrder;
    for (const auto &post : window(posts, today)) {
        ++d.total;
        const bool fresh = !since.isValid() || post.when > since;
        if (fresh)
            ++d.fresh;
        if (needsTeacher(post.text)) {
            d.forTeacher.append(post);
            continue;
        }
        const QStringList postWords = words(post.text, &surface);
        for (const auto &word : postWords) {
            if (!wordCounts.contains(word))
                wordOrder.append(word);
            ++wordCounts[word];
        }
        // The objective sharing the most words; on a tie, the most recent.
        int best = -1, bestScore = 0;
        for (int i = 0; i < objectives.size(); ++i) {
            int score = 0;
            for (const auto &word : postWords)
                score += objectiveWords[i].contains(word);
            if (score > bestScore || (score == bestScore && score > 0 && objectives[i].week > objectives[best].week)) {
                best = i;
                bestScore = score;
            }
        }
        Theme *theme = &other;
        if (best >= 0) {
            const auto &objective = objectives[best];
            if (!themeIndex.contains(objective.id)) {
                themeIndex.insert(objective.id, d.themes.size());
                d.themes.append({objective.id, objective.title, {}, 0});
            }
            theme = &d.themes[themeIndex.value(objective.id)];
        }
        theme->posts.append(post);
        theme->fresh += fresh;
    }
    std::stable_sort(d.themes.begin(), d.themes.end(),
                     [](const Theme &a, const Theme &b) { return a.posts.size() > b.posts.size(); });
    if (!other.posts.isEmpty())
        d.themes.append(other);

    std::stable_sort(wordOrder.begin(), wordOrder.end(),
                     [&](const QString &a, const QString &b) { return wordCounts.value(a) > wordCounts.value(b); });
    for (const auto &word : wordOrder) {
        if (wordCounts.value(word) < 2 || d.words.size() >= 8)
            break;
        d.words.append(QStringLiteral("%1 (%2)").arg(surface.value(word, word)).arg(wordCounts.value(word)));
    }
    return d;
}

QString schoolConfigPath() {
    const QString override = qEnvironmentVariable("OMAMASTERY_SCHOOL_CONFIG");
    return override.isEmpty() ? QStringLiteral("/etc/omamastery/connect.toml") : override;
}

bool aiAllowed(const ClassInfo &info) {
    if (info.sample)
        return true;
    // The school's decision, so only the school-wide file counts: a teacher's
    // own connect.toml can't turn it on.
    const QString file = schoolConfigPath();
    if (!QFileInfo::exists(file))
        return false;
    try {
        const toml::table t = toml::parse_file(file.toStdString());
        return t["struggles_ai_real_classes"].value_or(false);
    } catch (const toml::parse_error &) {
        return false;
    }
}

QString codeSummary(const ClassInfo &info, const Digest &d, const QDateTime &now, const QString &note) {
    QString md = kMarker + now.toString(Qt::ISODate) + " -->\n";
    md += QStringLiteral("# Struggle wall: %1\n\n").arg(info.name);
    md += QStringLiteral("%1 · %2 in the last 7 days, %3 new since the last summary.\n\n")
              .arg(dateLabel(now.date()))
              .arg(d.total == 1 ? QStringLiteral("1 post") : QStringLiteral("%1 posts").arg(d.total))
              .arg(d.fresh);
    if (!note.isEmpty())
        md += note + "\n\n";
    md += QStringLiteral("Worked out by code on this computer: grouped by the words each post shares with the objectives "
                         "taught so far. No AI read these posts.\n");

    if (!d.forTeacher.isEmpty()) {
        md += QStringLiteral("\n## Read these yourself first\n\n"
                             "These may be about more than schoolwork. They're anonymous, so if one worries you, "
                             "follow your school's procedure and tell the counselor.\n\n");
        for (const auto &post : d.forTeacher)
            md += QStringLiteral("- %1 · %2\n").arg(postLabel(post), quoted(post.text));
    }

    md += QStringLiteral("\n## By objective\n\n");
    if (d.themes.isEmpty())
        md += QStringLiteral("No posts about schoolwork this week.\n");
    for (const auto &theme : d.themes) {
        const QString count = theme.posts.size() == 1 ? QStringLiteral("1 post") : QStringLiteral("%1 posts").arg(theme.posts.size());
        md += theme.objectiveId.isEmpty()
                  ? QStringLiteral("- Not matched to an objective: %1").arg(count)
                  : QStringLiteral("- %1: %2").arg(theme.title, count);
        md += theme.fresh ? QStringLiteral(" (%1 new)\n").arg(theme.fresh) : QStringLiteral("\n");
        for (int i = 0; i < theme.posts.size() && i < 3; ++i)
            md += QStringLiteral("  - %1\n").arg(quoted(theme.posts[i].text));
    }
    if (!d.words.isEmpty())
        md += QStringLiteral("\n## Words in more than one post\n\n%1\n").arg(d.words.join(QStringLiteral(", ")));
    return md;
}

QString agentPrompt(const ClassInfo &info, const Digest &d, const QDate &today) {
    QString objectives;
    const QVector<Objective> taught = taughtObjectives(info, today);
    for (const auto &objective : taught.mid(qMax(0, int(taught.size()) - 8)))
        objectives += QStringLiteral("- %1 (week of %2)\n").arg(objective.title, objective.week.toString(QStringLiteral("MMM d")));
    QString posts;
    int n = 0;
    for (const auto &theme : d.themes)
        for (const auto &post : theme.posts)
            posts += QStringLiteral("%1. [%2] %3\n").arg(++n).arg(post.when.toString(QStringLiteral("ddd MMM d")), quoted(post.text));

    return QStringLiteral(
               "I'm a teacher. These are this week's anonymous posts from my class \"%1\" on its struggle wall, "
               "where students say what they're stuck on. Nobody knows who wrote them; don't guess.\n\n"
               "The objectives we've taught most recently:\n%2\n"
               "The posts (today is %3):\n%4\n"
               "Write a short morning summary in Markdown, starting with \"## Trends\": the two to four things "
               "most students are stuck on, each with how many posts and the objective it belongs to. Then "
               "\"## Try today\": two or three small, concrete teaching moves (a reteach, an example, a quick "
               "check). Use words, not scores. Quote a post only when it shows a misconception clearly. Keep it "
               "under 250 words. Don't write anything else.\n")
        .arg(info.name, objectives.isEmpty() ? QStringLiteral("(none listed)\n") : objectives,
             dateLabel(today), posts.isEmpty() ? QStringLiteral("(no posts)\n") : posts);
}

QStringList agentCommand() {
    QString command = qEnvironmentVariable("OMAMASTERY_SUMMARY_AGENT");
    if (command.isEmpty())
        command = Connect::Settings::load().summaryAgent;
    if (!command.isEmpty())
        return QProcess::splitCommand(command);
    // Claude Code, answering on stdout: no tools, no MCP servers, no saved session.
    return {QStringLiteral("claude"), QStringLiteral("-p"), QStringLiteral("--tools"), QString(),
            QStringLiteral("--strict-mcp-config"), QStringLiteral("--no-session-persistence")};
}

Result summarize(const ClassInfo &info, const QDateTime &now) {
    Result result;
    result.path = summaryPath(info.dir);
    const Digest d = digest(info, read(info.dir), now.date(), lastSummary(info.dir));
    result.posts = d.total;
    result.forTeacher = d.forTeacher.size();

    QString text;
    QString note;
    const int forAgent = d.total - int(d.forTeacher.size());
    if (!aiAllowed(info)) {
        note = QStringLiteral("A real class: your AI agent summarizes it once your school's AI policy allows.");
    } else if (forAgent == 0) {
        note = QStringLiteral("No posts for your agent to read this week.");
    } else {
        const QStringList command = agentCommand();
        const QString program = command.isEmpty() ? QString() : QStandardPaths::findExecutable(command.first());
        if (program.isEmpty()) {
            result.error = QStringLiteral("No agent found (%1)").arg(command.value(0));
        } else {
            QProcess agent;
            agent.setWorkingDirectory(QDir::tempPath());
            agent.start(program, command.mid(1));
            if (agent.waitForStarted(10000)) {
                agent.write(agentPrompt(info, d, now.date()).toUtf8());
                agent.closeWriteChannel();
                if (!agent.waitForFinished(240000)) {
                    agent.kill();
                    agent.waitForFinished(2000);
                    result.error = QStringLiteral("Your agent took too long");
                } else if (agent.exitStatus() != QProcess::NormalExit || agent.exitCode() != 0) {
                    result.error = QStringLiteral("Your agent stopped with an error");
                } else {
                    text = QString::fromUtf8(agent.readAllStandardOutput()).trimmed();
                    if (text.isEmpty())
                        result.error = QStringLiteral("Your agent wrote nothing");
                }
            } else {
                result.error = QStringLiteral("Couldn't start your agent (%1)").arg(command.first());
            }
        }
        if (!result.error.isEmpty())
            note = result.error + QStringLiteral(", so this summary was worked out by code.");
    }

    QString md;
    if (!text.isEmpty()) {
        result.ai = true;
        md = kMarker + now.toString(Qt::ISODate) + " -->\n";
        md += QStringLiteral("# Struggle wall: %1\n\n").arg(info.name);
        md += QStringLiteral("%1 · %2 in the last 7 days, %3 new since the last summary.\n\n")
                  .arg(dateLabel(now.date()))
                  .arg(d.total == 1 ? QStringLiteral("1 post") : QStringLiteral("%1 posts").arg(d.total))
                  .arg(d.fresh);
        md += QStringLiteral("Written by your AI agent from %1 anonymous posts%2.\n")
                  .arg(forAgent)
                  .arg(info.sample ? QStringLiteral(" (a sample class, made-up posts)") : QString());
        if (!d.forTeacher.isEmpty()) {
            md += QStringLiteral("\n## Read these yourself first\n\n"
                                 "These may be about more than schoolwork, so they weren't sent to your agent. "
                                 "They're anonymous: if one worries you, follow your school's procedure and tell "
                                 "the counselor.\n\n");
            for (const auto &post : d.forTeacher)
                md += QStringLiteral("- %1 · %2\n").arg(postLabel(post), quoted(post.text));
        }
        md += "\n" + text + "\n";
    } else {
        md = codeSummary(info, d, now, note);
    }

    QString error;
    if (!writeOwnerOnly(result.path, md.toUtf8(), &error)) {
        result.error = error;
        return result;
    }
    result.ok = true;
    return result;
}

namespace {

const QString kTimer = QStringLiteral("omamastery-morning.timer");

bool systemctl(const QStringList &arguments, QString *output = nullptr) {
    const QString program = QStandardPaths::findExecutable(QStringLiteral("systemctl"));
    if (program.isEmpty())
        return false;
    QProcess p;
    p.start(program, QStringList{QStringLiteral("--user")} + arguments);
    if (!p.waitForFinished(15000))
        return false;
    if (output)
        *output = QString::fromUtf8(p.readAllStandardOutput() + p.readAllStandardError()).trimmed();
    return p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
}

} // namespace

bool morningEnabled() {
    return systemctl({QStringLiteral("is-enabled"), QStringLiteral("--quiet"), kTimer});
}

bool setMorning(bool on, QString *error) {
    if (QStandardPaths::findExecutable(QStringLiteral("systemctl")).isEmpty()) {
        *error = QStringLiteral("systemctl isn't available, so the morning summary can't be scheduled.");
        return false;
    }
    if (on && !QFileInfo::exists(QStringLiteral("/usr/lib/systemd/user/") + kTimer)) {
        // Not installed as a package: this build schedules itself.
        const QString dir = QDir::homePath() + "/.config/systemd/user";
        QDir().mkpath(dir);
        const QString service = QStringLiteral(
            "[Unit]\nDescription=OmaMastery: summarize each class's struggle wall\n\n"
            "[Service]\nType=oneshot\nExecStart=\"%1\" morning\n").arg(QCoreApplication::applicationFilePath());
        const QString timer = QStringLiteral(
            "[Unit]\nDescription=OmaMastery: struggle wall summaries before school\n\n"
            "[Timer]\nOnCalendar=Mon..Fri 06:30\nPersistent=true\n\n[Install]\nWantedBy=timers.target\n");
        for (const auto &[name, text] : {std::pair{QStringLiteral("omamastery-morning.service"), service},
                                         std::pair{kTimer, timer}}) {
            QSaveFile file(dir + "/" + name);
            if (!file.open(QIODevice::WriteOnly) || file.write(text.toUtf8()) < 0 || !file.commit()) {
                *error = QStringLiteral("Couldn't write %1").arg(dir + "/" + name);
                return false;
            }
        }
        systemctl({QStringLiteral("daemon-reload")});
    }
    QString output;
    const QStringList arguments = on ? QStringList{QStringLiteral("enable"), QStringLiteral("--now"), kTimer}
                                     : QStringList{QStringLiteral("disable"), QStringLiteral("--now"), kTimer};
    if (!systemctl(arguments, &output)) {
        *error = output.isEmpty() ? QStringLiteral("systemctl couldn't change the morning summary.") : output;
        return false;
    }
    return true;
}

} // namespace Struggles
