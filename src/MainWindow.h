// MainWindow.h — C++/Qt port of PromptMainWindow (prompt_app.py).
// Builds the tabbed shell (Prompts / Doctypes / Fonts / Help / Settings),
// menu + toolbar, language switching, and the reload_all data-load pipeline.
#pragma once

#include <QMainWindow>

#include "Localization.h"
#include "PromptData.h"

class QTabWidget;
class QComboBox;
class QAction;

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

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void buildMenu();
    void buildToolbar();
    void connectSignals();
    void applyInitialWindowSize();
    void restoreGeometry();
    void persistGeometry();
    QString t(const QString &key) const { return m_loc.t(key); }

    // Render helpers — produce HTML for the preview panes (port of the
    // _prompt_html_shell + render_* surface, simplified to a styled wrapper).
    QString htmlShell(const QString &title, const QString &bodyHtml) const;
    void renderPromptHome();
    void renderPromptRuntime();
    void loadSelectedWorkflow();
    void loadSelectedDoctype();
    void renderHelpAndAbout();

    AppPaths m_paths;
    SettingsStore m_settings;
    Localization m_loc;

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
};

} // namespace prompt
