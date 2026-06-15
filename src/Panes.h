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
class QStackedWidget;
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

// PromptPane: the interactive prompt generator pane. Ports the live generator
// surface from prompt_app.py (_build_live_prompt_generator_html +
// prompt_generator.js): prompt/workflow/doctype selectors, a Title/Task/Context/
// Extra-Instruction form, and a "Generated Prompt" output dock with Generate and
// Copy buttons. The Python build renders this through a QWebEngineView; this
// dependency-light port builds the same surface with native Qt widgets so the
// generator both appears and works without WebEngine.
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

    // Generator form inputs.
    QLineEdit *titleEdit = nullptr;
    QPlainTextEdit *taskEdit = nullptr;
    QPlainTextEdit *contextEdit = nullptr;
    QPlainTextEdit *extraInstructionEdit = nullptr;

    // Interactive workflow controls (checkboxes / radios / inline inputs parsed
    // from the selected workflow markdown). This is the core generator behavior
    // ported from parseWorkflowSource + renderWorkflowControls in
    // prompt_generator.js. MainWindow rebuilds this container's children on
    // workflow selection; buildPromptNow() reads the checked ones.
    QWidget *workflowControls = nullptr;

    // Generated-prompt output dock.
    QLabel *generatorTitleLabel = nullptr;
    QPushButton *generateButton = nullptr;
    QPushButton *copyButton = nullptr;
    QLabel *statusLabel = nullptr;
    QPlainTextEdit *generatedEdit = nullptr;

    // Retained for the prompt "home" overview render.
    QTextBrowser *web = nullptr;

    // Switch between the generator form (page 0) and the home overview (page 1).
    void showGenerator();
    void showHome();

private:
    QStackedWidget *m_stack = nullptr;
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
