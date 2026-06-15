#include "Theme.h"

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QStyleFactory>
#include <QSvgRenderer>

namespace prompt {

// ---- Palette (single source of truth for the skin) ----
namespace {
const char *kPage      = "#ffffff";  // main surface
const char *kPanel     = "#f6f8fb";  // recessed panels / sidebars
const char *kField     = "#ffffff";  // input backgrounds
const char *kBorder    = "#dfe3e8";  // hairline borders
const char *kBorderHi  = "#1a6dff";  // focus / active border
const char *kText      = "#1f2733";  // primary text
const char *kTextMuted = "#6b7480";  // secondary text
const char *kAccent    = "#1a6dff";  // primary blue
const char *kAccentHi  = "#155fe0";  // primary blue (hover)
const char *kAccentSoft= "#eaf1ff";  // selected-row / hover tint
const char *kBtn       = "#f1f4f8";  // neutral button face
const char *kBtnHover  = "#e7ecf3";
const char *kBtnPress  = "#dde3eb";
} // namespace

void applyTheme(QApplication &app)
{
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    // Light palette so native-drawn bits (tooltips, disabled states, selection)
    // match the stylesheet instead of falling back to a gray system theme.
    QPalette pal;
    pal.setColor(QPalette::Window, QColor(kPage));
    pal.setColor(QPalette::Base, QColor(kField));
    pal.setColor(QPalette::AlternateBase, QColor(kPanel));
    pal.setColor(QPalette::Text, QColor(kText));
    pal.setColor(QPalette::WindowText, QColor(kText));
    pal.setColor(QPalette::ButtonText, QColor(kText));
    pal.setColor(QPalette::Button, QColor(kBtn));
    pal.setColor(QPalette::Highlight, QColor(kAccent));
    pal.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    pal.setColor(QPalette::ToolTipBase, QColor("#1f2733"));
    pal.setColor(QPalette::ToolTipText, QColor("#ffffff"));
    pal.setColor(QPalette::PlaceholderText, QColor(kTextMuted));
    pal.setColor(QPalette::Disabled, QPalette::Text, QColor("#a7adb6"));
    pal.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#a7adb6"));
    app.setPalette(pal);

    QFont uiFont(QStringLiteral("Segoe UI"));
    uiFont.setPointSize(10);
    app.setFont(uiFont);

    // Global stylesheet. %1-style tokens kept inline as literals for clarity.
    const QString qss = QStringLiteral(R"QSS(
* { font-family: "Segoe UI", "Inter", Arial, sans-serif; }

QMainWindow, QDialog { background: %PAGE%; }
QWidget#centralwidget { background: %PAGE%; }

/* ---- Tabs ---- */
QTabWidget::pane {
    border: 1px solid %BORDER%;
    border-radius: 12px;
    top: -1px;
    background: %PAGE%;
}
QTabBar { qproperty-drawBase: 0; background: transparent; }
QTabBar::tab {
    background: transparent;
    color: %MUTED%;
    padding: 8px 18px;
    margin-right: 2px;
    border: none;
    font-weight: 600;
}
QTabBar::tab:selected { color: %ACCENT%; border-bottom: 2px solid %ACCENT%; }
QTabBar::tab:hover:!selected { color: %TEXT%; }

/* ---- Inputs ---- */
QLineEdit, QPlainTextEdit, QTextEdit, QListWidget, QComboBox, QAbstractSpinBox {
    background: %FIELD%;
    color: %TEXT%;
    border: 1px solid %BORDER%;
    border-radius: 8px;
    padding: 6px 9px;
    selection-background-color: %ACCENT%;
    selection-color: #ffffff;
}
QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus,
QComboBox:focus, QListWidget:focus, QAbstractSpinBox:focus {
    border: 1px solid %BORDERHI%;
}
QLineEdit:disabled, QPlainTextEdit:disabled, QComboBox:disabled {
    background: %PANEL%; color: #a7adb6;
}

QComboBox::drop-down { border: 0; width: 22px; }
QComboBox::down-arrow { width: 0; height: 0; }
QComboBox QAbstractItemView {
    border: 1px solid %BORDER%;
    border-radius: 8px;
    background: %FIELD%;
    outline: 0;
    selection-background-color: %ACCENTSOFT%;
    selection-color: %TEXT%;
    padding: 4px;
}

/* ---- Buttons ---- */
QPushButton {
    background: %BTN%;
    color: %TEXT%;
    border: 1px solid %BORDER%;
    border-radius: 8px;
    padding: 7px 16px;
    font-weight: 600;
}
QPushButton:hover { background: %BTNHOVER%; }
QPushButton:pressed { background: %BTNPRESS%; }
QPushButton:disabled { color: #a7adb6; background: %PANEL%; }

/* Primary blue (Generate, etc.) */
QPushButton#generatorPrimaryButton {
    background: %ACCENT%; color: #ffffff; border: 1px solid %ACCENT%;
}
QPushButton#generatorPrimaryButton:hover { background: %ACCENTHI%; border: 1px solid %ACCENTHI%; }
QPushButton#generatorPrimaryButton:pressed { background: %ACCENTHI%; }

/* ---- Group boxes / cards ---- */
QGroupBox {
    border: 1px solid %BORDER%;
    border-radius: 12px;
    margin-top: 16px;
    padding: 10px 12px 12px 12px;
    font-weight: 700;
    background: %PAGE%;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 14px;
    padding: 0 6px;
    color: %TEXT%;
}

/* ---- Menus / toolbar / status ---- */
QMenuBar { background: %PAGE%; border-bottom: 1px solid #eef1f5; }
QMenuBar::item { padding: 6px 12px; background: transparent; border-radius: 6px; }
QMenuBar::item:selected { background: %ACCENTSOFT%; color: %TEXT%; }
QMenu { background: %FIELD%; border: 1px solid %BORDER%; border-radius: 10px; padding: 5px; }
QMenu::item { padding: 7px 26px; border-radius: 6px; }
QMenu::item:selected { background: %ACCENTSOFT%; color: %TEXT%; }
QMenu::separator { height: 1px; background: #eef1f5; margin: 5px 8px; }

QToolBar { background: %PAGE%; border: 0; border-bottom: 1px solid #eef1f5; spacing: 6px; padding: 5px 8px; }
QToolBar QToolButton { background: transparent; border-radius: 7px; padding: 6px 10px; color: %TEXT%; }
QToolBar QToolButton:hover { background: %ACCENTSOFT%; }

/* Right-hand vertical action rail */
QToolBar#rightRail { background: %PANEL%; border: 0; border-left: 1px solid #eef1f5; spacing: 4px; padding: 10px 7px; }
QToolBar#rightRail QToolButton { background: transparent; border-radius: 10px; padding: 9px; }
QToolBar#rightRail QToolButton:hover { background: %ACCENTSOFT%; }
QToolBar#rightRail QToolButton:pressed { background: #dbe7ff; }
QToolBar#rightRail QToolButton:checked { background: #dbe7ff; }
QToolBar#rightRail QToolButton::menu-indicator { image: none; width: 0; height: 0; }
QToolBar#rightRail::separator { background: #e1e5ea; height: 1px; margin: 6px 8px; }

QStatusBar { background: %PAGE%; border-top: 1px solid #eef1f5; color: %MUTED%; }
QStatusBar::item { border: 0; }

QLabel { color: %TEXT%; background: transparent; }

/* ---- List rows ---- */
QListWidget::item { padding: 6px 8px; border-radius: 6px; }
QListWidget::item:selected { background: %ACCENTSOFT%; color: %TEXT%; }
QListWidget::item:hover:!selected { background: %PANEL%; }

/* ---- Splitter ---- */
QSplitter::handle { background: transparent; }
QSplitter::handle:horizontal { width: 10px; }
QSplitter::handle:vertical { height: 10px; }

/* ---- Scrollbars ---- */
QScrollBar:vertical { background: transparent; width: 11px; margin: 2px; }
QScrollBar::handle:vertical { background: #cdd3da; border-radius: 5px; min-height: 32px; }
QScrollBar::handle:vertical:hover { background: #b4bcc6; }
QScrollBar:horizontal { background: transparent; height: 11px; margin: 2px; }
QScrollBar::handle:horizontal { background: #cdd3da; border-radius: 5px; min-width: 32px; }
QScrollBar::handle:horizontal:hover { background: #b4bcc6; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; background: transparent; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

/* ---- Checkboxes / radios (workflow controls) ---- */
QCheckBox, QRadioButton { spacing: 8px; color: %TEXT%; background: transparent; padding: 2px 0; }
)QSS");

    QString styled = qss;
    styled.replace(QStringLiteral("%PAGE%"), QString::fromLatin1(kPage));
    styled.replace(QStringLiteral("%PANEL%"), QString::fromLatin1(kPanel));
    styled.replace(QStringLiteral("%FIELD%"), QString::fromLatin1(kField));
    styled.replace(QStringLiteral("%BORDERHI%"), QString::fromLatin1(kBorderHi));
    styled.replace(QStringLiteral("%BORDER%"), QString::fromLatin1(kBorder));
    styled.replace(QStringLiteral("%TEXTMUTED%"), QString::fromLatin1(kTextMuted));
    styled.replace(QStringLiteral("%MUTED%"), QString::fromLatin1(kTextMuted));
    styled.replace(QStringLiteral("%TEXT%"), QString::fromLatin1(kText));
    styled.replace(QStringLiteral("%ACCENTSOFT%"), QString::fromLatin1(kAccentSoft));
    styled.replace(QStringLiteral("%ACCENTHI%"), QString::fromLatin1(kAccentHi));
    styled.replace(QStringLiteral("%ACCENT%"), QString::fromLatin1(kAccent));
    styled.replace(QStringLiteral("%BTNHOVER%"), QString::fromLatin1(kBtnHover));
    styled.replace(QStringLiteral("%BTNPRESS%"), QString::fromLatin1(kBtnPress));
    styled.replace(QStringLiteral("%BTN%"), QString::fromLatin1(kBtn));

    app.setStyleSheet(styled);
}

QIcon svgIcon(const QString &svg, const QColor &color, int px)
{
    QString filled = svg;
    filled.replace(QStringLiteral("COLOR"), color.name(QColor::HexRgb));
    QSvgRenderer renderer(filled.toUtf8());
    QPixmap pm(px, px);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    renderer.render(&p);
    p.end();
    return QIcon(pm);
}

} // namespace prompt
