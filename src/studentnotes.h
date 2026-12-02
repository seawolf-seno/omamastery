#pragma once

#include <QDate>
#include <QString>
#include <QVector>

// Quick notes about a student's learning, one dated line each, in Markdown
// the teacher reads in Obsidian. With a teacher's OmaLocker (~/Locker, Me.md
// role: teacher) they go under "## My notes" in People/<student>.md, the
// private note `omalocker import students` keeps their levels in and never
// rewrites outside its own block. Without one, in ~/Classes/student-notes/.
// Either way the file is readable only by the teacher.
namespace StudentNotes {

struct Note {
    QDate date;
    QString className;
    QString text;
};

// ~/Locker (or $OMALOCKER_LOCKER) when it is a teacher's Locker; else empty.
QString teacherLocker();
// Where this student's notes live, whether or not the file exists yet.
QString pathFor(const QString &classesRoot, const QString &student);
// OmaLocker's note_name: the same file name for the same student.
QString noteName(const QString &student);
// The note as one safe line: no control characters, no HTML comments that
// could open an OmaLocker block, at most 1000 characters. Empty when blank.
QString cleanText(const QString &text);

// Adds "- <date> · <class>: <text>" at the end of the My notes section,
// creating the file (and section) when needed. Returns the file's path, or
// empty with *error set.
QString add(const QString &classesRoot, const QString &student, const QString &className,
            const QDate &date, const QString &text, QString *error);

// The dated notes in the file, newest first.
QVector<Note> read(const QString &path);

} // namespace StudentNotes
