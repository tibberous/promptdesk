// Lifecycle.h — C++/Qt port of Lifecycle.py.
//
// In the Python app, Lifecycle wraps blocking Qt exec() calls (QDialog::exec,
// QMenu::exec, QApplication::exec) so the project's detectors have one
// registration point for PhaseController tracing instead of raw exec() calls
// scattered through the UI.
//
// The C++ port mirrors that: route modal/blocking Qt exec calls through
// Lifecycle::runtimeQtExecPhase so they are traced to DebugLog. Templated so it
// works for any object exposing an exec() returning int (QDialog, QMenu uses a
// pointer return, handled by the QMenu overload).
#pragma once

#include "DebugLog.h"

#include <QString>

class QDialog;
class QMenu;
class QAction;
class QPoint;

namespace prompt {

class Lifecycle {
public:
    // Trace + run a QDialog (or anything with int exec()).
    template <typename T>
    static int runtimeQtExecPhase(T *target, const QString &phaseName = QString())
    {
        DebugLog::trace(QStringLiteral("QT-EXEC-PHASE phase=%1")
                            .arg(phaseName.isEmpty() ? QStringLiteral("unnamed") : phaseName),
                        QStringLiteral("TRACE"), QStringLiteral("Lifecycle"));
        return target ? target->exec() : -1;
    }

    // QMenu::exec(pos) returns QAction* — dedicated overload.
    static QAction *runMenuExecPhase(QMenu *menu, const QPoint &pos,
                                     const QString &phaseName = QString());
};

} // namespace prompt
