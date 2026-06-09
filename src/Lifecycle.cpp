// Lifecycle.cpp — implementation of the Lifecycle.py port (see header).
#include "Lifecycle.h"

#include <QMenu>
#include <QPoint>

namespace prompt {

QAction *Lifecycle::runMenuExecPhase(QMenu *menu, const QPoint &pos, const QString &phaseName)
{
    DebugLog::trace(QStringLiteral("QT-MENU-EXEC-PHASE phase=%1")
                        .arg(phaseName.isEmpty() ? QStringLiteral("unnamed") : phaseName),
                    QStringLiteral("TRACE"), QStringLiteral("Lifecycle"));
    return menu ? menu->exec(pos) : nullptr;
}

} // namespace prompt
