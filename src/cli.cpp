#include "cli.h"

#include <QDateTime>
#include <algorithm>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTextStream>

#include "classbook.h"
#include "connect/connect.h"
#include "finishstrong.h"
#include "samples.h"
#include "school.h"
#include "manageclasses.h"
#include "setupcli.h"

namespace {

QTextStream &out() {
    static QTextStream stream(stdout);
    return stream;
}

QTextStream &err() {
    static QTextStream stream(stderr);
    return stream;
}

QJsonObject classJson(const ClassInfo &info, const NowInfo &now, int index) {
    return QJsonObject{{"id", info.id},
                       {"name", info.name},
                       {"day", info.day},
                       {"block", info.block},
                       {"room", info.room},
                       {"sample", info.sample},
                       {"dir", info.dir},
                       {"students", QJsonArray::fromStringList(info.students)},
                       {"now", index == now.index && now.status == NowInfo::Now},
                       {"next", index == now.index && now.status == NowInfo::Next}};
}

int usage() {
    err() << "Usage: omamastery [open [CLASS] | classes [--json] | now [--json] | init [--sample]\n"
             "                   | setup [--canvas URL] [--blackbaud] [--yes] [--dry-run] [--forget] | draft\n"
             "                   | archive CLASS... | archive --all | delete CLASS [--yes] | restore PATH\n"
             "                   | finish-strong CLASS [--when TEXT] [--note TEXT] [--print] [--send [--yes]]]\n";
    return 1;
}

QString option(const QStringList &arguments, const QString &name) {
    const int i = arguments.indexOf(name);
    return i >= 0 ? arguments.value(i + 1) : QString();
}

// Finish Strong cards for one class. Prints counts, never a student's name:
// --print opens the cards in the browser, --send sends each student their own
// in Canvas after asking (or with --yes).
int finishStrong(const QStringList &arguments, const Classbook &book) {
    const QString id = arguments.value(2);
    if (id.isEmpty() || id.startsWith("--")) {
        err() << "Usage: omamastery finish-strong CLASS [--when TEXT] [--note TEXT] [--print] [--send [--yes]]\n"
                 "CLASS is the folder name, as `omamastery classes` lists it.\n";
        return 1;
    }
    const auto classes = book.loadClasses();
    const auto it = std::find_if(classes.begin(), classes.end(), [&](const ClassInfo &c) { return c.id == id; });
    if (it == classes.end()) {
        err() << "No class " << id << " in " << book.root() << "\n";
        return 1;
    }
    const ClassInfo &info = *it;
    QDate today = QDate::fromString(qEnvironmentVariable("OMAMASTERY_TODAY"), Qt::ISODate);
    if (!today.isValid())
        today = QDate::currentDate();
    const FinishStrong::Options options{option(arguments, "--when"), option(arguments, "--note")};
    const auto cards = FinishStrong::cards(info, today);
    const auto c = FinishStrong::count(cards);

    out() << info.name << (info.sample ? " (sample)" : "") << ": " << c.cards() << " cards\n"
          << "  " << c.focus << " with objectives to work on first\n"
          << "  " << c.stretch << " to stretch toward Extending\n"
          << "  " << c.extending << " at Extending on everything assessed\n";
    if (c.noLevels)
        out() << "  " << c.noLevels << " with no levels yet (no card)\n";
    if (options.when.isEmpty())
        out() << "Tip: --when \"Thursday, Dec 10, in class\" tells students when they can show it.\n";
    out().flush();

    if (arguments.contains("--print")) {
        QString error;
        const QString path = FinishStrong::writePrintable(info, cards, options, &error);
        if (path.isEmpty()) {
            err() << error << "\n";
            return 1;
        }
        out() << "Cards to print: " << path << " (removed when you log out)\n";
        if (qEnvironmentVariable("OMAMASTERY_NO_OPEN").isEmpty())
            QProcess::startDetached("xdg-open", {path});
    }

    if (arguments.contains("--send")) {
        if (info.sample) {
            err() << "This is a sample class with made-up students; nothing was sent.\n";
            return 1;
        }
        out() << c.withCanvas << " can be sent in Canvas (each student gets only their own)";
        if (c.cards() > c.withCanvas)
            out() << "; " << c.cards() - c.withCanvas << " have no Canvas id";
        out() << ".\n";
        out().flush();
        if (c.withCanvas == 0)
            return 1;
        if (!arguments.contains("--yes")) {
            out() << "Send them now? Type yes: ";
            out().flush();
            QTextStream in(stdin);
            if (in.readLine().trimmed().toLower() != "yes") {
                out() << "Nothing sent.\n";
                return 1;
            }
        }
        QString token = qEnvironmentVariable("OMAMASTERY_CANVAS_TOKEN");
        if (token.isEmpty())
            token = Connect::Secrets::load("canvas");
        const auto result = FinishStrong::send(Connect::Settings::load().canvasUrl, token, info, cards, options);
        out() << "Sent " << result.sent << ", skipped " << result.skipped << ", failed " << result.failed << "\n";
        if (!result.error.isEmpty())
            err() << result.error << "\n";
        return result.failed || (result.sent == 0 && !result.error.isEmpty()) ? 1 : 0;
    }
    return 0;
}

} // namespace

bool Cli::handles(const QStringList &arguments) {
    if (arguments.size() < 2)
        return false;
    static const QStringList commands{"classes", "now", "init", "setup", "draft", "archive", "delete", "restore", "finish-strong", "help", "--help", "-h"};
    return commands.contains(arguments[1]);
}

int Cli::run(const QStringList &arguments) {
    const QString command = arguments.value(1);
    const bool json = arguments.contains("--json");
    Classbook book(qEnvironmentVariable("OMAMASTERY_HOME"));

    if (command == "setup")
        return SetupCli::run(arguments);
    if (command == "draft")
        return SetupCli::draft();
    if (command == "archive")
        return ManageClasses::archive(arguments);
    if (command == "delete")
        return ManageClasses::remove(arguments);
    if (command == "restore")
        return ManageClasses::restore(arguments);
    if (command == "finish-strong")
        return finishStrong(arguments, book);
    if (command == "init") {
        QString report;
        QString error;
        if (!Samples::init(book.root(), arguments.contains("--sample"), &report, &error)) {
            err() << error << "\n";
            return 1;
        }
        out() << report << "\n";
        return 0;
    }
    if (command == "classes" || command == "now") {
        if (!book.exists()) {
            err() << "No classes yet: run `omamastery init --sample` to set up " << book.root() << "\n";
            return 1;
        }
        Schedule schedule;
        QString error;
        if (!schedule.load(book.schedulePath(), &error)) {
            err() << error << "\n";
            return 1;
        }
        const auto classes = book.loadClasses();
        const NowInfo now = Classbook::now(classes, schedule, QDateTime::currentDateTime());

        if (command == "now") {
            if (json) {
                QJsonObject object{{"status", now.status == NowInfo::Now ? "now" : now.status == NowInfo::Next ? "next" : "none"},
                                   {"text", now.text}};
                if (now.index >= 0)
                    object.insert("class", classJson(classes[now.index], now, now.index));
                out() << QJsonDocument(object).toJson(QJsonDocument::Compact) << "\n";
            } else {
                out() << (now.index >= 0 ? classes[now.index].name + " · " : QString()) << now.text << "\n";
            }
            return 0;
        }

        if (json) {
            QJsonArray list;
            for (int i = 0; i < classes.size(); ++i)
                list.append(classJson(classes[i], now, i));
            out() << QJsonDocument(QJsonObject{{"classes", list}, {"now", now.text}}).toJson(QJsonDocument::Compact) << "\n";
        } else {
            for (int i = 0; i < classes.size(); ++i) {
                const auto &info = classes[i];
                out() << (i == now.index ? "> " : "  ") << info.day << info.block << "  " << info.id << "  " << info.name
                      << (info.sample ? "  (sample)" : "") << "\n";
            }
        }
        return 0;
    }
    return usage();
}
