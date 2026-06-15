// Theme.h - light, modern application skin (Nextiva-style flat UI).
// applyTheme() sets the Fusion base style, a light palette, the UI font, and a
// global stylesheet so every pane gets rounded inputs, pill buttons, a blue
// primary accent, soft borders, and a clean tab bar. Keeping all of this in one
// place means the look is data-driven from a single palette block.
#pragma once

#include <QColor>
#include <QIcon>

class QApplication;

namespace prompt {

// Apply the full skin (style + palette + font + stylesheet) to the app.
void applyTheme(QApplication &app);

// Render a single-color line icon from an inline SVG string. The literal token
// COLOR inside the SVG is replaced with the requested color, so one template can
// produce icons in any tint. Used by the right-hand action rail.
QIcon svgIcon(const QString &svg, const QColor &color = QColor(0x44, 0x50, 0x5f),
              int px = 48);

} // namespace prompt
