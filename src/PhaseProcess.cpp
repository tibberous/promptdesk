// PhaseProcess.cpp — implementation of the PhaseProcess.py port (see header).
#include "PhaseProcess.h"
#include "DebugLog.h"

#include <QProcess>

namespace prompt {

ProcessResult PhaseProcess::run(const QString &program,
                                const QStringList &args,
                                const QString &phaseName,
                                int timeoutMs,
                                bool captureOutput)
{
    ProcessResult result;
    QProcess proc;

    DebugLog::trace(QStringLiteral("PHASE-PROCESS-RUN phase=%1 cmd=%2 %3")
                        .arg(phaseName.isEmpty() ? QStringLiteral("unnamed") : phaseName,
                             program, args.join(QLatin1Char(' '))),
                    QStringLiteral("TRACE"), QStringLiteral("PhaseProcess.cpp"));

    if (!captureOutput) {
        proc.setProcessChannelMode(QProcess::ForwardedChannels);
    }

    proc.start(program, args);
    if (!proc.waitForStarted(5000)) {
        result.started = false;
        DebugLog::exception(QStringLiteral("process failed to start: %1").arg(program),
                            QStringLiteral("PhaseProcess.cpp"), QStringLiteral("PhaseProcess::run"));
        return result;
    }
    result.started = true;

    if (!proc.waitForFinished(timeoutMs)) {
        result.timedOut = true;
        proc.kill();
        proc.waitForFinished(2000);
        DebugLog::exception(QStringLiteral("process timed out: %1").arg(program),
                            QStringLiteral("PhaseProcess.cpp"), QStringLiteral("PhaseProcess::run"));
    }

    if (captureOutput) {
        result.stdoutText = QString::fromLocal8Bit(proc.readAllStandardOutput());
        result.stderrText = QString::fromLocal8Bit(proc.readAllStandardError());
    }
    result.exitCode = proc.exitCode();
    return result;
}

bool PhaseProcess::runOk(const QString &program,
                         const QStringList &args,
                         const QString &phaseName,
                         int timeoutMs)
{
    const ProcessResult r = run(program, args, phaseName, timeoutMs, false);
    return r.started && !r.timedOut && r.exitCode == 0;
}

} // namespace prompt
