#include "studentnotes.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>

#include <algorithm>

namespace StudentNotes {
namespace {

const QFileDevice::Permissions ownerFile = QFileDevice::ReadOwner | QFileDevice::WriteOwner;
const QFileDevice::Permissions ownerDir = ownerFile | QFileDevice::ExeOwner;

QString home() {
    return qEnvironmentVariable("HOME", QDir::homePath());
}

QString readAll(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readAll());
}

QString oneLine(const QString &value) {
    static const QRegularExpression control(QStringLiteral("[\\x00-\\x1f\\x7f]+"));
    return QString(value).replace(control, " ").trimmed();
}

const QRegularExpression &noteLine() {
    static const QRegularExpression re(QStringLiteral(R"(^- (\d{4}-\d{2}-\d{2}) · ([^:\n]*): (.*)$)"));
    return re;
}

QString newNote(const QString &student, bool locker) {
    QString text = QStringLiteral("---\ntype: person\nrole: student\nshare:\n  - private\n---\n# %1\n\n").arg(student);
    // OmaLocker's import fills this block in place, so levels stay above the notes.
    if (locker)
        text += QStringLiteral("<!-- omalocker:omamastery -->\n<!-- /omalocker:omamastery -->\n\n");
    return text + QStringLiteral("## My notes\n");
}

} // namespace

QString teacherLocker() {
    QString root = qEnvironmentVariable("OMALOCKER_LOCKER");
    if (root.isEmpty())
        root = home() + "/Locker";
    static const QRegularExpression teacher(QStringLiteral(R"((?m)^role:\s*teacher\s*$)"));
    return teacher.match(readAll(root + "/Me.md")).hasMatch() ? root : QString();
}

QString noteName(const QString &student) {
    static const QRegularExpression colon(QStringLiteral(R"(\s*:\s+)"));
    static const QRegularExpression unsafe(QStringLiteral(R"([\\/:*?"<>|#^\[\]])"));
    QString name = oneLine(student).replace(colon, " - ").replace(unsafe, "-").trimmed();
    while (name.startsWith('.'))
        name.remove(0, 1);
    while (name.endsWith('.'))
        name.chop(1);
    return name.isEmpty() ? QStringLiteral("Untitled") : name;
}

QString pathFor(const QString &classesRoot, const QString &student) {
    const QString locker = teacherLocker();
    const QString dir = locker.isEmpty() ? classesRoot + "/student-notes" : locker + "/People";
    return dir + "/" + noteName(student) + ".md";
}

QString cleanText(const QString &text) {
    QString clean = oneLine(text).simplified();
    clean.replace(QStringLiteral("<!--"), QStringLiteral("<! --"));
    return clean.left(1000);
}

QString add(const QString &classesRoot, const QString &student, const QString &className,
            const QDate &date, const QString &text, QString *error) {
    const QString note = cleanText(text);
    if (note.isEmpty() || student.trimmed().isEmpty()) {
        *error = QStringLiteral("Nothing to save.");
        return {};
    }
    const QString path = pathFor(classesRoot, student);
    const QString dir = QFileInfo(path).absolutePath();
    if (!QDir().mkpath(dir)) {
        *error = QStringLiteral("Couldn't make %1").arg(dir);
        return {};
    }
    // student-notes/ is ours; a Locker's People/ is already the teacher's alone.
    if (teacherLocker().isEmpty())
        QFile::setPermissions(dir, ownerDir);

    QString body = QFileInfo::exists(path) ? readAll(path) : newNote(student, !teacherLocker().isEmpty());
    QString cls = oneLine(className);
    cls.replace(':', '-');
    const QString line = QStringLiteral("- %1 · %2: %3").arg(date.toString(Qt::ISODate), cls, note);

    static const QRegularExpression heading(QStringLiteral(R"((?m)^## My notes[ \t]*$)"));
    const auto found = heading.match(body);
    if (!found.hasMatch()) {
        if (!body.endsWith('\n'))
            body += '\n';
        body += QStringLiteral("\n## My notes\n") + line + '\n';
    } else {
        // The section runs to the next "## " heading or OmaLocker block; the
        // note goes after its last non-blank line, so notes stay in date order.
        static const QRegularExpression next(QStringLiteral(R"((?m)^(## |<!-- omalocker:))"));
        const int start = found.capturedEnd();
        const auto after = next.match(body, start);
        int end = after.hasMatch() ? after.capturedStart() : body.size();
        int insert = end;
        while (insert > start && body[insert - 1].isSpace())
            --insert;
        QString chunk = '\n' + line + '\n';
        if (end < body.size())
            chunk += '\n';
        body.replace(insert, end - insert, chunk);
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        *error = file.errorString();
        return {};
    }
    file.setPermissions(ownerFile);
    file.write(body.toUtf8());
    if (!file.commit()) {
        *error = file.errorString();
        return {};
    }
    QFile::setPermissions(path, ownerFile);
    return path;
}

QVector<Note> read(const QString &path) {
    QVector<Note> notes;
    const QStringList lines = readAll(path).split('\n');
    for (const auto &line : lines) {
        const auto m = noteLine().match(line);
        if (!m.hasMatch())
            continue;
        const QDate date = QDate::fromString(m.captured(1), Qt::ISODate);
        if (date.isValid())
            notes.append({date, m.captured(2).trimmed(), m.captured(3).trimmed()});
    }
    // Newest first; the same day keeps file order, latest written first.
    std::reverse(notes.begin(), notes.end());
    std::stable_sort(notes.begin(), notes.end(), [](const Note &a, const Note &b) { return a.date > b.date; });
    return notes;
}

} // namespace StudentNotes
