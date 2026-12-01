#pragma once

#include <QDate>
#include <QHash>
#include <QString>
#include <QVector>
#include <functional>

#include "classbook.h"

// Finish Strong: before finals, a card for every student that names where
// their effort counts most, the level they're at and the one to aim for, and
// when they can show it. Worked out from the class's files by code, in words
// rather than scores. The teacher prints the cards, or sends each student
// their own in Canvas, after seeing what it says.
namespace FinishStrong {

struct Step {
    QString id;
    QString title;
    QString group;
    QString level;
    QString target; // the next level up
};

// A student's next steps, the rule their page in OmaMastery uses: what's
// below Proficient, lowest first and then the earliest taught (old ground
// before new), three at most; when nothing is below Proficient, up to two
// Proficient objectives to stretch toward Extending.
struct NextSteps {
    QVector<Step> focus;
    QVector<Step> stretch;
    int assessed = 0;
};
NextSteps nextSteps(const ClassInfo &info, const QHash<QString, QString> &mastery, const QDate &today,
                    const QString &student);

struct Card {
    enum Kind { Focus, Stretch, Extending, NoLevels };
    QString student;
    QString canvasId; // from roster.toml; empty when not known
    Kind kind = NoLevels;
    QVector<Step> steps;
};

// A card per student in the roster, from mastery.csv and roster.toml.
QVector<Card> cards(const ClassInfo &info, const QDate &today);

// What the teacher adds: when students can show what they've learned, and
// a line of their own.
struct Options {
    QString when; // "Thursday, Dec 10, in class"
    QString note;
};

QString subject(const ClassInfo &info);
QString message(const ClassInfo &info, const Card &card, const Options &options);

struct Counts {
    int focus = 0;
    int stretch = 0;
    int extending = 0;
    int noLevels = 0;
    int withCanvas = 0; // cards that can be sent (they have levels and a Canvas id)
    int cards() const { return focus + stretch + extending; }
};
Counts count(const QVector<Card> &cards);

// The printable cards, four to a page, as one HTML file the browser prints.
QString printable(const ClassInfo &info, const QVector<Card> &cards, const Options &options);
// Writes it where only this user can read it, in the runtime folder that is
// cleared at logout, so no copy with names lingers. Returns the path.
QString writePrintable(const ClassInfo &info, const QVector<Card> &cards, const Options &options,
                       QString *error);

struct SendResult {
    int sent = 0;
    int skipped = 0; // no levels, or no Canvas id
    int failed = 0;
    QString error;   // the first failure, without any student's name
};
// One Canvas conversation per student, never a group one, in the course's
// context when class.toml has canvas_course. Refuses a sample class.
SendResult send(const QString &canvasUrl, const QString &token, const ClassInfo &info,
                const QVector<Card> &cards, const Options &options,
                const std::function<void(int done, int total)> &progress = {});

} // namespace FinishStrong
