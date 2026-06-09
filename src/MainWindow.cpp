#include "MainWindow.h"
#include "DebugLog.h"
#include "Panes.h"

#include <QAction>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QPushButton>
#include <QRegularExpression>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QStatusBar>
#include <QTabWidget>
#include <QTextBrowser>
#include <QToolBar>

namespace prompt {

MainWindow::MainWindow(const AppPaths &paths, QWidget *parent)
    : QMainWindow(parent)
    , m_paths(paths)
    , m_settings(QDir(paths.root).filePath(QStringLiteral("prompt_settings.sqlite3")))
    , m_loc(Localization::resolve(paths.root, QCoreApplication::arguments()))
{
    setWindowTitle(t(QStringLiteral("app.title")));
    setWindowFlag(Qt::WindowStaysOnTopHint, true);
    applyInitialWindowSize();

    m_promptPane = new PromptPane(&m_loc);
    m_doctypePane = new EditorPreviewPane(t(QStringLiteral("pane.doctype")), &m_loc);
    m_workflowPane = new EditorPreviewPane(t(QStringLiteral("pane.workflow")), &m_loc);
    m_fontsPane = new FontsPane(m_paths.fonts, &m_loc);
    m_helpPane = new HelpPane(&m_loc);
    m_settingsPane = new SettingsPane(&m_loc);

    // Prompts tab: prompt pane | workflow pane (horizontal splitter).
    auto *promptsSplitter = new QSplitter(Qt::Horizontal);
    promptsSplitter->addWidget(m_promptPane);
    promptsSplitter->addWidget(m_workflowPane);
    promptsSplitter->setSizes({1, 1});

    m_tabs = new QTabWidget;
    m_tabs->addTab(promptsSplitter, t(QStringLiteral("tab.prompts")));
    m_tabs->addTab(m_doctypePane, t(QStringLiteral("tab.doctypes")));
    m_tabs->addTab(m_fontsPane, t(QStringLiteral("tab.fonts")));
    m_tabs->addTab(m_helpPane, t(QStringLiteral("tab.help")));
    m_tabs->addTab(m_settingsPane, t(QStringLiteral("tab.settings")));
    m_tabs->setCurrentIndex(0);
    setCentralWidget(m_tabs);
    setStatusBar(new QStatusBar);

    buildMenu();
    buildToolbar();
    connectSignals();
    restoreGeometry();

    reloadAll();
    renderHelpAndAbout();
    DebugLog::trace(QStringLiteral("MAIN WINDOW CREATE COMPLETE"), QStringLiteral("TRACE"),
                    QStringLiteral("MainWindow.cpp"));
}

void MainWindow::applyInitialWindowSize()
{
    const QVariant geom = m_settings.getJson(QStringLiteral("ui.window.normal_bounds"));
    if (geom.isValid()) {
        const QVariantList b = geom.toList();
        if (b.size() == 4) {
            setGeometry(b[0].toInt(), b[1].toInt(), b[2].toInt(), b[3].toInt());
            return;
        }
    }
    resize(1280, 860);
}

void MainWindow::buildMenu()
{
    QMenuBar *bar = menuBar();
    QMenu *fileMenu = bar->addMenu(t(QStringLiteral("menu.file")));
    m_newPromptAction = fileMenu->addAction(t(QStringLiteral("action.new_prompt")));
    m_openPromptAction = fileMenu->addAction(t(QStringLiteral("action.open_prompt")));
    fileMenu->addSeparator();
    m_savePromptAction = fileMenu->addAction(t(QStringLiteral("action.save_prompt")));
    m_saveWorkflowAction = fileMenu->addAction(t(QStringLiteral("action.save_workflow")));
    m_saveDoctypeAction = fileMenu->addAction(t(QStringLiteral("action.save_doctype")));
    fileMenu->addSeparator();
    m_reloadAllAction = fileMenu->addAction(t(QStringLiteral("action.reload_everything")));
    fileMenu->addSeparator();
    QAction *aboutFileAction = fileMenu->addAction(t(QStringLiteral("action.about_prompt_ellipsis")));
    connect(aboutFileAction, &QAction::triggered, this, &MainWindow::onAbout);

    QMenu *helpMenu = bar->addMenu(t(QStringLiteral("menu.help")));
    m_aboutAction = helpMenu->addAction(t(QStringLiteral("action.about_prompt")));
}

void MainWindow::buildToolbar()
{
    QToolBar *tb = addToolBar(t(QStringLiteral("toolbar.main")));
    tb->addAction(m_newPromptAction);
    tb->addAction(m_openPromptAction);
    tb->addAction(m_savePromptAction);
    tb->addAction(m_reloadAllAction);
    tb->addSeparator();
    tb->addWidget(new QLabel(QStringLiteral(" %1: ").arg(t(QStringLiteral("toolbar.language")))));
    m_languageCombo = new QComboBox;
    m_languageCombo->addItems(Localization::supportedLanguages());
    m_languageCombo->setCurrentText(m_loc.language());
    tb->addWidget(m_languageCombo);
}

void MainWindow::connectSignals()
{
    connect(m_newPromptAction, &QAction::triggered, this, &MainWindow::onNewPrompt);
    connect(m_openPromptAction, &QAction::triggered, this, &MainWindow::onOpenPrompt);
    connect(m_savePromptAction, &QAction::triggered, this, &MainWindow::onSavePrompt);
    connect(m_saveWorkflowAction, &QAction::triggered, this, &MainWindow::onSaveWorkflow);
    connect(m_saveDoctypeAction, &QAction::triggered, this, &MainWindow::onSaveDoctype);
    connect(m_reloadAllAction, &QAction::triggered, this, &MainWindow::reloadAll);
    connect(m_aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
    connect(m_languageCombo, &QComboBox::currentIndexChanged, this,
            &MainWindow::onLanguageChanged);
    connect(m_promptPane->promptSelector, &QComboBox::currentIndexChanged, this,
            &MainWindow::onPromptSelectionChanged);
    connect(m_promptPane->workflowSelector, &QComboBox::currentIndexChanged, this,
            &MainWindow::onWorkflowSelectionChanged);
    connect(m_promptPane->doctypeSelector, &QComboBox::currentIndexChanged, this,
            &MainWindow::onDoctypeSelectionChanged);
    connect(m_workflowPane->saveButton, &QPushButton::clicked, this, &MainWindow::onSaveWorkflow);
    connect(m_workflowPane->reloadButton, &QPushButton::clicked, this, &MainWindow::reloadAll);
    connect(m_doctypePane->saveButton, &QPushButton::clicked, this, &MainWindow::onSaveDoctype);
    connect(m_doctypePane->reloadButton, &QPushButton::clicked, this, &MainWindow::reloadAll);
    connect(m_promptPane->saveButton, &QPushButton::clicked, this, &MainWindow::onSavePrompt);
    connect(m_promptPane->homeButton, &QPushButton::clicked, this, [this]() {
        m_promptHomeActive = true;
        renderPromptHome();
    });
}

void MainWindow::restoreGeometry()
{
    const QVariant g = m_settings.getJson(QStringLiteral("ui.window.geometry"));
    if (g.isValid()) {
        const QVariantList b = g.toList();
        if (b.size() == 4)
            setGeometry(b[0].toInt(), b[1].toInt(), b[2].toInt(), b[3].toInt());
    }
}

void MainWindow::persistGeometry()
{
    const QRect r = geometry();
    m_settings.setJson(QStringLiteral("ui.window.geometry"),
                       QVariantList{r.x(), r.y(), r.width(), r.height()});
    m_settings.setJson(QStringLiteral("ui.window.normal_bounds"),
                       QVariantList{r.x(), r.y(), r.width(), r.height()});
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    persistGeometry();
    DebugLog::trace(QStringLiteral("MAIN WINDOW CLOSE"), QStringLiteral("TRACE"),
                    QStringLiteral("MainWindow.cpp"));
    QMainWindow::closeEvent(event);
}

// ---- reload_all pipeline ----

void MainWindow::reloadAll()
{
    m_initializing = true;
    m_workflowDefinitions = discoverWorkflows(m_paths.workflows);
    m_doctypeFiles = discoverDoctypes(m_paths.doctypes);
    m_promptFiles = discoverPrompts(m_paths.prompts);

    // Populate selectors.
    m_promptPane->promptSelector->blockSignals(true);
    m_promptPane->promptSelector->clear();
    for (const QString &p : m_promptFiles)
        m_promptPane->promptSelector->addItem(QFileInfo(p).fileName(), p);
    m_promptPane->promptSelector->blockSignals(false);

    for (QComboBox *combo : {m_promptPane->workflowSelector, m_workflowPane->selector}) {
        combo->blockSignals(true);
        combo->clear();
        for (const WorkflowDefinition &w : m_workflowDefinitions)
            combo->addItem(w.title, w.sourcePath);
        combo->blockSignals(false);
    }
    for (QComboBox *combo : {m_promptPane->doctypeSelector, m_doctypePane->selector}) {
        combo->blockSignals(true);
        combo->clear();
        for (const QString &d : m_doctypeFiles)
            combo->addItem(QFileInfo(d).completeBaseName(), d);
        combo->blockSignals(false);
    }

    // Startup prompt: first discovered prompt, else home.
    if (!m_promptFiles.isEmpty()) {
        m_currentPromptPath = m_promptFiles.first();
        const PromptDocument doc = parsePromptDocument(
            File::readText(m_currentPromptPath),
            friendlyTitle(QFileInfo(m_currentPromptPath).completeBaseName()
                              .remove(QRegularExpression(QStringLiteral("\\.prompt$")))));
        m_currentPromptTitle = doc.title;
        m_currentPromptTask = doc.task;
        m_currentPromptText = doc.context;
        m_promptHomeActive = false;
    } else {
        m_currentPromptPath.clear();
        m_currentPromptTitle = QStringLiteral("New Prompt");
        m_currentPromptTask.clear();
        m_currentPromptText.clear();
        m_promptHomeActive = true;
    }

    loadSelectedWorkflow();
    loadSelectedDoctype();
    if (m_promptHomeActive)
        renderPromptHome();
    else
        renderPromptRuntime();

    m_fontsPane->reloadFonts();
    m_initializing = false;
    statusBar()->showMessage(QStringLiteral("Prompt reloaded."), 3000);
    DebugLog::trace(QStringLiteral("RELOAD ALL COMPLETE prompts=%1 workflows=%2 doctypes=%3")
                        .arg(m_promptFiles.size())
                        .arg(m_workflowDefinitions.size())
                        .arg(m_doctypeFiles.size()),
                    QStringLiteral("TRACE"), QStringLiteral("MainWindow.cpp"));
}

QString MainWindow::htmlShell(const QString &title, const QString &bodyHtml) const
{
    return QStringLiteral(
               "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>%1</title>"
               "<style>body{font-family:'Segoe UI',sans-serif;margin:18px;color:#1d1d22;}"
               "h1{font-size:20px;} .muted{color:#6b6b73;} "
               ".prompt-card{border:1px solid #d7d7dd;border-radius:8px;padding:14px;"
               "margin:12px 0;background:#fafafd;} pre{white-space:pre-wrap;}"
               "</style></head><body>%2</body></html>")
        .arg(title.toHtmlEscaped(), bodyHtml);
}

void MainWindow::renderPromptHome()
{
    QString body = QStringLiteral("<h1>%1</h1>").arg(t(QStringLiteral("about.badge")));
    body += QStringLiteral("<p class=\"muted\">%1</p>").arg(t(QStringLiteral("about.description")));
    body += QStringLiteral("<div class=\"prompt-card\"><b>Prompts:</b> %1<br><b>Workflows:</b> "
                           "%2<br><b>Doctypes:</b> %3</div>")
                .arg(m_promptFiles.size())
                .arg(m_workflowDefinitions.size())
                .arg(m_doctypeFiles.size());
    m_promptPane->web->setHtml(htmlShell(t(QStringLiteral("app.title")), body));
}

void MainWindow::renderPromptRuntime()
{
    QString body = QStringLiteral("<h1>%1</h1>").arg(m_currentPromptTitle.toHtmlEscaped());
    if (!m_currentPromptPath.isEmpty())
        body += QStringLiteral("<p class=\"muted\">%1</p>")
                    .arg(m_currentPromptPath.toHtmlEscaped());
    if (!m_currentPromptTask.isEmpty())
        body += QStringLiteral("<div class=\"prompt-card\"><b>Task</b><pre>%1</pre></div>")
                    .arg(m_currentPromptTask.toHtmlEscaped());
    body += QStringLiteral("<div class=\"prompt-card\"><b>Context</b><pre>%1</pre></div>")
                .arg(m_currentPromptText.toHtmlEscaped());
    m_promptPane->web->setHtml(htmlShell(m_currentPromptTitle, body));
}

void MainWindow::loadSelectedWorkflow()
{
    const QString path = m_workflowPane->selector->currentData().toString();
    if (path.isEmpty()) {
        m_workflowPane->editor->setPlainText(QString());
        m_workflowPane->preview->setHtml(
            htmlShell(t(QStringLiteral("pane.workflow")),
                      QStringLiteral("<p class=\"muted\">Select a workflow.</p>")));
        return;
    }
    const QString text = File::readText(path);
    m_workflowPane->editor->setPlainText(text);
    m_workflowPane->preview->setHtml(
        htmlShell(QFileInfo(path).fileName(),
                  QStringLiteral("<div class=\"prompt-card\"><pre>%1</pre></div>")
                      .arg(text.toHtmlEscaped())));
    m_workflowPane->infoLabel->setText(QStringLiteral("Editing: %1").arg(path));
}

void MainWindow::loadSelectedDoctype()
{
    const QString path = m_doctypePane->selector->currentData().toString();
    if (path.isEmpty()) {
        m_doctypePane->editor->setPlainText(QString());
        m_doctypePane->preview->setHtml(
            htmlShell(t(QStringLiteral("pane.doctype")),
                      QStringLiteral("<p class=\"muted\">Select a doctype.</p>")));
        return;
    }
    const QString text = File::readText(path);
    m_doctypePane->editor->setPlainText(text);
    m_doctypePane->preview->setHtml(
        htmlShell(QFileInfo(path).fileName(),
                  QStringLiteral("<div class=\"prompt-card\"><pre>%1</pre></div>")
                      .arg(text.toHtmlEscaped())));
    m_doctypePane->infoLabel->setText(QStringLiteral("Editing: %1").arg(path));
}

void MainWindow::renderHelpAndAbout()
{
    const QString helpPath = QDir(m_paths.help).filePath(QStringLiteral("prompt_help.html"));
    if (QFile::exists(helpPath))
        m_helpPane->helpView->setHtml(File::readText(helpPath));
    else
        m_helpPane->helpView->setHtml(t(QStringLiteral("help.full_help_missing")));

    QString about = QStringLiteral("<h1>%1</h1>").arg(t(QStringLiteral("about.badge")));
    about += QStringLiteral("<p>%1</p>").arg(t(QStringLiteral("about.description")));
    about += QStringLiteral("<p class=\"muted\">%1</p>")
                 .arg(t(QStringLiteral("about.license_text")));
    about += QStringLiteral("<p>Trenton Tompkins &middot; (724) 431-5207</p>");
    m_helpPane->aboutView->setHtml(htmlShell(t(QStringLiteral("about.title")), about));
}

// ---- slots ----

void MainWindow::onNewPrompt()
{
    m_currentPromptPath.clear();
    m_currentPromptTitle = QStringLiteral("New Prompt");
    m_currentPromptTask.clear();
    m_currentPromptText.clear();
    m_promptHomeActive = false;
    renderPromptRuntime();
}

void MainWindow::onOpenPrompt()
{
    const QString path = QFileDialog::getOpenFileName(
        this, t(QStringLiteral("action.open_prompt")), m_paths.prompts,
        QStringLiteral("Prompt Files (*.prompt.md *.md);;All Files (*)"));
    if (path.isEmpty())
        return;
    m_currentPromptPath = path;
    const PromptDocument doc = parsePromptDocument(
        File::readText(path), friendlyTitle(QFileInfo(path).completeBaseName()));
    m_currentPromptTitle = doc.title;
    m_currentPromptTask = doc.task;
    m_currentPromptText = doc.context;
    m_promptHomeActive = false;
    renderPromptRuntime();
}

void MainWindow::onSavePrompt()
{
    QString path = m_currentPromptPath;
    if (path.isEmpty()) {
        path = QFileDialog::getSaveFileName(
            this, t(QStringLiteral("action.save_prompt")),
            QDir(m_paths.prompts).filePath(QStringLiteral("untitled.prompt.md")),
            QStringLiteral("Prompt Files (*.prompt.md);;All Files (*)"));
        if (path.isEmpty())
            return;
        m_currentPromptPath = path;
    }
    PromptDocument doc;
    doc.title = m_currentPromptTitle;
    doc.task = m_currentPromptTask;
    doc.context = m_currentPromptText;
    if (File::writeText(path, serializePromptDocument(doc)))
        statusBar()->showMessage(QStringLiteral("Saved %1").arg(QFileInfo(path).fileName()), 3000);
    reloadAll();
}

void MainWindow::onSaveWorkflow()
{
    const QString path = m_workflowPane->selector->currentData().toString();
    if (path.isEmpty()) {
        statusBar()->showMessage(QStringLiteral("No workflow selected."), 3000);
        return;
    }
    if (File::writeText(path, m_workflowPane->editor->toPlainText()))
        statusBar()->showMessage(QStringLiteral("Saved %1").arg(QFileInfo(path).fileName()), 3000);
    loadSelectedWorkflow();
}

void MainWindow::onSaveDoctype()
{
    const QString path = m_doctypePane->selector->currentData().toString();
    if (path.isEmpty()) {
        statusBar()->showMessage(QStringLiteral("No doctype selected."), 3000);
        return;
    }
    if (File::writeText(path, m_doctypePane->editor->toPlainText()))
        statusBar()->showMessage(QStringLiteral("Saved %1").arg(QFileInfo(path).fileName()), 3000);
    loadSelectedDoctype();
}

void MainWindow::onAbout()
{
    QMessageBox::about(this, t(QStringLiteral("about.title")),
                       QStringLiteral("%1\n\n%2\n\nTrenton Tompkins\n%3")
                           .arg(t(QStringLiteral("about.badge")),
                                t(QStringLiteral("about.description")),
                                t(QStringLiteral("about.license_text"))));
}

void MainWindow::onLanguageChanged(int)
{
    const QString lang = m_languageCombo->currentText();
    m_loc.setLanguage(lang);
    // Persist + retitle the visible shell.
    m_settings.setValue(QStringLiteral("ui.language"), lang);
    setWindowTitle(t(QStringLiteral("app.title")));
    m_tabs->setTabText(0, t(QStringLiteral("tab.prompts")));
    m_tabs->setTabText(1, t(QStringLiteral("tab.doctypes")));
    m_tabs->setTabText(2, t(QStringLiteral("tab.fonts")));
    m_tabs->setTabText(3, t(QStringLiteral("tab.help")));
    m_tabs->setTabText(4, t(QStringLiteral("tab.settings")));
    renderHelpAndAbout();
    statusBar()->showMessage(QStringLiteral("Language set: %1").arg(lang), 3000);
}

void MainWindow::onPromptSelectionChanged(int)
{
    if (m_initializing)
        return;
    const QString path = m_promptPane->promptSelector->currentData().toString();
    if (path.isEmpty())
        return;
    m_currentPromptPath = path;
    const PromptDocument doc = parsePromptDocument(
        File::readText(path), friendlyTitle(QFileInfo(path).completeBaseName()));
    m_currentPromptTitle = doc.title;
    m_currentPromptTask = doc.task;
    m_currentPromptText = doc.context;
    m_promptHomeActive = false;
    renderPromptRuntime();
}

void MainWindow::onWorkflowSelectionChanged(int)
{
    if (m_initializing)
        return;
    loadSelectedWorkflow();
}

void MainWindow::onDoctypeSelectionChanged(int)
{
    if (m_initializing)
        return;
    loadSelectedDoctype();
}

} // namespace prompt
