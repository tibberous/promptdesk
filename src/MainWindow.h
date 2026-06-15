// MainWindow.h — C++/Qt port of PromptMainWindow (prompt_app.py).
// Builds the tabbed shell (Prompts / Doctypes / Fonts / Help / Settings),
// menu + toolbar, language switching, and the reload_all data-load pipeline.
#pragma once

#include <QMainWindow>

#include "Localization.h"
#include "PromptData.h"
#include "SoundManager.h"

#include <QHash>

class QTabWidget;
class QComboBox;
class QAction;
class QActionGroup;

namespace prompt {

class PromptPane;
class EditorPreviewPane;
class HelpPane;
class SettingsPane;
class FontsPane;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(const AppPaths &paths, QWidget *parent = nullptr);

private slots:
    void reloadAll();           // port of reload_all()
    void onNewPrompt();
    void onOpenPrompt();
    void onSavePrompt();
    void onSaveWorkflow();
    void onSaveDoctype();
    void onAbout();
    void onLanguageChanged(int index);
    void onPromptSelectionChanged(int index);
    void onWorkflowSelectionChanged(int index);
    void onDoctypeSelectionChanged(int index);
    void onSaveDbSettings();          // port of save_db_settings()
    void onSoundEffectsToggled(int state);
    void onOpenFont();                // port of open_font_file()
    void onExportFont();
    void onMenuLanguageSelected();    // port of _save_selected_language()
    void onGeneratePrompt();          // port of buildPromptNow() in prompt_generator.js
    void onCopyGenerated();

protected:
    void closeEvent(QCloseEvent *event) override;
    // Toggle stay-on-top off while maximized so the floating panel doesn't cover
    // a full-screen window underneath it.
    void changeEvent(QEvent *event) override;
    // Let a click on a (wrapping) workflow-option label toggle its checkbox.
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    void buildActions();    // create QActions (no menu/toolbar host)
    void buildRightRail();  // vertical SVG-icon action rail on the right edge
    void connectSignals();
    void applyInitialWindowSize();
    void restoreGeometry();
    void persistGeometry();
    void updateFloatState();   // float (stay-on-top) only when not maximized
    QString t(const QString &key) const { return m_loc.t(key); }

    // Render helpers — produce HTML for the preview panes (port of the
    // _prompt_html_shell + render_* surface, simplified to a styled wrapper).
    QString htmlShell(const QString &title, const QString &bodyHtml) const;
    void renderPromptHome();
    void renderPromptRuntime();
    void loadSelectedWorkflow();
    void loadSelectedDoctype();
    void renderHelpAndAbout();
    void loadDbSettingsFields();       // port of _load_db_settings_fields()
    void applyLanguage(const QString &code);
    void syncLanguageControls();
    void syncLanguageCombo();
    void loadPromptIntoForm();         // populate the generator form from current state
    QString buildPromptNow() const;    // assemble the generated prompt (native port)
    // Workflow generator core (native port of parseWorkflowSource +
    // renderWorkflowControls + collectInstructionLines in prompt_generator.js).
    void renderWorkflowControls(const QString &source); // build checkboxes/radios/inputs
    QStringList collectInstructionLines() const;        // checked controls -> lines

    AppPaths m_paths;
    SettingsStore m_settings;
    Localization m_loc;
    SoundManager m_sound;

    QTabWidget *m_tabs = nullptr;
    PromptPane *m_promptPane = nullptr;
    EditorPreviewPane *m_doctypePane = nullptr;
    EditorPreviewPane *m_workflowPane = nullptr;
    FontsPane *m_fontsPane = nullptr;
    HelpPane *m_helpPane = nullptr;
    SettingsPane *m_settingsPane = nullptr;
    QComboBox *m_languageCombo = nullptr;

    QAction *m_newPromptAction = nullptr;
    QAction *m_openPromptAction = nullptr;
    QAction *m_savePromptAction = nullptr;
    QAction *m_saveWorkflowAction = nullptr;
    QAction *m_saveDoctypeAction = nullptr;
    QAction *m_reloadAllAction = nullptr;
    QAction *m_aboutAction = nullptr;
    QAction *m_openFontAction = nullptr;
    QActionGroup *m_languageActionGroup = nullptr;
    QActionGroup *m_navGroup = nullptr;   // exclusive view-switch icons on the rail
    QHash<QString, QAction *> m_languageActions;

    // Runtime prompt state (mirrors PromptMainWindow members).
    QList<WorkflowDefinition> m_workflowDefinitions;
    QStringList m_doctypeFiles;
    QStringList m_promptFiles;
    QString m_currentPromptPath;
    QString m_currentPromptTitle = QStringLiteral("New Prompt");
    QString m_currentPromptTask;
    QString m_currentPromptText;
    bool m_promptHomeActive = true;
    bool m_initializing = false;
    bool m_togglingFlags = false;   // re-entry guard for updateFloatState()

    // Non-interactive workflow lines (tables/paragraphs/etc.) for the
    // "Workflow markdown" block; filled by renderWorkflowControls().
    QStringList m_passiveWorkflowLines;
};

} // namespace prompt
