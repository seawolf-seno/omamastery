#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
#include <QJsonArray>
#include <QJsonObject>

#include "backend.h"
#include "classbook.h"
#include "documents.h"
#include "finishstrong.h"
#include "studentnotes.h"
#include "struggles.h"
#include "connect/http.h"
#include "connect/connect.h"
#include "connect/importer.h"
#include "samples.h"
#include "school.h"
#include "theme.h"
#include "translator.h"

class OmaMasteryTests : public QObject {
    Q_OBJECT

private:
    static void write(const QString &path, const QByteArray &contents) {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }

    static Schedule sampleSchedule(QTemporaryDir &dir) {
        write(dir.path() + "/schedule.toml", Samples::scheduleToml().toUtf8());
        Schedule schedule;
        schedule.load(dir.path() + "/schedule.toml");
        return schedule;
    }

private slots:
    void scheduleKnowsAandBDays() {
        QTemporaryDir dir;
        const Schedule schedule = sampleSchedule(dir);
        QCOMPARE(schedule.day(QDate(2026, 11, 2)).type, QString("A"));  // Monday
        QCOMPARE(schedule.day(QDate(2026, 11, 3)).type, QString("B"));  // Tuesday
        QCOMPARE(schedule.day(QDate(2026, 11, 6)).type, QString("A"));  // listed Friday
        QCOMPARE(schedule.day(QDate(2026, 11, 20)).type, QString("B")); // listed Friday
        QCOMPARE(schedule.day(QDate(2026, 11, 7)).kind, DayInfo::Weekend);
        QCOMPARE(schedule.day(QDate(2026, 11, 11)).kind, DayInfo::Off);
        QCOMPARE(schedule.day(QDate(2026, 11, 25)).label, QString("Thanksgiving Break"));
        QCOMPARE(schedule.day(QDate(2027, 7, 1)).kind, DayInfo::OutOfYear);
    }

    void scheduleFindsBlocks() {
        QTemporaryDir dir;
        const Schedule schedule = sampleSchedule(dir);
        QCOMPARE(schedule.blockAt(QTime(8, 30)), 1);
        QCOMPARE(schedule.blockAt(QTime(9, 30)), 0);
        QCOMPARE(schedule.nextBlockAfter(QTime(9, 30)), 2);
        QCOMPARE(schedule.nextBlockAfter(QTime(15, 0)), 0);
    }

    void badScheduleReportsTheLine() {
        QTemporaryDir dir;
        write(dir.path() + "/schedule.toml", "first_day = \n");
        Schedule schedule;
        QString error;
        QVERIFY(!schedule.load(dir.path() + "/schedule.toml", &error));
        QVERIFY(error.contains("schedule.toml"));
    }

    void nowFindsTheClassInTheCurrentBlock() {
        QTemporaryDir dir;
        QString report, error;
        QVERIFY(Samples::init(dir.path(), true, &report, &error));
        Classbook book(dir.path());
        Schedule schedule;
        QVERIFY(schedule.load(book.schedulePath()));
        const auto classes = book.loadClasses();
        QCOMPARE(classes.size(), 3);

        // Monday 8:30: A day, block 1 is AP CSP.
        NowInfo now = Classbook::now(classes, schedule, QDateTime(QDate(2026, 11, 2), QTime(8, 30)));
        QCOMPARE(now.status, NowInfo::Now);
        QCOMPARE(classes[now.index].id, QString("ap-csp"));

        // Monday 9:30: between blocks, block 2 is free, so next is block 3.
        now = Classbook::now(classes, schedule, QDateTime(QDate(2026, 11, 2), QTime(9, 30)));
        QCOMPARE(now.status, NowInfo::Next);
        QCOMPARE(classes[now.index].id, QString("advanced-cs"));

        // Tuesday 10:00: B day, block 2 is Foundations.
        now = Classbook::now(classes, schedule, QDateTime(QDate(2026, 11, 3), QTime(10, 0)));
        QCOMPARE(classes[now.index].id, QString("foundations"));

        // Veterans Day: no class, and the reason.
        now = Classbook::now(classes, schedule, QDateTime(QDate(2026, 11, 11), QTime(10, 0)));
        QCOMPARE(now.status, NowInfo::None);
        QVERIFY(now.text.contains("Veterans"));
    }

    void masteryLogKeepsTheLatestLevel() {
        QTemporaryDir dir;
        const QString csv = dir.path() + "/mastery.csv";
        QVERIFY(Classbook::appendMastery(csv, QDate(2026, 11, 2), "Ava", "loops", "Developing", "Quiz"));
        QVERIFY(Classbook::appendMastery(csv, QDate(2026, 11, 4), "Ava", "loops", "Proficient", "Oral, with \"quotes\", and commas"));
        QVERIFY(!Classbook::appendMastery(csv, QDate(2026, 11, 4), "Ava", "loops", "A+", ""));
        const auto levels = Classbook::loadMastery(csv);
        QCOMPARE(levels.value(Classbook::masteryKey("Ava", "loops")), QString("Proficient"));
        QCOMPARE(Classbook::parseCsv(QString::fromUtf8([&] { QFile f(csv); f.open(QIODevice::ReadOnly); return f.readAll(); }())).size(), 3);
    }

    void csvRoundTripsAwkwardText() {
        const QString field = "He said \"hi\", then left";
        const auto rows = Classbook::parseCsv(Classbook::csvField(field) + ",b\n");
        QCOMPARE(rows.size(), 1);
        QCOMPARE(rows[0][0], field);
        QCOMPARE(rows[0][1], QString("b"));
    }

    void initNeverOverwrites() {
        QTemporaryDir dir;
        QString report, error;
        QVERIFY(Samples::init(dir.path(), true, &report, &error));
        write(dir.path() + "/ap-csp/notes.md", "mine");
        QVERIFY(Samples::init(dir.path(), true, &report, &error));
        QFile notes(dir.path() + "/ap-csp/notes.md");
        QVERIFY(notes.open(QIODevice::ReadOnly));
        QCOMPARE(notes.readAll(), QByteArray("mine"));
    }

    void backendOpensTheClassHappeningNowAndSavesLevels() {
        QTemporaryDir dir;
        QString report, error;
        QVERIFY(Samples::init(dir.path(), true, &report, &error));
        Backend backend(dir.path());
        backend.setClock(QDateTime(QDate(2026, 11, 3), QTime(10, 0)));
        QCOMPARE(backend.current().value("id").toString(), QString("foundations"));

        backend.selectClassId("ap-csp");
        backend.cycleLevel("Ava", "csp-search", 1);
        QCOMPARE(backend.levels().value("Ava|csp-search").toString(), QString("Beginning"));
        backend.cycleLevel("Ava", "csp-search", 1);
        QCOMPARE(Classbook::loadMastery(dir.path() + "/ap-csp/mastery.csv").value(Classbook::masteryKey("Ava", "csp-search")),
                 QString("Developing"));
    }

    void fillingAnObjectiveOnlyTouchesEmptyCells() {
        QTemporaryDir dir;
        QString report, error;
        QVERIFY(Samples::init(dir.path(), true, &report, &error));
        Backend backend(dir.path());
        backend.setClock(QDateTime(QDate(2026, 11, 9), QTime(8, 30)));
        backend.reload();
        backend.selectClassId("ap-csp");
        const QString objective = "csp-variables";
        const QString csv = dir.path() + "/ap-csp/mastery.csv";
        QFile::setPermissions(csv, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        const QStringList students = backend.students();
        QVERIFY(students.size() > 2);
        // Empty two cells by starting from a log without them.
        QVERIFY(QFile::remove(csv));
        QVERIFY(Classbook::appendMastery(csv, QDate(2026, 9, 1), students[0], objective, "Extending", "From Canvas: 10 of 10"));
        QFile::setPermissions(csv, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        backend.reload();
        QCOMPARE(backend.fillObjective(objective, "Proficient"), int(students.size()) - 1);
        QCOMPARE(backend.levels().value(students[0] + "|" + objective).toString(), QString("Extending"));
        QCOMPARE(backend.levels().value(students[1] + "|" + objective).toString(), QString("Proficient"));
        QCOMPARE(backend.fillObjective(objective, "Beginning"), 0);
        backend.reload();
        QCOMPARE(backend.levelNotes().value(students[0] + "|" + objective).toString(), QString("From Canvas: 10 of 10 · Sep 1"));
        QVERIFY(backend.levelNotes().value(students[1] + "|" + objective).toString().startsWith("Set for the whole objective"));
        // Saving from the app keeps a private log private.
        QCOMPARE(QFile(csv).permissions() & (QFileDevice::ReadOther | QFileDevice::ReadGroup), QFileDevice::Permissions());
    }

    void classesArchiveDeleteAndRestore() {
        QTemporaryDir dir;
        QString report, error, movedTo;
        QVERIFY(Samples::init(dir.path(), true, &report, &error));
        // A scratch Trash: never the teacher's own. (Qt uses the home Trash for
        // files on the home disk, so the scratch folder plays home too.)
        const QByteArray realHome = qgetenv("HOME");
        qputenv("HOME", dir.path().toUtf8());
        qputenv("XDG_DATA_HOME", dir.filePath("data").toUtf8());
        QVERIFY(QDir().mkpath(dir.filePath("data")));
        Classbook book(dir.path());
        QCOMPARE(book.schoolYear(), QString("2026-27"));
        const int before = book.loadClasses().size();

        QVERIFY2(book.archiveClass("ap-csp", &movedTo, &error), qPrintable(error));
        QCOMPARE(movedTo, dir.path() + "/archive/2026-27/ap-csp");
        QVERIFY(QFileInfo::exists(movedTo + "/mastery.csv"));
        QVERIFY(QFileInfo::exists(movedTo + "/long-range-plan.md"));
        QCOMPARE(book.loadClasses().size(), before - 1); // gone from the list

        QVERIFY2(book.restoreClass(movedTo, &error), qPrintable(error));
        QVERIFY(QFileInfo::exists(dir.path() + "/ap-csp/class.toml"));
        QCOMPARE(book.loadClasses().size(), before);

        QVERIFY2(book.deleteClass("foundations", &error), qPrintable(error));
        QVERIFY(!QFileInfo::exists(dir.path() + "/foundations"));
        QVERIFY(QFileInfo::exists(dir.filePath("data/Trash/files/foundations/class.toml")));
        QCOMPARE(book.loadClasses().size(), before - 1);

        // Only class folders, by name.
        for (const char *bad : {"", "..", "../x", "archive", "nope", "schedule.toml"})
            QVERIFY2(!book.deleteClass(bad, &error) && !book.archiveClass(bad, &movedTo, &error), bad);
        QVERIFY(QFileInfo::exists(dir.path() + "/schedule.toml"));
        QVERIFY(!book.restoreClass(dir.path() + "/advanced-cs", &error)); // not in the archive
        qunsetenv("XDG_DATA_HOME");
        qputenv("HOME", realHome);
    }

    void backendSeesAnAgentsEdit() {
        QTemporaryDir dir;
        QString report, error;
        QVERIFY(Samples::init(dir.path(), true, &report, &error));
        Backend backend(dir.path());
        backend.selectClassId("ap-csp");
        QSignalSpy spy(&backend, &Backend::changed);
        write(dir.path() + "/ap-csp/notes.md", "## Today\n- Reteach filtering\n");
        QTRY_VERIFY(backend.notes().contains("Reteach filtering"));
    }

    void agentPromptsPointAtTheRules() {
        ClassInfo info;
        info.name = "AP CSP";
        for (const char *kind : {"next", "space", "objectives"}) {
            const QString prompt = Backend::agentPrompt(kind, info);
            QVERIFY(prompt.contains("AGENTS.md"));
            QVERIFY(prompt.contains("AP CSP"));
        }
        // A real class: every prompt fences off the student files and none asks for them.
        info.sample = false;
        for (const char *kind : {"next", "space", "objectives"}) {
            const QString prompt = Backend::agentPrompt(kind, info);
            QVERIFY(prompt.contains("never open roster.toml, mastery.csv or notes.md"));
            QCOMPARE(prompt.count("mastery.csv"), 1);
            QCOMPARE(prompt.count("notes.md"), 1);
        }
        QVERIFY(Connect::draftPrompt({"robotics"}).contains("Never open roster.toml or mastery.csv"));
    }

    void setupReadsDayAndBlockFromNames() {
        struct Case { const char *text; const char *day; int block; };
        const Case cases[] = {{"AP CSP - Block 3A", "A", 3}, {"Physics 2B", "B", 2}, {"Robotics A-4", "A", 4},
                              {"Period 1", "", 1}, {"Chemistry (B)", "B", 0}, {"Advisory", "", 0},
                              {"Algebra 2", "", 0}};
        for (const auto &c : cases) {
            QString day;
            int block = 0;
            Importer::guessDayBlock(c.text, &day, &block);
            QCOMPARE(day, QString(c.day));
            QCOMPARE(block, c.block);
        }
    }

    void setupReadsBlackbaudClockTimes() {
        QCOMPARE(Importer::clockTime("1900-01-01T08:05:00-05:00"), QTime(8, 5));
        QCOMPARE(Importer::clockTime("13:15"), QTime(13, 15));
        QCOMPARE(Importer::clockTime("1:15 PM"), QTime(13, 15));
        QCOMPARE(Importer::clockTime("12:10 AM"), QTime(0, 10));
        QVERIFY(!Importer::clockTime("soon").isValid());
    }

    void setupNormalizesCanvasAddresses() {
        using S = Connect::Settings;
        QCOMPARE(S::normalizeCanvasUrl("pacificachristian"), QString("https://pacificachristian.instructure.com"));
        QCOMPARE(S::normalizeCanvasUrl("school.instructure.com/courses/12/"), QString("https://school.instructure.com"));
        QCOMPARE(S::normalizeCanvasUrl("http://canvas.school.org"), QString("https://canvas.school.org"));
        QCOMPARE(S::normalizeCanvasUrl("http://127.0.0.1:8080"), QString("http://127.0.0.1:8080"));
        QCOMPARE(S::normalizeCanvasUrl("  "), QString());
    }

    void setupTellsStudentsWithOneNameApart() {
        const QJsonArray users = QJsonDocument::fromJson(R"([
            {"id": 1, "short_name": "Sam", "sortable_name": "Arden, Sam"},
            {"id": 2, "short_name": "Sam", "sortable_name": "Berry, Sam"},
            {"id": 3, "short_name": "Lio", "sortable_name": "Park, Lio"},
            {"id": 3, "short_name": "Lio", "sortable_name": "Park, Lio"},
            {"id": 4, "short_name": "Ana", "sortable_name": "Cole, Ana"},
            {"id": 5, "short_name": "Ana", "sortable_name": "Cruz, Ana"}])").array();
        QStringList names;
        for (const auto &s : Importer::studentsFromCanvas(users))
            names << s.name;
        QCOMPARE(names, QStringList({"Sam A.", "Sam B.", "Lio", "Ana Cole", "Ana Cruz"}));
    }

    void setupSkipsTheNonMasteryGroup() {
        for (const char *name : {"Non-Mastery Assignments", "non-mastery assignments", "Non Mastery", " NonMastery work"})
            QVERIFY2(Importer::isNonMasteryGroup(name), name);
        for (const char *name : {"Mastery Checks", "Assignments", "Labs (non-mastery)", "Nonmasterywork"})
            QVERIFY2(!Importer::isNonMasteryGroup(name), name);
    }

    void canvasScoresBecomeStartingLevels() {
        const Importer::ScoreLevels levels; // the defaults: 10/9/8/7 of 10
        auto level = [&](double score, double points = 10, const QString &grade = {}) {
            Importer::Score s;
            s.score = score;
            s.grade = grade;
            return Importer::levelForScore(s, points, levels);
        };
        QCOMPARE(level(10), QString("Extending"));
        QCOMPARE(level(9.99), QString("Proficient"));
        QCOMPARE(level(9), QString("Proficient"));
        QCOMPARE(level(8), QString("Developing"));
        QCOMPARE(level(7), QString("Beginning"));
        QCOMPARE(level(6.9), QString("Not yet"));
        QCOMPARE(level(0), QString("Not yet"));
        QCOMPARE(level(3, 4, "proficient"), QString("Proficient")); // Canvas's own word wins
        QCOMPARE(level(-1, 10, "85%"), QString("Developing"));
        QCOMPARE(level(-1, 10), QString()); // ungraded: no starting level
        QTemporaryDir dir;
        write(dir.filePath("schedule.toml"), "[score_levels]\nExtending = 95\nProficient = 85\n");
        const auto custom = Importer::loadScoreLevels(dir.filePath("schedule.toml"));
        QCOMPARE(custom.extending, 95.0);
        QCOMPARE(custom.developing, 80.0);
    }

    void startingLevelsFindPlansWithoutCanvasIds() {
        // A plan from 0.2.0: assignment objectives, but no canvas_assignment lines.
        QTemporaryDir dir;
        write(dir.filePath("plan.toml"), "[[objective]]\nid = \"bits\"\ntitle = \"Bits and Binary\"\n\n"
                                         "[[objective]]\nid = \"mine\"\ntitle = \"My own objective\"\n");
        write(dir.filePath("roster.toml"), "[[student]]\nname = \"Mara\"\ncanvas_id = \"1\"\n");
        write(dir.filePath("mastery.csv"), "date,student,objective,level,evidence\n");
        Importer::ClassDraft draft;
        draft.objectives = {{"bits-and-binary", "Bits and Binary", "", QDate(), "31", 10, ""}};
        Importer::Score score;
        score.canvasUser = "1";
        score.assignment = "31";
        score.score = 9;
        draft.scores = {score};
        QString error;
        QCOMPARE(Importer::seedLevels(dir.path(), draft, {}, &error), 1);
        QCOMPARE(Classbook::loadMastery(dir.filePath("mastery.csv")).value(Classbook::masteryKey("Mara", "bits")), QString("Proficient"));
        QCOMPARE(Importer::seedLevels(dir.path(), draft, {}, &error), 0); // never twice
    }

    void setupTicksOnlyThisSemestersClasses() {
        auto course = [](int id, const char *name, int students, const char *term, const char *end) {
            return QJsonObject{{"id", id}, {"name", name}, {"total_students", students},
                               {"term", QJsonObject{{"name", term}, {"end_at", end}}}};
        };
        const QJsonArray courses{
            course(1, "Physics", 15, "2026/2027 - School - 1st Semester", "2026-12-19T07:59:00Z"),
            course(2, "Physics", 15, "2026/2027 - School - 2nd Semester", "2027-05-22T06:59:00Z"),
            course(3, "Teacher's Assistant", 1, "2026/2027 - School - 1st Semester", "2026-12-19T07:59:00Z"),
            course(4, "Physics Sandbox", 0, "Default Term", ""),
            course(5, "Chapel", 11, "2024/2025 - School - 2nd Semester", "2025-07-31T07:00:00Z"),
            course(6, "Advisory", 20, "2026/2027 - School - 1st Semester", "2026-12-19T07:59:00Z")};
        auto drafts = Importer::draftsFromCanvasCourses(courses, QDate(2026, 11, 9));
        QCOMPARE(drafts.size(), 6);
        QVERIFY(!drafts[5].selected);
        QCOMPARE(drafts[5].note, QString("Advisory"));
        QVERIFY(drafts[0].selected);
        QVERIFY(!drafts[1].selected);
        QCOMPARE(drafts[1].note, QString("2nd Semester"));
        QVERIFY(!drafts[2].selected);
        QVERIFY(!drafts[3].selected);
        QVERIFY(!drafts[4].selected);
        // In January the spring copy is the one under way.
        drafts = Importer::draftsFromCanvasCourses(courses, QDate(2027, 1, 11));
        QVERIFY(!drafts[0].selected);
        QVERIFY(drafts[1].selected);
    }

    void nextSemesterTakesOverTheFolder() {
        QTemporaryDir dir;
        QDir().mkpath(dir.filePath("physics"));
        write(dir.filePath("physics/class.toml"),
              "name = \"Physics\"\nday = \"A\"\nblock = 2\nsample = false\ncanvas_course = \"10\"\n");
        write(dir.filePath("physics/plan.toml"),
              "[[objective]]\nid = \"forces\"\ntitle = \"Forces\"\nweek = \"2026-09-07\"\ncanvas_assignment = \"100\"\n");
        write(dir.filePath("physics/mastery.csv"), "date,student,objective,level,evidence\n2026-10-01,Mara,forces,Proficient,\n");
        Importer::ClassDraft fall, spring, otherSection;
        fall.name = spring.name = otherSection.name = "Physics";
        fall.canvasCourse = "10";
        fall.termEnd = QDate(2026, 12, 19);
        spring.canvasCourse = "11";
        spring.termEnd = QDate(2027, 5, 22);
        spring.term = "2nd Semester";
        otherSection.canvasCourse = "12";
        otherSection.termEnd = QDate(2026, 12, 19);

        // Another section this semester gets its own folder.
        QVector<Importer::ClassDraft> chosen{otherSection};
        Importer::assignIds(dir.path(), &chosen, {fall, spring, otherSection});
        QCOMPARE(chosen[0].id, QString("physics-2"));
        QVERIFY(chosen[0].continues.isEmpty());

        // Next semester's course takes over, plan and levels kept.
        spring.objectives = {{"forces", "Forces", "", QDate(), "200", 10, "Dynamics"},
                             {"waves", "Waves", "", QDate(2027, 1, 11), "201", 10, "Waves"}};
        spring.students = {{"Mara", "1", ""}};
        chosen = {spring};
        Importer::assignIds(dir.path(), &chosen, {fall, spring});
        QCOMPARE(chosen[0].id, QString("physics"));
        QCOMPARE(chosen[0].continues, QString("10"));
        QString report, error;
        QVERIFY(Importer::writeClass(dir.path(), chosen[0], &report, &error));
        QVERIFY(report.contains("now follows 2nd Semester"));
        QCOMPARE(Importer::addNewObjectives(dir.filePath("physics"), chosen[0], &error), 1); // Forces is there by title
        const ClassInfo info = Classbook::loadClass(dir.filePath("physics"));
        QCOMPARE(info.objectives.size(), 2);
        QCOMPARE(info.objectives[1].id, QString("waves"));
        QCOMPARE(info.objectives[1].group, QString("Waves"));
        QCOMPARE(info.day, QString("A"));
        QCOMPARE(Classbook::loadMastery(dir.filePath("physics/mastery.csv")).value(Classbook::masteryKey("Mara", "forces")),
                 QString("Proficient"));
        QFile file(dir.filePath("physics/class.toml"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray classToml = file.readAll();
        QVERIFY(classToml.contains("canvas_course = \"11\""));
        QVERIFY(classToml.contains("earlier_canvas_courses = [\"10\"]"));
        // Running setup again finds it by its new course and adds nothing twice.
        chosen = {spring};
        Importer::assignIds(dir.path(), &chosen, {spring});
        QCOMPARE(chosen[0].id, QString("physics"));
        QVERIFY(chosen[0].continues.isEmpty());
        QCOMPARE(Importer::addNewObjectives(dir.filePath("physics"), chosen[0], &error), 0);
    }

    void groupsRollUpToTheLowestLevel() {
        QCOMPARE(Classbook::rollUp({"Proficient", "Developing", "Extending"}), QString("Developing"));
        QCOMPARE(Classbook::rollUp({"Proficient", "", "Extending"}), QString("Proficient")); // unset ones left out
        QCOMPARE(Classbook::rollUp({"", ""}), QString());
    }

    void setupAddsCanvasGroupsToExistingPlans() {
        QTemporaryDir dir;
        const QString plan = "# my notes stay\n\n[[objective]]\nid = \"bits\"\ntitle = \"Bits and Binary\"\nidea = \"\"\n\n"
                             "[[objective]]\nid = \"net\"\ntitle = \"Renamed by me\"\ncanvas_assignment = \"32\"\n\n"
                             "[[objective]]\nid = \"mine\"\ntitle = \"My own objective\"\n";
        write(dir.filePath("plan.toml"), plan.toUtf8());
        Importer::ClassDraft draft;
        Importer::DraftObjective a{"bits-and-binary", "Bits and Binary", "", QDate(), "31", 10, "Digital Information"};
        Importer::DraftObjective b{"networks", "Networks", "", QDate(), "32", 10, "The Internet"};
        draft.objectives = {a, b};
        QString error;
        QCOMPARE(Importer::addGroups(dir.path(), draft, &error), 2);
        const ClassInfo info = Classbook::loadClass(dir.path());
        QCOMPARE(info.objectives.size(), 3);
        QCOMPARE(info.objectives[0].group, QString("Digital Information"));
        QCOMPARE(info.objectives[1].group, QString("The Internet"));
        QCOMPARE(info.objectives[2].group, QString());
        QFile file(dir.filePath("plan.toml"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(file.readAll().startsWith("# my notes stay"));
        QCOMPARE(Importer::addGroups(dir.path(), draft, &error), 0); // never twice
    }

    void studentPageSuggestsTheLowestOldestFirst() {
        QTemporaryDir dir;
        QString report, error;
        QVERIFY(Samples::init(dir.path(), false, &report, &error));
        QDir().mkpath(dir.filePath("demo"));
        write(dir.filePath("demo/class.toml"), "name = \"Demo\"\n");
        write(dir.filePath("demo/roster.toml"), "[[student]]\nname = \"Mara\"\n");
        write(dir.filePath("demo/plan.toml"),
              "[[objective]]\nid = \"a\"\ntitle = \"A\"\ngroup = \"Kinematics\"\nweek = \"2026-09-07\"\n"
              "[[objective]]\nid = \"b\"\ntitle = \"B\"\ngroup = \"Kinematics\"\nweek = \"2026-09-14\"\n"
              "[[objective]]\nid = \"c\"\ntitle = \"C\"\ngroup = \"Forces\"\nweek = \"2026-09-21\"\n"
              "[[objective]]\nid = \"d\"\ntitle = \"D\"\ngroup = \"Forces\"\nweek = \"2026-09-28\"\n"
              "[[objective]]\nid = \"e\"\ntitle = \"E\"\ngroup = \"Forces\"\nweek = \"2026-12-07\"\n");
        write(dir.filePath("demo/mastery.csv"), "date,student,objective,level,evidence\n"
                                                "2026-09-10,Mara,a,Proficient,\n2026-09-20,Mara,b,Developing,\n"
                                                "2026-09-25,Mara,c,Developing,\n");
        Backend backend(dir.path());
        backend.setClock(QDateTime(QDate(2026, 11, 9), QTime(8, 30)));
        backend.reload();
        backend.selectClassId("demo");
        QCOMPARE(backend.groupLevels().value("Mara|Kinematics").toString(), QString("Developing"));
        QCOMPARE(backend.groupLevels().value("Mara|Forces").toString(), QString("Developing"));
        const QVariantMap page = backend.studentReport("Mara");
        QCOMPARE(page.value("taught").toInt(), 4);
        QCOMPARE(page.value("assessed").toInt(), 3);
        const QVariantList focus = page.value("focus").toList();
        QCOMPARE(focus.size(), 2);
        QCOMPARE(focus[0].toMap().value("id").toString(), QString("b")); // same level: the older one first
        QCOMPARE(focus[0].toMap().value("target").toString(), QString("Proficient"));
        QCOMPARE(page.value("unassessed").toList().first().toMap().value("id").toString(), QString("d"));
        QCOMPARE(page.value("comingUp").toList().first().toMap().value("id").toString(), QString("e"));
        QCOMPARE(page.value("groups").toList().size(), 2);
    }

    void wordDocumentsGetMarkdownNames() {
        QTemporaryDir dir;
        write(dir.filePath("long-range-plan.docx"), "x");
        write(dir.filePath("syllabus.docx"), "x");
        write(dir.filePath("syllabus.md"), "# From Canvas\n");
        QCOMPARE(QFileInfo(Documents::markdownNameFor(dir.filePath("long-range-plan.docx"))).fileName(), QString("long-range-plan.md"));
        // syllabus.md is the Canvas syllabus, so the Word one gets its own name.
        QCOMPARE(QFileInfo(Documents::markdownNameFor(dir.filePath("syllabus.docx"))).fileName(), QString("syllabus-document.md"));
        // A copy OmaMastery made earlier is its own to replace.
        write(dir.filePath("long-range-plan.md"), "<!-- Markdown copy of long-range-plan.docx, made by OmaMastery -->\n");
        QCOMPARE(QFileInfo(Documents::markdownNameFor(dir.filePath("long-range-plan.docx"))).fileName(), QString("long-range-plan.md"));
    }

    void setupMakesShortFolderNames() {
        QCOMPARE(Importer::slug("AP Computer Science Principles - Block 1A"), QString("ap-computer-science-principles-block-1a"));
        QCOMPARE(Importer::slug("  Español: Nivel II! "), QString("espa-ol-nivel-ii"));
        QVERIFY(Importer::slug("A very long course name that keeps going and going forever").size() <= 40);
    }

    void classbookReadsTheRoster() {
        QTemporaryDir dir;
        QDir().mkpath(dir.filePath("c"));
        write(dir.filePath("c/class.toml"), "name = \"Real\"\nsample = false\n");
        write(dir.filePath("c/roster.toml"), "[[student]]\nname = \"Mara\"\ncanvas_id = \"1\"\n\n[[student]]\nname = \"Teo\"\n");
        const ClassInfo info = Classbook::loadClass(dir.filePath("c"));
        QCOMPARE(info.students, QStringList({"Mara", "Teo"}));
        QVERIFY(!info.sample);
    }

    void agentGuideFencesOffRealStudents() {
        QVERIFY(Samples::agentsGuide().contains("Never open `roster.toml`, `mastery.csv` or `notes.md`"));
        QTemporaryDir dir;
        const QString path = dir.filePath("AGENTS.md");
        write(path, "# My own guide\n");
        Samples::addRealClassRules(path);
        Samples::addRealClassRules(path);
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QString text = QString::fromUtf8(file.readAll());
        QVERIFY(text.startsWith("# My own guide"));
        QCOMPARE(text.count("## Real classes"), 1);
        QCOMPARE(text.count("student-notes/"), 1);
        // A guide from before student notes gets the one line, once.
        write(path, "# Old guide\nNever open `roster.toml`.\n");
        Samples::addRealClassRules(path);
        Samples::addRealClassRules(path);
        QCOMPARE(readText(path).count("student-notes/"), 1);
    }

    // A made-up class for Finish Strong: Mara has work below Proficient, Teo is
    // Proficient everywhere, Ines is at Extending, Sol has no levels yet.
    static ClassInfo finishStrongClass(QTemporaryDir &dir) {
        QDir().mkpath(dir.filePath("demo"));
        write(dir.filePath("demo/class.toml"), "name = \"Physics\"\nsample = false\ncanvas_course = \"55\"\n");
        write(dir.filePath("demo/roster.toml"),
              "[[student]]\nname = \"Mara Quill\"\ncanvas_id = \"1\"\n\n[[student]]\nname = \"Teo\"\ncanvas_id = 2\n\n"
              "[[student]]\nname = \"Ines\"\ncanvas_id = \"3\"\n\n[[student]]\nname = \"Sol\"\n");
        write(dir.filePath("demo/plan.toml"),
              "[[objective]]\nid = \"a\"\ntitle = \"Graph motion\"\ngroup = \"Kinematics\"\nweek = \"2026-09-07\"\n"
              "[[objective]]\nid = \"b\"\ntitle = \"Use C++ & vectors\"\ngroup = \"Kinematics\"\nweek = \"2026-09-14\"\n"
              "[[objective]]\nid = \"c\"\ntitle = \"Free-body diagrams\"\ngroup = \"Forces\"\nweek = \"2026-09-21\"\n"
              "[[objective]]\nid = \"d\"\ntitle = \"Later\"\ngroup = \"Forces\"\nweek = \"2026-12-07\"\n");
        write(dir.filePath("demo/mastery.csv"), "date,student,objective,level,evidence\n"
              "2026-09-10,Mara Quill,a,Beginning,\n2026-09-20,Mara Quill,b,Developing,\n2026-09-25,Mara Quill,c,Beginning,\n"
              "2026-09-10,Teo,a,Proficient,\n2026-09-20,Teo,b,Proficient,\n2026-09-25,Teo,c,Extending,\n"
              "2026-09-10,Ines,a,Extending,\n2026-09-20,Ines,b,Extending,\n"
              "2026-12-08,Mara Quill,d,Not yet,\n");
        return Classbook::loadClass(dir.filePath("demo"));
    }

    void nowFollowsDatedMeetingsOnRotatingDays() {
        QTemporaryDir dir;
        QString report, error;
        QVERIFY(Samples::init(dir.path(), true, &report, &error));
        // Wednesday Nov 4 runs in reverse: Advanced CS first, AP CSP after lunch.
        write(dir.filePath("meetings.toml"),
              "[[meeting]]\ndate = \"2026-11-04\"\nclass = \"advanced-cs\"\nblock = 2\nstart = \"08:00\"\nend = \"09:15\"\nroom = \"CH1\"\n\n"
              "[[meeting]]\ndate = \"2026-11-04\"\nclass = \"ap-csp\"\nblock = 1\nstart = \"12:20\"\nend = \"13:35\"\nroom = \"101\"\n\n"
              "[[meeting]]\ndate = \"2026-11-04\"\nclass = \"gone\"\nblock = 3\nstart = \"10:00\"\nend = \"11:00\"\nroom = \"\"\n\n"
              "[[meeting]]\ndate = \"not a date\"\nclass = \"ap-csp\"\nblock = 1\nstart = \"08:00\"\nend = \"09:00\"\n");
        Classbook book(dir.path());
        Schedule schedule;
        QVERIFY(schedule.load(book.schedulePath()));
        QCOMPARE(schedule.meetingCount(), 3);
        const auto classes = book.loadClasses();

        NowInfo now = Classbook::now(classes, schedule, QDateTime(QDate(2026, 11, 4), QTime(8, 30)));
        QCOMPARE(now.status, NowInfo::Now);
        QCOMPARE(classes[now.index].id, QString("advanced-cs"));
        QCOMPARE(now.text, QString("A day · Block 2 · now until 9:15"));

        // A class folder that's gone is skipped; the next real class is AP CSP.
        now = Classbook::now(classes, schedule, QDateTime(QDate(2026, 11, 4), QTime(9, 30)));
        QCOMPARE(now.status, NowInfo::Next);
        QCOMPARE(classes[now.index].id, QString("ap-csp"));
        QCOMPARE(now.text, QString("A day · Block 1 · next at 12:20"));

        now = Classbook::now(classes, schedule, QDateTime(QDate(2026, 11, 4), QTime(14, 0)));
        QCOMPARE(now.status, NowInfo::None);
        QCOMPARE(now.text, QString("A day · done for today"));

        // A day with no dated meetings still uses the bell table.
        now = Classbook::now(classes, schedule, QDateTime(QDate(2026, 11, 2), QTime(8, 30)));
        QCOMPARE(classes[now.index].id, QString("ap-csp"));
        // A day off is still a day off.
        now = Classbook::now(classes, schedule, QDateTime(QDate(2026, 11, 11), QTime(8, 30)));
        QCOMPARE(now.index, -1);
    }

    void brokenMeetingsFileFallsBackToBells() {
        QTemporaryDir dir;
        QString report, error;
        QVERIFY(Samples::init(dir.path(), true, &report, &error));
        write(dir.filePath("meetings.toml"), "[[meeting]\nbroken");
        Classbook book(dir.path());
        Schedule schedule;
        QVERIFY(schedule.load(book.schedulePath()));
        QCOMPARE(schedule.meetingCount(), 0);
        const NowInfo now = Classbook::now(book.loadClasses(), schedule, QDateTime(QDate(2026, 11, 2), QTime(8, 30)));
        QCOMPARE(now.status, NowInfo::Now);
    }

    void datedMeetingsComeFromBlackbaud() {
        const QJsonArray meetings{
            QJsonObject{{"section_id", 7}, {"block_name", "Block 8"}, {"room_name", "CH1"},
                        {"meeting_date", "2026-12-03T00:00:00"}, {"start_time", "1900-01-01T08:00:00-08:00"},
                        {"end_time", "1900-01-01T09:15:00-08:00"}},
            QJsonObject{{"section_id", 7}, {"block_name", "Block 8"}, {"meeting_date", "2026-12-01T00:00:00"},
                        {"start_time", "1900-01-01T12:45:00-08:00"}, {"end_time", "1900-01-01T14:00:00-08:00"}},
            QJsonObject{{"section_id", 7}, {"block_name", "Block 8"}, {"meeting_date", "2026-12-02T00:00:00"}}};
        const auto dated = Importer::datedMeetings(meetings);
        QCOMPARE(dated.size(), 2); // the one with no times is left out
        QCOMPARE(dated[0].date, QDate(2026, 12, 1));
        QCOMPARE(dated[0].start, QTime(12, 45));
        QCOMPARE(dated[1].block, 8);
        QCOMPARE(dated[1].room, QString("CH1"));

        QTemporaryDir dir;
        QDir().mkpath(dir.filePath("adv"));
        write(dir.filePath("adv/class.toml"), "name = \"Advanced\"\nblackbaud_section = \"7\"\n");
        QString report;
        QVERIFY(Importer::writeMeetings(dir.path(), dated, QDate(2026, 11, 30), QDate(2027, 2, 21), &report));
        QVERIFY(report.startsWith("2 class meetings"));
        Schedule schedule;
        write(dir.filePath("schedule.toml"), Samples::scheduleToml().toUtf8());
        QVERIFY(schedule.load(dir.filePath("schedule.toml")));
        QCOMPARE(schedule.meetingsOn(QDate(2026, 12, 3)).size(), 1);
        QCOMPARE(schedule.meetingsOn(QDate(2026, 12, 3)).first().classId, QString("adv"));
        // No class here for a section: nothing to write.
        QVERIFY(!Importer::writeMeetings(dir.path(), {{QDate(2026, 12, 1), "99", 1, QTime(8, 0), QTime(9, 0), ""}},
                                         QDate(2026, 11, 30), QDate(2026, 12, 27), &report));
    }

    static QString readText(const QString &path) {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    }

    void studentNoteNamesMatchOmaLocker() {
        // OmaLocker's note_name, so both apps open the same file.
        QCOMPARE(StudentNotes::noteName("Mara Quill"), QString("Mara Quill"));
        QCOMPARE(StudentNotes::noteName("Sam: the Second"), QString("Sam - the Second"));
        QCOMPARE(StudentNotes::noteName("A/B #1 [x]?"), QString("A-B -1 -x--"));
        QCOMPARE(StudentNotes::noteName("  ..Dot.  "), QString("Dot"));
        QCOMPARE(StudentNotes::noteName("..."), QString("Untitled"));
    }

    void studentNotesGoInTheTeachersLocker() {
        QTemporaryDir dir;
        const QString locker = dir.filePath("Locker");
        QDir().mkpath(locker + "/People");
        write(locker + "/Me.md", "---\ntype: person\nrole: teacher\n---\n# Me\n");
        qputenv("OMALOCKER_LOCKER", locker.toUtf8());
        QString error;
        const QString path = StudentNotes::add(dir.filePath("Classes"), "Mara Quill", "Physics", QDate(2026, 12, 1),
                                               "Explained  free-body\ndiagrams to her group", &error);
        QCOMPARE(path, locker + "/People/Mara Quill.md");
        QCOMPARE(QFile::permissions(path) & (QFileDevice::ReadGroup | QFileDevice::ReadOther), QFileDevice::Permissions());
        QString text = readText(path);
        QVERIFY(text.startsWith("---\ntype: person\nrole: student\nshare:\n  - private\n---\n# Mara Quill\n"));
        // OmaLocker's block sits above the notes, so its import keeps them below.
        QVERIFY(text.indexOf("<!-- /omalocker:omamastery -->") < text.indexOf("## My notes"));
        QVERIFY(text.endsWith("## My notes\n- 2026-12-01 · Physics: Explained free-body diagrams to her group\n"));

        StudentNotes::add(dir.filePath("Classes"), "Mara Quill", "AP Physics: Mechanics", QDate(2026, 12, 3), "Retook it: Proficient", &error);
        text = readText(path);
        QVERIFY(text.endsWith("- 2026-12-01 · Physics: Explained free-body diagrams to her group\n"
                              "- 2026-12-03 · AP Physics- Mechanics: Retook it: Proficient\n"));
        const auto notes = StudentNotes::read(path);
        QCOMPARE(notes.size(), 2);
        QCOMPARE(notes[0].date, QDate(2026, 12, 3)); // newest first
        QCOMPARE(notes[0].className, QString("AP Physics- Mechanics"));
        QCOMPARE(notes[0].text, QString("Retook it: Proficient"));
        qunsetenv("OMALOCKER_LOCKER");
    }

    void studentNotesKeepTheTeachersWordsAndOmaLockersBlock() {
        QTemporaryDir dir;
        const QString locker = dir.filePath("Locker");
        QDir().mkpath(locker + "/People");
        write(locker + "/Me.md", "role: teacher\n");
        qputenv("OMALOCKER_LOCKER", locker.toUtf8());
        // As OmaLocker writes it when a note existed before its block: block after My notes.
        write(locker + "/People/Teo.md",
              "---\ntype: person\n---\n# Teo\n\n## My notes\nLoves labs.\n- 2026-11-30 · Physics: First note\n\n\n"
              "<!-- omalocker:omamastery -->\n### [[Physics]]\n<!-- /omalocker:omamastery -->\n\n## Family\nCall Tuesdays.\n");
        QString error;
        QVERIFY(!StudentNotes::add(dir.filePath("Classes"), "Teo", "Physics", QDate(2026, 12, 1), "Second note", &error).isEmpty());
        const QString text = readText(locker + "/People/Teo.md");
        QVERIFY(text.contains("Loves labs.\n- 2026-11-30 · Physics: First note\n- 2026-12-01 · Physics: Second note\n\n<!-- omalocker:omamastery -->"));
        QVERIFY(text.endsWith("## Family\nCall Tuesdays.\n"));
        // A note can't open an OmaLocker block or start a heading of its own.
        StudentNotes::add(dir.filePath("Classes"), "Teo", "Physics", QDate(2026, 12, 2), "<!-- omalocker:x -->\n## Hi", &error);
        QVERIFY(readText(locker + "/People/Teo.md").contains("- 2026-12-02 · Physics: <! -- omalocker:x --> ## Hi\n"));
        QVERIFY(StudentNotes::add(dir.filePath("Classes"), "Teo", "Physics", QDate(2026, 12, 2), "   \n", &error).isEmpty());
        qunsetenv("OMALOCKER_LOCKER");
    }

    void studentNotesWithoutALockerStayInClasses() {
        QTemporaryDir dir;
        qputenv("OMALOCKER_LOCKER", dir.filePath("no-locker").toUtf8());
        QString error;
        const QString path = StudentNotes::add(dir.filePath("Classes"), "Ines", "Robotics", QDate(2026, 12, 1), "Wired the sensor", &error);
        QCOMPARE(path, dir.filePath("Classes/student-notes/Ines.md"));
        QCOMPARE(QFile::permissions(dir.filePath("Classes/student-notes")) & (QFileDevice::ReadOther | QFileDevice::ReadGroup), QFileDevice::Permissions());
        const QString text = readText(path);
        QVERIFY(!text.contains("omalocker"));
        QVERIFY(text.endsWith("## My notes\n- 2026-12-01 · Robotics: Wired the sensor\n"));
        // A student's page lists them through the backend, newest first.
        QString report;
        QVERIFY(Samples::init(dir.filePath("Classes"), false, &report, &error));
        QDir().mkpath(dir.filePath("Classes/demo"));
        write(dir.filePath("Classes/demo/class.toml"), "name = \"Robotics\"\n");
        write(dir.filePath("Classes/demo/roster.toml"), "[[student]]\nname = \"Ines\"\n");
        Backend backend(dir.filePath("Classes"));
        backend.setClock(QDateTime(QDate(2026, 12, 2), QTime(9, 0)));
        backend.reload();
        backend.selectClassId("demo");
        QCOMPARE(backend.addStudentNote("Ines", "Helped Teo debug"), QString());
        const QVariantList notes = backend.studentNotes("Ines");
        QCOMPARE(notes.size(), 2);
        QCOMPARE(notes[0].toMap().value("text").toString(), QString("Helped Teo debug"));
        QCOMPARE(notes[0].toMap().value("date").toString(), QString("2026-12-02"));
        QVERIFY(!backend.studentNotesPlace("Ines").value("locker").toBool());
        // The agent guide fences the folder off.
        QVERIFY(readText(dir.filePath("Classes/AGENTS.md")).isEmpty() || Samples::realClassRules().contains("student-notes/"));
        qunsetenv("OMALOCKER_LOCKER");
    }

    // ---- Struggle wall ----

    // A real class with two objectives and a few posts, in a fresh folder.
    static ClassInfo struggleClass(QTemporaryDir &dir, bool sample) {
        const QString classDir = dir.filePath("Classes/physics");
        QDir().mkpath(classDir);
        write(classDir + "/class.toml", sample ? "name = \"Physics\"\nsample = true\n" : "name = \"Physics\"\n");
        write(classDir + "/plan.toml",
              "[[objective]]\nid = \"ph-forces\"\ntitle = \"Draw a free-body diagram of the forces on an object\"\nidea = \"Systems\"\nweek = \"2026-11-30\"\n\n"
              "[[objective]]\nid = \"ph-ramps\"\ntitle = \"Find the normal force on a ramp\"\nidea = \"Systems\"\nweek = \"2026-12-07\"\n\n"
              "[[objective]]\nid = \"ph-energy\"\ntitle = \"Use conservation of energy\"\nidea = \"Systems\"\nweek = \"2027-01-11\"\n");
        QString error;
        auto post = [&](const QDateTime &when, const QString &text) { QVERIFY(Struggles::add(classDir, when, text, &error)); };
        post(QDateTime(QDate(2026, 12, 1), QTime(9, 0)), "Old post from two weeks ago about energy");
        post(QDateTime(QDate(2026, 12, 9), QTime(10, 5)), "why isn't the normal force on a ramp just mg");
        post(QDateTime(QDate(2026, 12, 10), QTime(11, 0)), "ramp problems: which way does the normal force point");
        post(QDateTime(QDate(2026, 12, 10), QTime(12, 0)), "I don't know which forces go on a free-body diagram");
        post(QDateTime(QDate(2026, 12, 11), QTime(8, 0)), "some kids keep bullying me in the hallway");
        post(QDateTime(QDate(2026, 12, 11), QTime(9, 0)), "what even is a vector");
        return Classbook::loadClass(classDir);
    }

    // A stand-in agent: saves what it was sent, answers with fixed Markdown.
    static QString fakeAgent(QTemporaryDir &dir, const QString &saveTo) {
        const QString script = dir.filePath("agent.sh");
        write(script, QStringLiteral("#!/bin/sh\ncat > \"%1\"\nprintf '## Trends\\n- Ramps\\n'\n").arg(saveTo).toUtf8());
        QFile::setPermissions(script, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        return script;
    }

    void strugglePostsAreOneSafeAnonymousLineEach() {
        QTemporaryDir dir;
        QDir().mkpath(dir.filePath("c"));
        QString error;
        QVERIFY(Struggles::add(dir.filePath("c"), QDateTime(QDate(2026, 12, 14), QTime(9, 41)),
                               "line one\nline two <!-- x -->\x07", &error));
        QVERIFY(Struggles::add(dir.filePath("c"), QDateTime(QDate(2026, 12, 14), QTime(10, 2)), QString(600, 'a'), &error));
        QVERIFY(!Struggles::add(dir.filePath("c"), QDateTime::currentDateTime(), "  \n ", &error));
        QVERIFY(!Struggles::add(dir.filePath("missing"), QDateTime::currentDateTime(), "hi", &error));
        const QString text = readText(Struggles::path(dir.filePath("c")));
        QVERIFY(text.contains("- 2026-12-14 09:41 · line one line two <! -- x -->\n"));
        QCOMPARE(QFile::permissions(Struggles::path(dir.filePath("c"))) & (QFileDevice::ReadOther | QFileDevice::ReadGroup),
                 QFileDevice::Permissions());
        const auto posts = Struggles::read(dir.filePath("c"));
        QCOMPARE(posts.size(), 2);
        QCOMPARE(posts[0].text.size(), 500); // newest first, cut to 500
        QCOMPARE(posts[1].text, QString("line one line two <! -- x -->"));
    }

    void struggleDigestGroupsPostsByObjective() {
        QTemporaryDir dir;
        const ClassInfo info = struggleClass(dir, false);
        const QDate today(2026, 12, 14);
        const auto d = Struggles::digest(info, Struggles::read(info.dir), today, QDateTime(QDate(2026, 12, 10), QTime(11, 30)));
        QCOMPARE(d.total, 5); // the December 1 post is older than a week
        QCOMPARE(d.fresh, 3);
        QCOMPARE(d.forTeacher.size(), 1);
        QVERIFY(d.forTeacher[0].text.contains("bullying"));
        QCOMPARE(d.themes.size(), 3);
        QCOMPARE(d.themes[0].objectiveId, QString("ph-ramps"));
        QCOMPARE(d.themes[0].posts.size(), 2);
        QCOMPARE(d.themes[1].objectiveId, QString("ph-forces"));
        QCOMPARE(d.themes[2].objectiveId, QString()); // "what even is a vector"
        QVERIFY(d.words.contains("normal (2)"));
        QVERIFY(Struggles::needsTeacher("I want to hurt myself"));
        QVERIFY(!Struggles::needsTeacher("the cutting plane in the diagram"));
    }

    void struggleSummaryForARealClassNeverCallsTheAgent() {
        QTemporaryDir dir;
        const ClassInfo info = struggleClass(dir, false);
        const QString called = dir.filePath("agent-called");
        qputenv("OMAMASTERY_SUMMARY_AGENT", fakeAgent(dir, called).toUtf8());
        qputenv("OMAMASTERY_SCHOOL_CONFIG", dir.filePath("no-policy.toml").toUtf8());
        QVERIFY(!Struggles::aiAllowed(info));
        auto result = Struggles::summarize(info, QDateTime(QDate(2026, 12, 14), QTime(6, 30)));
        QVERIFY(result.ok);
        QVERIFY(!result.ai);
        QVERIFY(!QFile::exists(called));
        const QString summary = readText(result.path);
        QVERIFY(summary.contains("No AI read these posts"));
        QVERIFY(summary.contains("## Read these yourself first"));
        QVERIFY(summary.contains("- Find the normal force on a ramp: 2 posts (2 new)"));
        QCOMPARE(Struggles::lastSummary(info.dir), QDateTime(QDate(2026, 12, 14), QTime(6, 30)));
        QCOMPARE(QFile::permissions(result.path) & (QFileDevice::ReadOther | QFileDevice::ReadGroup), QFileDevice::Permissions());

        // Only the school's own policy file turns AI on for real classes.
        write(dir.filePath("policy.toml"), "struggles_ai_real_classes = true\n");
        qputenv("OMAMASTERY_SCHOOL_CONFIG", dir.filePath("policy.toml").toUtf8());
        QVERIFY(Struggles::aiAllowed(info));
        result = Struggles::summarize(info, QDateTime(QDate(2026, 12, 14), QTime(7, 0)));
        QVERIFY(result.ai);
        QVERIFY(QFile::exists(called));
        qunsetenv("OMAMASTERY_SUMMARY_AGENT");
        qunsetenv("OMAMASTERY_SCHOOL_CONFIG");
    }

    void struggleAgentNeverSeesPostsForTheTeacher() {
        QTemporaryDir dir;
        const ClassInfo info = struggleClass(dir, true);
        const QString prompt = dir.filePath("prompt.txt");
        qputenv("OMAMASTERY_SUMMARY_AGENT", fakeAgent(dir, prompt).toUtf8());
        const auto result = Struggles::summarize(info, QDateTime(QDate(2026, 12, 14), QTime(6, 30)));
        QVERIFY(result.ok);
        QVERIFY(result.ai);
        const QString sent = readText(prompt);
        QVERIFY(sent.contains("normal force on a ramp just mg"));
        QVERIFY(!sent.contains("bullying"));
        QVERIFY(!sent.contains("two weeks ago"));
        const QString summary = readText(result.path);
        QVERIFY(summary.contains("Written by your AI agent from 4 anonymous posts"));
        QVERIFY(summary.contains("some kids keep bullying me"));
        QVERIFY(summary.endsWith("## Trends\n- Ramps\n"));

        // An agent that fails leaves a summary worked out by code.
        qputenv("OMAMASTERY_SUMMARY_AGENT", "false");
        const auto fallback = Struggles::summarize(info, QDateTime(QDate(2026, 12, 14), QTime(7, 0)));
        QVERIFY(fallback.ok);
        QVERIFY(!fallback.ai);
        QVERIFY(!fallback.error.isEmpty());
        QVERIFY(readText(fallback.path).contains("## By objective"));
        qunsetenv("OMAMASTERY_SUMMARY_AGENT");
    }

    void struggleWallShowsInTheAppAndTheAgentGuide() {
        QTemporaryDir dir;
        QString report, error;
        qputenv("OMAMASTERY_NOW", "2026-12-14T06:30:00");
        QVERIFY(Samples::init(dir.filePath("Classes"), true, &report, &error));
        qunsetenv("OMAMASTERY_NOW");
        QVERIFY(report.contains("ap-csp/struggles.md"));
        Backend backend(dir.filePath("Classes"));
        backend.setClock(QDateTime(QDate(2026, 12, 14), QTime(9, 0)));
        backend.selectClassId("ap-csp");
        const QVariantMap wall = backend.struggles();
        QCOMPARE(wall.value("posts").toList().size(), 9);
        QCOMPARE(wall.value("forTeacher").toInt(), 1);
        QVERIFY(wall.value("ai").toBool());
        QCOMPARE(wall.value("posts").toList()[0].toMap().value("day").toString(), QString("Today"));

        // A mastery click doesn't work the wall out again; a new post does.
        QSignalSpy spy(&backend, &Backend::strugglesChanged);
        backend.setLevel("Ava", "csp-search", "Proficient");
        backend.reload();
        QCOMPARE(spy.count(), 0);
        QVERIFY(Struggles::add(dir.filePath("Classes/ap-csp"), QDateTime(QDate(2026, 12, 14), QTime(8, 50)), "what is a packet", &error));
        backend.reload();
        QCOMPARE(spy.count(), 1);
        QCOMPARE(backend.struggles().value("posts").toList().size(), 10);

        // Agents are kept out of a real class's wall, in new guides and old ones.
        QVERIFY(Samples::realClassRules().contains("struggles.md"));
        const QString old = dir.filePath("old-AGENTS.md");
        write(old, "Never open `roster.toml`.\nNever open anything in `student-notes/`.\n");
        Samples::addRealClassRules(old);
        Samples::addRealClassRules(old);
        QCOMPARE(readText(old).count("struggles.md"), 1);
    }

    void finishStrongCardsFollowTheStudentPageRule() {
        QTemporaryDir dir;
        const ClassInfo info = finishStrongClass(dir);
        const auto cards = FinishStrong::cards(info, QDate(2026, 11, 30));
        QCOMPARE(cards.size(), 4);
        // Mara: lowest first, then the earliest taught; "d" isn't taught yet.
        QCOMPARE(cards[0].kind, FinishStrong::Card::Focus);
        QCOMPARE(cards[0].canvasId, QString("1"));
        QCOMPARE(cards[0].steps.size(), 3);
        QCOMPARE(cards[0].steps[0].id, QString("a"));
        QCOMPARE(cards[0].steps[1].id, QString("c"));
        QCOMPARE(cards[0].steps[2].id, QString("b"));
        QCOMPARE(cards[0].steps[2].target, QString("Proficient"));
        // Teo: nothing below Proficient, so a stretch; a number id works too.
        QCOMPARE(cards[1].kind, FinishStrong::Card::Stretch);
        QCOMPARE(cards[1].canvasId, QString("2"));
        QCOMPARE(cards[1].steps.size(), 2);
        QCOMPARE(cards[1].steps[0].target, QString("Extending"));
        QCOMPARE(cards[2].kind, FinishStrong::Card::Extending);
        QCOMPARE(cards[3].kind, FinishStrong::Card::NoLevels);
        const auto counts = FinishStrong::count(cards);
        QCOMPARE(counts.cards(), 3);
        QCOMPARE(counts.withCanvas, 3);
        QCOMPARE(counts.noLevels, 1);
    }

    void finishStrongMessagesUseWordsNotScores() {
        QTemporaryDir dir;
        const ClassInfo info = finishStrongClass(dir);
        const auto cards = FinishStrong::cards(info, QDate(2026, 11, 30));
        const FinishStrong::Options options{"Thursday, Dec 10, in class", "Come at lunch if you want help."};
        const QString mara = FinishStrong::message(info, cards[0], options);
        QVERIFY(mara.startsWith("Hi Mara,"));
        QVERIFY(mara.contains("• Graph motion: you're at Beginning. Aim for Developing."));
        QVERIFY(mara.contains("When you can show it: Thursday, Dec 10, in class"));
        QVERIFY(mara.contains("Come at lunch if you want help."));
        QVERIFY(!mara.contains(QRegularExpression("\\d+ ?(/|of|%|points)")));
        const QString teo = FinishStrong::message(info, cards[1], {});
        QVERIFY(teo.contains("stretch toward Extending"));
        QVERIFY(!teo.contains("When you can show it"));
        QVERIFY(FinishStrong::message(info, cards[2], options).contains("is at Extending"));
        QVERIFY(FinishStrong::message(info, cards[3], options).isEmpty());
        QCOMPARE(FinishStrong::subject(info), QString("Finish strong in Physics"));
    }

    void finishStrongPrintableIsPrivateAndEscaped() {
        QTemporaryDir dir;
        QTemporaryDir runtime;
        QFile::setPermissions(runtime.path(), QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        qputenv("XDG_RUNTIME_DIR", runtime.path().toUtf8());
        const ClassInfo info = finishStrongClass(dir);
        const auto cards = FinishStrong::cards(info, QDate(2026, 11, 30));
        QString error;
        const QString path = FinishStrong::writePrintable(info, cards, {"Dec 10 <b>", ""}, &error);
        QVERIFY2(!path.isEmpty(), qPrintable(error));
        QVERIFY(path.startsWith(runtime.path()));
        QCOMPARE(QFile::permissions(path) & (QFileDevice::ReadGroup | QFileDevice::ReadOther), QFileDevice::Permissions());
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QString html = QString::fromUtf8(file.readAll());
        QCOMPARE(html.count("class=\"card\""), 3); // no card for a student with no levels
        QVERIFY(html.contains("Dec 10 &lt;b&gt;"));
        QVERIFY(html.contains("Use C++ &amp; vectors"));
    }

    void finishStrongPageMatchesTheCards() {
        QTemporaryDir dir;
        QString report, error;
        QVERIFY(Samples::init(dir.path(), false, &report, &error));
        const ClassInfo info = finishStrongClass(dir);
        Backend backend(dir.path());
        backend.setClock(QDateTime(QDate(2026, 11, 30), QTime(8, 30)));
        backend.reload();
        backend.selectClassId("demo");
        const QVariantList focus = backend.studentReport("Mara Quill").value("focus").toList();
        const auto cards = FinishStrong::cards(info, QDate(2026, 11, 30));
        QCOMPARE(focus.size(), cards[0].steps.size());
        for (int i = 0; i < focus.size(); ++i)
            QCOMPARE(focus[i].toMap().value("id").toString(), cards[0].steps[i].id);
        const QVariantMap preview = backend.finishStrongPreview("", "");
        QCOMPARE(preview.value("cards").toInt(), 3);
        QVERIFY(preview.value("example").toString().startsWith("Hi Mara,"));
    }

    void finishStrongNeverSendsASampleClass() {
        QTemporaryDir dir;
        ClassInfo info = finishStrongClass(dir);
        info.sample = true;
        const auto cards = FinishStrong::cards(info, QDate(2026, 11, 30));
        const auto result = FinishStrong::send("http://127.0.0.1:9", "token", info, cards, {});
        QCOMPARE(result.sent, 0);
        QVERIFY(result.error.contains("sample"));
    }

    void formFieldsKeepPlusAndAmpersand() {
        const QByteArray body = Http::encodeFields({{"recipients[]", "1"}, {"body", "C++ & you\nok"}});
        QCOMPARE(body, QByteArray("recipients%5B%5D=1&body=C%2B%2B%20%26%20you%0Aok"));
    }

    void themeFallsBack() {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
    }

    void translatorFallsBackToEnglish() {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
    }
};

QTEST_MAIN(OmaMasteryTests)
#include "omamastery_tests.moc"
