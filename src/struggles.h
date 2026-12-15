#pragma once

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QVector>

#include "classbook.h"

// The struggle wall: students post what they're stuck on, anonymously, and
// the teacher reads a summary each morning. Each class keeps its posts in
// <class>/struggles.md, one dated line each, with no names: nobody, the
// teacher included, sees who wrote a post. Posts arrive from pim (see
// docs/struggle-wall-pim.md) through `omamastery struggles CLASS --add -`.
//
// The morning summary goes in <class>/struggles-summary.md. Your AI agent
// writes it for sample classes, and for real classes only once the school
// allows it (`struggles_ai_real_classes = true` in the school's
// /etc/omamastery/connect.toml). Until then a real class's summary is worked
// out by code on this computer. Either way, posts that may be about more than
// schoolwork are listed for the teacher to read themselves and never go to AI.
namespace Struggles {

struct Post {
    QDateTime when;
    QString text;
};

QString path(const QString &classDir);        // <class>/struggles.md
QString summaryPath(const QString &classDir); // <class>/struggles-summary.md

// One safe line: no control characters or HTML comments, at most 500
// characters. Empty when blank.
QString cleanText(const QString &text);

// Appends "- 2026-12-14 09:41 · text" (owner-only file). False with *error
// when there's nothing to save or the file can't be written.
bool add(const QString &classDir, const QDateTime &when, const QString &text, QString *error);

// Every post, newest first.
QVector<Post> read(const QString &classDir);

// Posts that may be about safety or wellbeing rather than schoolwork.
bool needsTeacher(const QString &text);

// The posts the morning summary looks at: the last 7 days up to `today`.
QVector<Post> window(const QVector<Post> &posts, const QDate &today);

// When the last summary was written, from its first lines; invalid if none.
QDateTime lastSummary(const QString &classDir);

// Posts grouped by the recent objective they're most likely about. Worked out
// by shared words with the objective's title, id and group; no AI.
struct Theme {
    QString objectiveId; // empty for posts matched to no objective
    QString title;
    QVector<Post> posts; // newest first
    int fresh = 0;       // posted since the last summary
};
struct Digest {
    int total = 0;   // posts in the window
    int fresh = 0;   // of those, posted since the last summary
    QVector<Theme> themes; // most posts first; unmatched posts last
    QVector<Post> forTeacher; // needsTeacher(), newest first
    QStringList words;        // "loops (3)": words in two or more posts
};
Digest digest(const ClassInfo &info, const QVector<Post> &posts, const QDate &today, const QDateTime &since);

// May an AI agent read this class's posts? Sample classes yes; real classes
// only when the school's policy file says so.
bool aiAllowed(const ClassInfo &info);
// The school's policy file: $OMAMASTERY_SCHOOL_CONFIG, else /etc/omamastery/connect.toml.
QString schoolConfigPath();

// The summary worked out by code, as Markdown.
QString codeSummary(const ClassInfo &info, const Digest &digest, const QDateTime &now, const QString &note = {});
// What the agent is asked, with the posts (never those for the teacher) inline.
QString agentPrompt(const ClassInfo &info, const Digest &digest, const QDate &today);
// The agent command: $OMAMASTERY_SUMMARY_AGENT, else `summary_agent` in
// connect.toml, else Claude Code with no tools and no saved session.
QStringList agentCommand();

struct Result {
    bool ok = false;
    bool ai = false;  // the agent wrote it (false: worked out by code)
    int posts = 0;    // in the window
    int forTeacher = 0;
    QString path;
    QString error;    // why it couldn't be written, or why the agent wasn't used
};
// Writes struggles-summary.md for one class.
Result summarize(const ClassInfo &info, const QDateTime &now);

// The morning summary runs as a systemd user timer, omamastery-morning.timer,
// at 6:30 on weekdays (`omamastery morning` skips days off). The package
// ships the units; a build that isn't installed writes its own to
// ~/.config/systemd/user.
bool morningEnabled();
bool setMorning(bool on, QString *error);

} // namespace Struggles
