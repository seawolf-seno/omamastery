#include "finishstrong.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>
#include <toml++/toml.hpp>

#include "connect/http.h"

namespace FinishStrong {
namespace {

toml::table readToml(const QString &path) {
    if (!QFileInfo::exists(path))
        return {};
    try {
        return toml::parse_file(path.toStdString());
    } catch (const toml::parse_error &) {
        return {};
    }
}

// A TOML value written as a string or a number.
QString idText(const toml::node_view<const toml::node> &node) {
    if (const auto s = node.value<std::string>())
        return QString::fromStdString(*s).trimmed();
    if (const auto n = node.value<int64_t>())
        return QString::number(*n);
    return {};
}

QHash<QString, QString> canvasIds(const QString &dir) {
    QHash<QString, QString> ids;
    const toml::table roster = readToml(dir + "/roster.toml");
    if (const auto *students = roster["student"].as_array())
        for (const auto &item : *students)
            if (const auto *entry = item.as_table()) {
                const QString name = QString::fromStdString((*entry)["name"].value_or(std::string())).trimmed();
                const QString id = idText((*entry)["canvas_id"]);
                if (!name.isEmpty() && !id.isEmpty())
                    ids.insert(name, id);
            }
    return ids;
}

QString firstName(const QString &student) {
    const QString name = student.trimmed();
    if (name.contains(','))
        return name.section(',', 1).trimmed().section(' ', 0, 0);
    return name.section(' ', 0, 0);
}

QString bullets(const QVector<Step> &steps, bool withLevels) {
    QStringList lines;
    for (const auto &s : steps)
        lines << (withLevels ? QStringLiteral("• %1: you're at %2. Aim for %3.").arg(s.title, s.level, s.target)
                             : QStringLiteral("• %1").arg(s.title));
    return lines.join('\n');
}

} // namespace

NextSteps nextSteps(const ClassInfo &info, const QHash<QString, QString> &mastery, const QDate &today,
                    const QString &student) {
    NextSteps result;
    const QStringList &names = Classbook::levels();
    const int proficient = names.indexOf("Proficient");
    const QDate week = Classbook::weekStart(today);

    struct Taught {
        const Objective *objective;
        int level;
    };
    QVector<Taught> below;
    QVector<const Objective *> atProficient;
    for (const auto &o : info.objectives) {
        if (!o.week.isValid() || o.week > week)
            continue;
        const int i = names.indexOf(mastery.value(Classbook::masteryKey(student, o.id)));
        if (i < 0)
            continue;
        ++result.assessed;
        if (i < proficient)
            below.append({&o, i});
        else if (i == proficient)
            atProficient.append(&o);
    }
    // Lowest first; equal levels keep plan order, so the earliest taught comes first.
    std::stable_sort(below.begin(), below.end(), [](const Taught &a, const Taught &b) { return a.level < b.level; });
    for (const auto &t : below) {
        if (result.focus.size() == 3)
            break;
        result.focus.append({t.objective->id, t.objective->title, t.objective->group, names[t.level],
                             names.value(t.level + 1)});
    }
    if (below.isEmpty())
        for (const auto *o : atProficient) {
            if (result.stretch.size() == 2)
                break;
            result.stretch.append({o->id, o->title, o->group, "Proficient", "Extending"});
        }
    return result;
}

QVector<Card> cards(const ClassInfo &info, const QDate &today) {
    const auto mastery = Classbook::loadMastery(info.dir + "/mastery.csv");
    const auto ids = canvasIds(info.dir);
    QVector<Card> out;
    for (const auto &student : info.students) {
        const NextSteps next = nextSteps(info, mastery, today, student);
        Card card;
        card.student = student;
        card.canvasId = ids.value(student);
        if (!next.focus.isEmpty()) {
            card.kind = Card::Focus;
            card.steps = next.focus;
        } else if (!next.stretch.isEmpty()) {
            card.kind = Card::Stretch;
            card.steps = next.stretch;
        } else {
            card.kind = next.assessed > 0 ? Card::Extending : Card::NoLevels;
        }
        out.append(card);
    }
    return out;
}

QString subject(const ClassInfo &info) {
    return QStringLiteral("Finish strong in %1").arg(info.name);
}

QString message(const ClassInfo &info, const Card &card, const Options &options) {
    QStringList parts;
    parts << QStringLiteral("Hi %1,").arg(firstName(card.student));
    switch (card.kind) {
    case Card::Focus:
        parts << QStringLiteral("Before finals, here's where your effort will count most in %1:").arg(info.name)
              << bullets(card.steps, true);
        break;
    case Card::Stretch:
        parts << QStringLiteral("You're Proficient on everything assessed so far in %1. "
                                "To stretch toward Extending before finals:").arg(info.name)
              << bullets(card.steps, false);
        break;
    case Card::Extending:
        parts << QStringLiteral("Everything assessed so far in %1 is at Extending. "
                                "Keep it going through finals.").arg(info.name);
        break;
    case Card::NoLevels:
        return {};
    }
    if (!options.when.trimmed().isEmpty() && card.kind != Card::Extending)
        parts << QStringLiteral("When you can show it: %1").arg(options.when.trimmed());
    if (!options.note.trimmed().isEmpty())
        parts << options.note.trimmed();
    parts << QStringLiteral("You've got this.");
    return parts.join("\n\n");
}

Counts count(const QVector<Card> &cards) {
    Counts c;
    for (const auto &card : cards) {
        switch (card.kind) {
        case Card::Focus: ++c.focus; break;
        case Card::Stretch: ++c.stretch; break;
        case Card::Extending: ++c.extending; break;
        case Card::NoLevels: ++c.noLevels; break;
        }
        if (card.kind != Card::NoLevels && !card.canvasId.isEmpty())
            ++c.withCanvas;
    }
    return c;
}

QString printable(const ClassInfo &info, const QVector<Card> &cards, const Options &options) {
    QString html = QStringLiteral(
        "<!doctype html><html><head><meta charset=\"utf-8\"><title>%1</title><style>"
        "@page{size:letter;margin:0.4in}"
        "body{font:13pt/1.4 system-ui,sans-serif;color:#111;margin:0}"
        ".sheet{display:grid;grid-template-columns:1fr 1fr;gap:0.3in}"
        ".card{border:1px dashed #888;border-radius:8px;padding:0.2in 0.25in;min-height:4.6in;"
        "break-inside:avoid;white-space:pre-wrap}"
        ".card h2{font-size:12pt;margin:0 0 0.1in;color:#555;font-weight:600}"
        ".tip{font:11pt system-ui,sans-serif;color:#555;margin:0 0 0.2in}"
        "@media screen{body{margin:16px}}@media print{.tip{display:none}}"
        "</style></head><body>"
        "<p class=\"tip\">Print with your browser (Ctrl+P), then cut along the dashed lines. "
        "This file is only on this computer and is removed when you log out.</p>"
        "<div class=\"sheet\">")
                       .arg(subject(info).toHtmlEscaped());
    for (const auto &card : cards) {
        const QString text = message(info, card, options);
        if (text.isEmpty())
            continue;
        html += QStringLiteral("<div class=\"card\"><h2>%1 · %2</h2>%3</div>")
                    .arg(info.name.toHtmlEscaped(), card.student.toHtmlEscaped(), text.toHtmlEscaped());
    }
    html += "</div></body></html>\n";
    return html;
}

QString writePrintable(const ClassInfo &info, const QVector<Card> &cards, const Options &options,
                       QString *error) {
    QString base = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (base.isEmpty()) {
        *error = QStringLiteral("No private runtime folder (XDG_RUNTIME_DIR) to write the cards to.");
        return {};
    }
    const QString dir = base + "/omamastery";
    if (!QDir().mkpath(dir)) {
        *error = QStringLiteral("Couldn't make %1").arg(dir);
        return {};
    }
    QFile::setPermissions(dir, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    const QString path = dir + "/finish-strong-" + QFileInfo(info.dir).fileName() + ".html";
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        *error = file.errorString();
        return {};
    }
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    file.write(printable(info, cards, options).toUtf8());
    if (!file.commit()) {
        *error = file.errorString();
        return {};
    }
    QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    return path;
}

SendResult send(const QString &canvasUrl, const QString &token, const ClassInfo &info,
                const QVector<Card> &cards, const Options &options,
                const std::function<void(int, int)> &progress) {
    SendResult result;
    if (info.sample) {
        result.error = QStringLiteral("This is a sample class with made-up students; nothing was sent.");
        return result;
    }
    if (canvasUrl.isEmpty() || token.isEmpty()) {
        result.error = QStringLiteral("Not connected to Canvas: run setup first.");
        return result;
    }
    const toml::table classToml = readToml(info.dir + "/class.toml");
    const QString course = idText(classToml["canvas_course"]);
    const Http http({{"Authorization", "Bearer " + token.toUtf8()}});
    const QUrl url(canvasUrl + "/api/v1/conversations");

    QVector<const Card *> todo;
    for (const auto &card : cards) {
        if (card.kind == Card::NoLevels || card.canvasId.isEmpty())
            ++result.skipped;
        else
            todo.append(&card);
    }
    for (int i = 0; i < todo.size(); ++i) {
        const Card &card = *todo[i];
        Http::Fields form{{"recipients[]", card.canvasId},
                          {"subject", subject(info)},
                          {"body", message(info, card, options)},
                          {"group_conversation", "false"}};
        if (!course.isEmpty())
            form.append({"context_code", "course_" + course});
        const Http::Reply reply = http.postFields(url, form);
        if (reply.ok()) {
            ++result.sent;
        } else {
            ++result.failed;
            if (result.error.isEmpty())
                result.error = reply.error;
        }
        if (progress)
            progress(i + 1, int(todo.size()));
    }
    return result;
}

} // namespace FinishStrong
