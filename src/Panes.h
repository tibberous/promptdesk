// Panes.h — C++/Qt port of the Prompt UI panes in prompt_app.py:
// EditorPreviewPane, PromptPane, HelpPane, SettingsPane, FontsPane.
// The Python app uses an optional QWebEngineView with a QTextBrowser fallback
// (FallbackHtmlView). This port uses QTextBrowser directly for the preview,
// matching the dependency-light fallback path.
#pragma once

#include <QWidget>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QTextBrowser;

namespace prompt {

class Localization;

// EditorPreviewPane: editor (top) + HTML preview (bottom), with a selector,
// Save and Reload buttons. Used for Doctype and Workflow tabs.
class EditorPreviewPane : public QWidget {
    Q_OBJECT
public:
    explicit EditorPreviewPane(const QString &title, const Localization *loc,
                               QWidget *parent = nullptr);

    QLabel *titleLabel = nullptr;
    QComboBox *selector = nullptr;
    QPushButton *saveButton = nullptr;
    QPushButton *reloadButton = nullptr;
    QLabel *infoLabel = nullptr;
    QPlainTextEdit *editor = nullptr;
    QTextBrowser *preview = nullptr;
};

// PromptPane: the main prompt builder pane (prompt/workflow/doctype selectors
// + Save/Home buttons + HTML preview area).
class PromptPane : public QWidget {
    Q_OBJECT
public:
    explicit PromptPane(const Localization *loc, QWidget *parent = nullptr);

    QLabel *titleLabel = nullptr;
    QComboBox *promptSelector = nullptr;
    QComboBox *workflowSelector = nullptr;
    QComboBox *doctypeSelector = nullptr;
    QPushButton *saveButton = nullptr;
    QPushButton *homeButton = nullptr;
    QTextBrowser *web = nullptr;
};

// HelpPane: help view (left) + about view (right).
class HelpPane : public QWidget {
    Q_OBJECT
public:
    explicit HelpPane(const Localization *loc, QWidget *parent = nullptr);

    QTextBrowser *helpView = nullptr;
    QTextBrowser *aboutView = nullptr;
};

// SettingsPane: DB connection form + sound-effects checkbox + Save button.
class SettingsPane : public QWidget {
    Q_OBJECT
public:
    explicit SettingsPane(const Localization *loc, QWidget *parent = nullptr);

    QLineEdit *dbHostEdit = nullptr;
    QLineEdit *dbPortEdit = nullptr;
    QLineEdit *dbNameEdit = nullptr;
    QLineEdit *dbUserEdit = nullptr;
    QLineEdit *dbPasswordEdit = nullptr;
    QPushButton *saveDbButton = nullptr;
    QCheckBox *soundEffectsCheckBox = nullptr;
};

// FontsPane: bundled-font list + open/reload/export controls. The full Python
// FontsPane has glyph-atlas and font-subset building (fontTools); those are
// stubbed here — see PORTING_STATUS.md.
class FontsPane : public QWidget {
    Q_OBJECT
public:
    explicit FontsPane(const QString &fontsDir, const Localization *loc,
                       QWidget *parent = nullptr);

    QLabel *titleLabel = nullptr;
    QListWidget *fontList = nullptr;
    QPushButton *openButton = nullptr;
    QPushButton *reloadButton = nullptr;
    QPushButton *exportButton = nullptr;
    QLabel *infoLabel = nullptr;

    void reloadFonts();

private:
    QString m_fontsDir;
};

} // namespace prompt
