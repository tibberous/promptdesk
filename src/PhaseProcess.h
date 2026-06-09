// PhaseProcess.h — C++/Qt port of PhaseProcess.py.
//
// In the Python app, PhaseProcess is a subprocess gateway that (a) routes every
// child-process spawn through one place for lifecycle tracing and (b) on Windows
// suppresses spurious console windows (CREATE_NO_WINDOW) so background probes
// like `wmic` / `taskkill` don't flash a console.
//
// In a Qt GUI app the no-window behavior is already the default for QProcess
// when the parent is a GUI process, so this port focuses on the *one gateway*
// contract: PhaseProcess::run(...) returns the captured result, and every spawn
// is traced to DebugLog. The richer Python features (window-monitor policy,
// fail-exit codes, descendant-PID discovery) are stubbed where not needed.
#pragma once

#include <QString>
#include <QStringList>

namespace prompt {

struct ProcessResult {
    int exitCode = -1;
    bool started = false;
    bool timedOut = false;
    QString stdoutText;
    QString stderrText;
};

class PhaseProcess {
public:
    // PhaseProcess.run(command, phase_name=..., timeout=..., capture_output=...)
    // Runs `program args`, optionally capturing output, with a timeout (ms).
    static ProcessResult run(const QString &program,
                             const QStringList &args,
                             const QString &phaseName = QString(),
                             int timeoutMs = 30000,
                             bool captureOutput = true);

    // Convenience: run and return only whether it exited 0.
    static bool runOk(const QString &program,
                      const QStringList &args,
                      const QString &phaseName = QString(),
                      int timeoutMs = 30000);

    // TODO: port PhaseProcess.py window-monitor policy (WINDOW_POLICY_*),
    // descendant-PID discovery, and verbose/quiet env gating. Not required by
    // the current GUI surface — kept as a documented gap.
};

} // namespace prompt
