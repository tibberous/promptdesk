// main.cpp — C++/Qt port of the Prompt boot flow (start.py + prompt_app.py main()).
// Boot sequence:
//   1. Install/announce DebugLog transport.
//   2. Taskkill any prior instance of this exe (app convention — CLAUDE.md).
//   3. Create QApplication, set app/org name + window icon.
//   4. Resolve runtime paths, build the main window, show it, run the event loop.
#include "DebugLog.h"
#include "MainWindow.h"
#include "PromptData.h"
#include "Theme.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QProcess>

using namespace prompt;

// Kill any other running instance of this executable (not ourselves) so the
// freshly launched window is the one the user sees. Mirrors the taskkill
// convention used across the Python build (prompt_app.py uses taskkill /F /PID).
static void killPriorInstances()
{
#ifdef Q_OS_WIN
    const QString exeName = QFileInfo(QCoreApplication::applicationFilePath()).fileName();
    const qint64 selfPid = QCoreApplication::applicationPid();
    // Enumerate PIDs for our image name, then kill every PID except our own.
    QProcess list;
    list.start(QStringLiteral("tasklist"),
               {QStringLiteral("/FI"), QStringLiteral("IMAGENAME eq %1").arg(exeName),
                QStringLiteral("/FO"), QStringLiteral("CSV"), QStringLiteral("/NH")});
    list.waitForFinished(5000);
    const QString out = QString::fromLocal8Bit(list.readAllStandardOutput());
    for (const QString &line : out.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        const QStringList cols = line.split(QStringLiteral("\",\""));
        if (cols.size() < 2)
            continue;
        QString pidField = cols[1];
        const qint64 pid = pidField.remove(QLatin1Char('"')).trimmed().toLongLong();
        if (pid <= 0 || pid == selfPid)
            continue;
        QProcess::execute(QStringLiteral("taskkill"),
                          {QStringLiteral("/F"), QStringLiteral("/PID"), QString::number(pid)});
        DebugLog::trace(QStringLiteral("PRIOR-INSTANCE-KILLED pid=%1 exe=%2").arg(pid).arg(exeName),
                        QStringLiteral("TRACE"), QStringLiteral("main.cpp"));
    }
#endif
}

int main(int argc, char **argv)
{
    DebugLog::trace(QStringLiteral("PROMPT:STARTUP cpp-port"), QStringLiteral("TRACE"),
                    QStringLiteral("main.cpp"));

    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("PromptGen"));
    // Note: no applicationDisplayName - Qt appends it to every window title, which
    // duplicated the name in the titlebar ("... - PromptGen").
    QApplication::setOrganizationName(QStringLiteral("AcquisitionInvest LLC"));
    QApplication::setOrganizationDomain(QStringLiteral("promptgen.one"));

    applyTheme(app);

    killPriorInstances();

    // App icon (icon.ico ships next to the exe).
    const QString iconPath = QDir(QCoreApplication::applicationDirPath())
                                 .filePath(QStringLiteral("icon.ico"));
    if (QFileInfo::exists(iconPath))
        app.setWindowIcon(QIcon(iconPath));

    // Resolve runtime root + content paths (build_default_paths).
    const QString root = DebugLog::runtimeRoot();
    const AppPaths paths = buildDefaultPaths(root);

    MainWindow window(paths);
    window.show();
    DebugLog::trace(QStringLiteral("MAIN WINDOW SHOW COMPLETE"), QStringLiteral("TRACE"),
                    QStringLiteral("main.cpp"));

    const int code = app.exec();
    DebugLog::trace(QStringLiteral("QT EVENT LOOP EXIT code=%1").arg(code), QStringLiteral("TRACE"),
                    QStringLiteral("main.cpp"));
    return code;
}
