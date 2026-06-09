// DebugLog.h — C++/Qt port of DebugLog.py
// Single Prompt debug transport: mirrors important messages to screen and
// persists them in a root-level debug.log. Ported from DebugLog.py.
#pragma once

#include <QString>

namespace prompt {

// Static logging facade mirroring DebugLog.py's classmethod API.
class DebugLog {
public:
    // Resolve the writable runtime root (honors PROMPT_DEBUG_ROOT env override).
    static QString runtimeRoot();
    // Path to debug.log under the runtime root (honors PROMPT_DEBUG_LOG override).
    static QString debugLogPath();

    // Append a single classified line to debug.log and optionally echo to the
    // console. Mirrors DebugLog.trace(message, level=, source=, stream=).
    static void trace(const QString &message,
                      const QString &level = QStringLiteral("TRACE"),
                      const QString &source = QString(),
                      const QString &stream = QStringLiteral("stdout"),
                      bool toScreen = true);

    // Stage marker (DebugLog.stage in Python).
    static void stage(const QString &name, const QString &detail = QString(),
                      const QString &source = QStringLiteral("Prompt"));

    // Record an exception-like fault line. C++ has no Python tracebacks so we
    // record the message + context. Mirrors DebugLog.exception's log surface.
    static void exception(const QString &message,
                          const QString &source = QStringLiteral("Prompt"),
                          const QString &context = QString());

private:
    static QString stamp();
    static void writeRaw(const QString &line);
};

} // namespace prompt
