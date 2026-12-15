#pragma once

#include <QFileSystemWatcher>
#include <QHash>
#include <QObject>
#include <QTimer>
#include <QVariant>

#include "classbook.h"
#include "school.h"
#include "struggles.h"

class QProcess;

// The app's state for QML: the class list, the class on screen, its plan and
// mastery levels. Everything comes from the files in ~/Classes and is read
// again whenever they change, whoever changed them.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    Q_PROPERTY(QString root READ root CONSTANT)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QVariantList classes READ classes NOTIFY changed)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY changed)
    Q_PROPERTY(int nowIndex READ nowIndex NOTIFY changed)
    Q_PROPERTY(QString nowText READ nowText NOTIFY changed)
    Q_PROPERTY(QVariantMap current READ current NOTIFY changed)
    Q_PROPERTY(QStringList students READ students NOTIFY changed)
    Q_PROPERTY(QVariantList objectives READ objectives NOTIFY changed)
    Q_PROPERTY(QVariantMap levels READ levels NOTIFY changed)
    // "student|objective" → where the current level came from, and when.
    Q_PROPERTY(QVariantMap levelNotes READ levelNotes NOTIFY changed)
    // "student|group" → the group's level: the lowest of its taught objectives.
    Q_PROPERTY(QVariantMap groupLevels READ groupLevels NOTIFY changed)
    Q_PROPERTY(QStringList levelNames READ levelNames CONSTANT)
    Q_PROPERTY(QString notes READ notes NOTIFY changed)
    Q_PROPERTY(QString thisWeek READ thisWeek NOTIFY changed)
    Q_PROPERTY(QString schoolYear READ schoolYear NOTIFY changed)
    Q_PROPERTY(bool sending READ sending NOTIFY sendingChanged)
    // The class's struggle wall (struggles.h): posts newest first, the
    // morning summary, and counts. Worked out only when the wall's files,
    // the class or the day change, not on every mastery click.
    Q_PROPERTY(QVariantMap struggles READ struggles NOTIFY strugglesChanged)
    Q_PROPERTY(bool summarizing READ summarizing NOTIFY summarizingChanged)
    Q_PROPERTY(bool morningOn READ morningOn NOTIFY morningChanged)

public:
    explicit Backend(const QString &root = {}, QObject *parent = nullptr);

    bool ready() const { return m_book.exists(); }
    QString root() const { return m_book.root(); }
    QString error() const { return m_error; }
    QString status() const { return m_status; }
    QVariantList classes() const;
    int currentIndex() const { return m_current; }
    int nowIndex() const { return m_now.index; }
    QString nowText() const { return m_now.text; }
    QVariantMap current() const;
    QStringList students() const;
    QVariantList objectives() const;
    QVariantMap levels() const;
    QVariantMap levelNotes() const;
    QVariantMap groupLevels() const;
    QStringList levelNames() const { return Classbook::levels(); }
    QString notes() const { return m_notes; }
    QString thisWeek() const { return m_today.toString(Qt::ISODate); }
    QString schoolYear() const { return m_book.schoolYear(); }

    Q_INVOKABLE void selectClass(int index);
    Q_INVOKABLE void selectClassId(const QString &id);
    Q_INVOKABLE void goToNow();
    Q_INVOKABLE void setLevel(const QString &student, const QString &objective, const QString &level);
    Q_INVOKABLE void cycleLevel(const QString &student, const QString &objective, int step);
    // Sets every student with no level yet on this objective; returns how many.
    Q_INVOKABLE int fillObjective(const QString &objective, const QString &level);
    // One student's page: their groups and objectives taught so far, and what
    // to work on next. Worked out here from the levels; nothing leaves the laptop.
    Q_INVOKABLE QVariantMap studentReport(const QString &student) const;
    Q_INVOKABLE void askAgent(const QString &kind);
    Q_INVOKABLE void openFolder();
    Q_INVOKABLE void setUpSample();
    Q_INVOKABLE void reload();
    // Cleaning up: archive keeps every file in archive/<year>/; delete moves the
    // folder to the Trash. Both by folder name; true when it worked.
    Q_INVOKABLE bool archiveClass(const QString &id);
    Q_INVOKABLE bool deleteClass(const QString &id);

    // Finish Strong cards for the class on screen (finishstrong.h). The
    // preview has counts, whether Canvas is connected, and one card's text.
    Q_INVOKABLE QVariantMap finishStrongPreview(const QString &when, const QString &note) const;
    // Opens the printable cards in the browser; true when they were written.
    Q_INVOKABLE bool printFinishStrong(const QString &when, const QString &note);
    // Sends each student their own card in Canvas, in the background.
    Q_INVOKABLE void sendFinishStrong(const QString &when, const QString &note);
    bool sending() const { return m_sending; }

    // Quick dated notes about a student (studentnotes.h), from the class on
    // screen. Returns "" when saved, or why not.
    Q_INVOKABLE QString addStudentNote(const QString &student, const QString &text);
    // Newest first: {date, dateLabel, className, text}.
    Q_INVOKABLE QVariantList studentNotes(const QString &student) const;
    // Where they're kept: {path, folder, locker (bool)}.
    Q_INVOKABLE QVariantMap studentNotesPlace(const QString &student) const;

    QVariantMap struggles() const { return m_struggles; }
    bool summarizing() const { return m_summarizer != nullptr; }
    bool morningOn() const;
    // Writes the class's summary now, in the background (the agent can take a minute).
    Q_INVOKABLE void summarizeStruggles();
    Q_INVOKABLE void setMorningOn(bool on);

    // For tests: pretend it is this moment instead of now.
    void setClock(const QDateTime &when);

    static QString agentPrompt(const QString &kind, const ClassInfo &info);

signals:
    void changed();
    void statusChanged();
    void sendingChanged();
    void notesChanged();
    void summarizingChanged();
    void strugglesChanged();
    void morningChanged();

private:
    void rearmWatcher();
    void loadCurrentFiles();
    void loadStruggles();
    void say(const QString &text);
    QDateTime clock() const;

    Classbook m_book;
    Schedule m_schedule;
    QVector<ClassInfo> m_classes;
    QHash<QString, QString> m_mastery;
    QHash<QString, QString> m_levelNotes;
    QString m_notes;
    QString m_error;
    QString m_status;
    NowInfo m_now;
    int m_current = -1;
    QString m_currentId;
    QDate m_today;
    QDateTime m_fixedClock;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QTimer m_minute;
    bool m_sending = false;
    QVariantMap m_struggles;
    QString m_strugglesStamp; // what m_struggles was worked out from
    QProcess *m_summarizer = nullptr;
    // systemctl runs off the window's thread: -1 unknown, then 0 or 1.
    mutable int m_morning = -1;
    mutable bool m_morningBusy = false;
};
