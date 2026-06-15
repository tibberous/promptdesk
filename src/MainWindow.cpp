#include "MainWindow.h"
#include "DebugLog.h"
#include "Panes.h"

#include <QAbstractButton>
#include <QAction>
#include <QActionGroup>
#include <QButtonGroup>
#include <QCheckBox>
#include <QClipboard>
#include <QHBoxLayout>
#include <QRadioButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDir>
#include <QGuiApplication>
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
#include <QLineEdit>
#include <QListWidget>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSize>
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
    , m_sound(paths, &m_settings)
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

    m_settingsPane->soundEffectsCheckBox->setChecked(m_sound.enabled());
    loadDbSettingsFields();

    reloadAll();
    renderHelpAndAbout();
    m_sound.play(QStringLiteral("startup"));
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
    m_openFontAction = fileMenu->addAction(t(QStringLiteral("action.open_font")));
    fileMenu->addSeparator();
    m_reloadAllAction = fileMenu->addAction(t(QStringLiteral("action.reload_everything")));
    fileMenu->addSeparator();
    QAction *aboutFileAction = fileMenu->addAction(t(QStringLiteral("action.about_prompt_ellipsis")));
    connect(aboutFileAction, &QAction::triggered, this, &MainWindow::onAbout);

    // Language menu: checkable, exclusive group; mirrors _build_menu()'s
    // languageMenu/languageActionGroup in prompt_app.py.
    QMenu *languageMenu = bar->addMenu(t(QStringLiteral("menu.language")));
    m_languageActionGroup = new QActionGroup(this);
    m_languageActionGroup->setExclusive(true);
    for (const QString &code : Localization::supportedLanguages()) {
        QAction *action = languageMenu->addAction(
            Localization::flagIcon(code),
            QStringLiteral("%1  %2").arg(code, Localization::languageName(code)));
        action->setCheckable(true);
        action->setData(code);
        action->setChecked(code == m_loc.language());
        m_languageActionGroup->addAction(action);
        m_languageActions.insert(code, action);
        connect(action, &QAction::triggered, this, &MainWindow::onMenuLanguageSelected);
    }

    QMenu *helpMenu = bar->addMenu(t(QStringLiteral("menu.help")));
    m_aboutAction = helpMenu->addAction(t(QStringLiteral("action.about_prompt")));
}

void MainWindow::buildToolbar()
{
    QToolBar *tb = addToolBar(t(QStringLiteral("toolbar.main")));
    tb->setMovable(false);
    tb->addAction(m_newPromptAction);
    tb->addAction(m_openPromptAction);
    tb->addAction(m_savePromptAction);
    tb->addAction(m_reloadAllAction);

    // Right-align the language picker: an expanding spacer pushes the label +
    // combo to the far right of the bar (port of _build_toolbar()'s QSizePolicy
    // Expanding spacer in prompt_app.py).
    auto *spacer = new QWidget;
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    tb->addWidget(spacer);

    tb->addWidget(new QLabel(QStringLiteral(" %1: ").arg(t(QStringLiteral("toolbar.language")))));
    m_languageCombo = new QComboBox;
    m_languageCombo->setObjectName(QStringLiteral("languagePicker"));
    // Each item carries the SVG flag icon + native language name (port of the
    // LANGUAGE_PICKER_ORDER loop that calls _language_flag_icon()).
    for (const QString &code : Localization::supportedLanguages())
        m_languageCombo->addItem(Localization::flagIcon(code),
                                 Localization::languageName(code), code);
    m_languageCombo->setIconSize(QSize(24, 16));
    // Rounded corners on the picker so the language bar no longer looks janky.
    m_languageCombo->setStyleSheet(QStringLiteral(
        "#languagePicker{border:1px solid #b9bcc4;border-radius:9px;padding:3px 10px;"
        "min-width:130px;}"
        "#languagePicker::drop-down{border:0;width:20px;}"
        "#languagePicker QAbstractItemView{border:1px solid #b9bcc4;border-radius:9px;}"));
    syncLanguageCombo();
    tb->addWidget(m_languageCombo);
}

// Select the combo entry whose data matches the active language code.
void MainWindow::syncLanguageCombo()
{
    if (!m_languageCombo)
        return;
    QSignalBlocker block(m_languageCombo);
    const QString current = m_loc.language();
    for (int i = 0; i < m_languageCombo->count(); ++i) {
        if (m_languageCombo->itemData(i).toString() == current) {
            m_languageCombo->setCurrentIndex(i);
            return;
        }
    }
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
    connect(m_promptPane->generateButton, &QPushButton::clicked, this,
            &MainWindow::onGeneratePrompt);
    connect(m_promptPane->copyButton, &QPushButton::clicked, this,
            &MainWindow::onCopyGenerated);
    // Live rebuild: task / context / extra-instruction edits refresh the prompt
    // (the workflow checkboxes/radios/inputs connect themselves when rendered).
    connect(m_promptPane->taskEdit, &QPlainTextEdit::textChanged, this,
            &MainWindow::onGeneratePrompt);
    connect(m_promptPane->contextEdit, &QPlainTextEdit::textChanged, this,
            &MainWindow::onGeneratePrompt);
    connect(m_promptPane->extraInstructionEdit, &QPlainTextEdit::textChanged, this,
            &MainWindow::onGeneratePrompt);
    connect(m_openFontAction, &QAction::triggered, this, &MainWindow::onOpenFont);
    connect(m_settingsPane->saveDbButton, &QPushButton::clicked, this,
            &MainWindow::onSaveDbSettings);
    connect(m_settingsPane->soundEffectsCheckBox, &QCheckBox::stateChanged, this,
            &MainWindow::onSoundEffectsToggled);
    connect(m_fontsPane->openButton, &QPushButton::clicked, this, &MainWindow::onOpenFont);
    connect(m_fontsPane->exportButton, &QPushButton::clicked, this, &MainWindow::onExportFont);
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
    {
        const QString wfPath = m_promptPane->workflowSelector->currentData().toString();
        renderWorkflowControls(wfPath.isEmpty() ? QString() : File::readText(wfPath));
    }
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
    m_promptPane->showHome();
}

// Populate the generator form from the current prompt state and show the
// interactive generator (port of the Python generator pane that loads
// runtime_data into the form inputs).
void MainWindow::loadPromptIntoForm()
{
    QSignalBlocker b1(m_promptPane->titleEdit);
    QSignalBlocker b2(m_promptPane->taskEdit);
    QSignalBlocker b3(m_promptPane->contextEdit);
    m_promptPane->titleEdit->setText(m_currentPromptTitle);
    m_promptPane->taskEdit->setPlainText(m_currentPromptTask);
    m_promptPane->contextEdit->setPlainText(m_currentPromptText);
}

void MainWindow::renderPromptRuntime()
{
    loadPromptIntoForm();
    m_promptPane->showGenerator();
    onGeneratePrompt();
}

// Native port of buildPromptNow() in prompt_generator.js: assemble the prompt
// from task + instructions (extra-instruction line) + context + doctype text,
// joined by blank lines, then drop it into the read-only generated dock.
QString MainWindow::buildPromptNow() const
{
    const QString task = m_promptPane->taskEdit->toPlainText().trimmed();
    const QString context = m_promptPane->contextEdit->toPlainText().trimmed();
    const QString extra = m_promptPane->extraInstructionEdit->toPlainText().trimmed();
    const QString doctypeText = m_doctypePane->editor->toPlainText().trimmed();

    QStringList blocks;
    if (!task.isEmpty())
        blocks << task;

    // Instructions = every CHECKED workflow control (inline inputs substituted)
    // plus the free-text Extra Instruction line.
    QStringList instructionLines = collectInstructionLines();
    if (!extra.isEmpty())
        instructionLines << extra;
    if (!instructionLines.isEmpty())
        blocks << t(QStringLiteral("generator.block.instructions")) +
                      QStringLiteral(":\n- ") + instructionLines.join(QStringLiteral("\n- "));

    // Workflow markdown = the non-interactive workflow lines.
    if (!m_passiveWorkflowLines.isEmpty())
        blocks << QStringLiteral("Workflow markdown:\n- ") +
                      m_passiveWorkflowLines.join(QStringLiteral("\n- "));

    if (!context.isEmpty())
        blocks << context;
    if (!doctypeText.isEmpty())
        blocks << t(QStringLiteral("generator.block.doctype")) + QStringLiteral(":\n") +
                      doctypeText;

    return blocks.join(QStringLiteral("\n\n"));
}

// Strip the workflow markdown DSL down to plain display text (drop {{input}}
// tokens + ** * _ ` emphasis). Mirrors plainTextFromTemplate in the JS.
static QString pgStripMarkup(QString s)
{
    s.remove(QRegularExpression(QStringLiteral("\\{\\{input(?::[^}]+)?\\}\\}")));
    s.remove(QStringLiteral("**"));
    s.replace(QRegularExpression(QStringLiteral("[`*_]")), QString());
    return s.simplified();
}

// Port of collectInstructionLines(): every CHECKED workflow control becomes one
// instruction line, with its inline {{input}} fields substituted in order.
QStringList MainWindow::collectInstructionLines() const
{
    QStringList out;
    QWidget *host = m_promptPane->workflowControls;
    if (!host)
        return out;
    static const QRegularExpression reInput(QStringLiteral("\\{\\{input(?::[^}]+)?\\}\\}"));
    const QList<QAbstractButton *> buttons = host->findChildren<QAbstractButton *>();
    for (QAbstractButton *btn : buttons) {
        if (!btn->isChecked() || !btn->isEnabled())
            continue;
        QString tmpl = btn->property("pgTemplate").toString();
        if (tmpl.isEmpty())
            continue;
        if (QWidget *row = btn->parentWidget()) {
            const QList<QLineEdit *> edits = row->findChildren<QLineEdit *>();
            for (QLineEdit *e : edits) {
                const QRegularExpressionMatch mm = reInput.match(tmpl);
                if (mm.hasMatch())
                    tmpl.replace(mm.capturedStart(), mm.capturedLength(), e->text().trimmed());
            }
        }
        tmpl.remove(reInput);                       // drop any unfilled tokens
        tmpl = tmpl.remove(QStringLiteral("**")).simplified();
        if (!tmpl.isEmpty())
            out << tmpl;
    }
    return out;
}

// Port of parseWorkflowSource + renderWorkflowControls: turn the selected
// workflow's markdown into native checkboxes / radio groups / inline inputs that
// drive the generated prompt. Passive lines feed the "Workflow markdown" block.
void MainWindow::renderWorkflowControls(const QString &source)
{
    QWidget *host = m_promptPane->workflowControls;
    if (!host)
        return;
    auto *vlay = qobject_cast<QVBoxLayout *>(host->layout());
    if (!vlay)
        return;
    // Clear existing controls + the trailing stretch.
    QLayoutItem *item;
    while ((item = vlay->takeAt(0)) != nullptr) {
        if (QWidget *w = item->widget())
            w->deleteLater();
        delete item;
    }
    m_passiveWorkflowLines.clear();

    static const QRegularExpression reBlockComment(QStringLiteral("/\\*[\\s\\S]*?\\*/"));
    static const QRegularExpression reRadio(QStringLiteral("^(?:[-*+]\\s+)?\\[(?:o|O|0)\\]\\s*(.+)$"));
    static const QRegularExpression reCheck(QStringLiteral("^(?:[-*+]\\s+)?\\[(x|X| )?\\]\\s*(.+)$"));
    static const QRegularExpression reHeading(QStringLiteral("^#{1,6}\\s+(.+)$"));
    static const QRegularExpression reBullet(QStringLiteral("^[-*+]\\s+(.+)$"));
    static const QRegularExpression reQuote(QStringLiteral("^>\\s+(.+)$"));
    static const QRegularExpression reHr(QStringLiteral("^---+$"));
    static const QRegularExpression reInput(QStringLiteral("\\{\\{input(?::([^}]+))?\\}\\}"));

    auto addControl = [&](bool radio, QButtonGroup *grp, const QString &tmpl, bool checked) {
        auto *row = new QWidget;
        auto *rl = new QHBoxLayout(row);
        rl->setContentsMargins(0, 0, 0, 0);
        rl->setSpacing(6);
        QAbstractButton *btn = radio ? static_cast<QAbstractButton *>(new QRadioButton)
                                     : static_cast<QAbstractButton *>(new QCheckBox);
        btn->setText(pgStripMarkup(tmpl));
        btn->setProperty("pgTemplate", tmpl);
        btn->setChecked(checked);
        if (grp)
            grp->addButton(btn);
        rl->addWidget(btn);
        // Inline {{input}} tokens -> trailing line edits (filled into the prompt).
        QRegularExpressionMatchIterator it = reInput.globalMatch(tmpl);
        while (it.hasNext()) {
            const QRegularExpressionMatch mm = it.next();
            auto *edit = new QLineEdit;
            edit->setPlaceholderText(mm.captured(1).trimmed());
            edit->setMaximumWidth(180);
            rl->addWidget(edit);
            connect(edit, &QLineEdit::textChanged, this, &MainWindow::onGeneratePrompt);
        }
        rl->addStretch(1);
        connect(btn, &QAbstractButton::toggled, this, &MainWindow::onGeneratePrompt);
        vlay->addWidget(row);
    };

    QString src = source;
    src.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    src.remove(reBlockComment);
    const QStringList lines = src.split(QLatin1Char('\n'));
    QButtonGroup *radioGroup = nullptr;
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty()) { radioGroup = nullptr; continue; }
        if (line.startsWith(QStringLiteral("//"))) continue;
        if (line == QStringLiteral("--") || reHr.match(line).hasMatch()) { radioGroup = nullptr; continue; }

        QRegularExpressionMatch m = reRadio.match(line);
        if (m.hasMatch()) {
            if (!radioGroup)
                radioGroup = new QButtonGroup(host);
            addControl(true, radioGroup, m.captured(1).trimmed(), false);
            continue;
        }
        radioGroup = nullptr;   // any non-radio line ends the current group
        m = reCheck.match(line);
        if (m.hasMatch()) {
            addControl(false, nullptr, m.captured(2).trimmed(),
                       m.captured(1).trimmed().toLower() == QStringLiteral("x"));
            continue;
        }
        if (line.startsWith(QLatin1Char('#'))) {
            m = reHeading.match(line);
            if (m.hasMatch())
                m_passiveWorkflowLines << pgStripMarkup(m.captured(1));
            continue;
        }
        m = reBullet.match(line);
        if (m.hasMatch()) { m_passiveWorkflowLines << pgStripMarkup(m.captured(1)); continue; }
        m = reQuote.match(line);
        if (m.hasMatch()) { m_passiveWorkflowLines << pgStripMarkup(m.captured(1)); continue; }
        if (line.startsWith(QLatin1Char('[')))   // [table] / [b] markers - skip for v1
            continue;
        m_passiveWorkflowLines << pgStripMarkup(line);
    }
    vlay->addStretch(1);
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
    // Pull the latest values from the generator form before serializing.
    m_currentPromptTitle = m_promptPane->titleEdit->text();
    m_currentPromptTask = m_promptPane->taskEdit->toPlainText();
    m_currentPromptText = m_promptPane->contextEdit->toPlainText();
    PromptDocument doc;
    doc.title = m_currentPromptTitle;
    doc.task = m_currentPromptTask;
    doc.context = m_currentPromptText;
    if (File::writeText(path, serializePromptDocument(doc))) {
        m_sound.play(QStringLiteral("save"));
        statusBar()->showMessage(QStringLiteral("Saved %1").arg(QFileInfo(path).fileName()), 3000);
    }
    reloadAll();
}

void MainWindow::onSaveWorkflow()
{
    const QString path = m_workflowPane->selector->currentData().toString();
    if (path.isEmpty()) {
        statusBar()->showMessage(QStringLiteral("No workflow selected."), 3000);
        return;
    }
    if (File::writeText(path, m_workflowPane->editor->toPlainText())) {
        m_sound.play(QStringLiteral("save"));
        statusBar()->showMessage(QStringLiteral("Saved %1").arg(QFileInfo(path).fileName()), 3000);
    }
    loadSelectedWorkflow();
}

void MainWindow::onSaveDoctype()
{
    const QString path = m_doctypePane->selector->currentData().toString();
    if (path.isEmpty()) {
        statusBar()->showMessage(QStringLiteral("No doctype selected."), 3000);
        return;
    }
    if (File::writeText(path, m_doctypePane->editor->toPlainText())) {
        m_sound.play(QStringLiteral("save"));
        statusBar()->showMessage(QStringLiteral("Saved %1").arg(QFileInfo(path).fileName()), 3000);
    }
    loadSelectedDoctype();
}

void MainWindow::onGeneratePrompt()
{
    const QString prompt = buildPromptNow();
    m_promptPane->generatedEdit->setPlainText(prompt);
    const int lineCount = prompt.isEmpty() ? 0 : prompt.count(QLatin1Char('\n')) + 1;
    m_promptPane->statusLabel->setText(
        t(QStringLiteral("generator.status")).arg(lineCount).arg(prompt.length()));
    // Title defaults to "Generated Prompt" when the user left it blank, matching
    // the Python generator behavior.
    if (m_promptPane->titleEdit->text().trimmed().isEmpty()) {
        QSignalBlocker block(m_promptPane->titleEdit);
        m_promptPane->titleEdit->setText(t(QStringLiteral("generator.title")));
    }
}

void MainWindow::onCopyGenerated()
{
    const QString text = m_promptPane->generatedEdit->toPlainText();
    if (text.isEmpty())
        return;
    QGuiApplication::clipboard()->setText(text);
    m_sound.play(QStringLiteral("save"));
    statusBar()->showMessage(t(QStringLiteral("generator.copied")), 2000);
}

void MainWindow::onAbout()
{
    m_sound.play(QStringLiteral("open_modal"));
    QMessageBox::about(this, t(QStringLiteral("about.title")),
                       QStringLiteral("%1\n\n%2\n\nTrenton Tompkins\n%3")
                           .arg(t(QStringLiteral("about.badge")),
                                t(QStringLiteral("about.description")),
                                t(QStringLiteral("about.license_text"))));
}

void MainWindow::onLanguageChanged(int)
{
    applyLanguage(m_languageCombo->currentData().toString());
}

void MainWindow::onMenuLanguageSelected()
{
    auto *action = qobject_cast<QAction *>(sender());
    if (!action)
        return;
    applyLanguage(action->data().toString());
}

// Port of _save_selected_language(): set language, persist, retitle the shell,
// and keep the toolbar combo + menu actions in sync.
void MainWindow::applyLanguage(const QString &code)
{
    const QString lang = Localization::normalize(code);
    m_loc.setLanguage(lang);
    m_settings.setValue(QStringLiteral("ui.language"), lang);
    setWindowTitle(t(QStringLiteral("app.title")));
    m_tabs->setTabText(0, t(QStringLiteral("tab.prompts")));
    m_tabs->setTabText(1, t(QStringLiteral("tab.doctypes")));
    m_tabs->setTabText(2, t(QStringLiteral("tab.fonts")));
    m_tabs->setTabText(3, t(QStringLiteral("tab.help")));
    m_tabs->setTabText(4, t(QStringLiteral("tab.settings")));
    syncLanguageControls();
    renderHelpAndAbout();
    statusBar()->showMessage(t(QStringLiteral("status.language_set")).arg(lang), 2000);
}

void MainWindow::syncLanguageControls()
{
    const QString current = m_loc.language();
    syncLanguageCombo();
    for (auto it = m_languageActions.constBegin(); it != m_languageActions.constEnd(); ++it)
        it.value()->setChecked(it.key() == current);
}

void MainWindow::loadDbSettingsFields()
{
    m_settingsPane->dbHostEdit->setText(
        m_settings.getValue(QStringLiteral("db.host"), QStringLiteral("localhost")));
    m_settingsPane->dbPortEdit->setText(
        m_settings.getValue(QStringLiteral("db.port"), QStringLiteral("3306")));
    m_settingsPane->dbNameEdit->setText(
        m_settings.getValue(QStringLiteral("db.name"), QStringLiteral("prompt")));
    m_settingsPane->dbUserEdit->setText(
        m_settings.getValue(QStringLiteral("db.user"), QStringLiteral("root")));
    m_settingsPane->dbPasswordEdit->setText(
        m_settings.getValue(QStringLiteral("db.password"), QString()));
}

// Port of save_db_settings(): persist the DB form + sound flag, play a tick.
void MainWindow::onSaveDbSettings()
{
    m_settings.setValue(QStringLiteral("db.host"), m_settingsPane->dbHostEdit->text().trimmed());
    m_settings.setValue(QStringLiteral("db.port"), m_settingsPane->dbPortEdit->text().trimmed());
    m_settings.setValue(QStringLiteral("db.name"), m_settingsPane->dbNameEdit->text().trimmed());
    m_settings.setValue(QStringLiteral("db.user"), m_settingsPane->dbUserEdit->text().trimmed());
    m_settings.setValue(QStringLiteral("db.password"), m_settingsPane->dbPasswordEdit->text());
    m_sound.setEnabled(m_settingsPane->soundEffectsCheckBox->isChecked());
    m_sound.play(QStringLiteral("save"));
    statusBar()->showMessage(t(QStringLiteral("status.saved_db")), 3000);
}

// Port of _sound_effects_toggled(): persist the flag and play feedback.
void MainWindow::onSoundEffectsToggled(int state)
{
    const bool enabled = state != 0;
    m_sound.setEnabled(enabled);
    m_sound.play(enabled ? QStringLiteral("enable") : QStringLiteral("disable"), true);
    statusBar()->showMessage(
        t(enabled ? QStringLiteral("status.sounds_enabled")
                  : QStringLiteral("status.sounds_disabled")),
        2000);
}

// Port of open_font_file(): switch to the Fonts tab and prompt for a font to
// copy into the bundled fonts dir, then reload the list.
void MainWindow::onOpenFont()
{
    m_tabs->setCurrentIndex(2);
    const QString src = QFileDialog::getOpenFileName(
        this, t(QStringLiteral("fonts.open_dialog_title")), QDir::homePath(),
        QStringLiteral("Fonts (*.ttf *.otf);;All Files (*)"));
    if (src.isEmpty())
        return;
    QDir().mkpath(m_paths.fonts);
    const QString dst = QDir(m_paths.fonts).filePath(QFileInfo(src).fileName());
    QFile::remove(dst);
    if (QFile::copy(src, dst)) {
        m_sound.play(QStringLiteral("save"));
        m_fontsPane->reloadFonts();
        statusBar()->showMessage(
            t(QStringLiteral("fonts.added")).arg(QFileInfo(dst).fileName()), 3000);
    }
}

// Export the selected bundled font to a user-chosen location.
void MainWindow::onExportFont()
{
    QListWidgetItem *item = m_fontsPane->fontList->currentItem();
    if (!item) {
        statusBar()->showMessage(QStringLiteral("No font selected."), 3000);
        return;
    }
    const QString src = QDir(m_paths.fonts).filePath(item->text());
    const QString dst = QFileDialog::getSaveFileName(
        this, t(QStringLiteral("fonts.export_dialog_title")), item->text(),
        QStringLiteral("Fonts (*.ttf *.otf);;All Files (*)"));
    if (dst.isEmpty())
        return;
    QFile::remove(dst);
    if (QFile::copy(src, dst)) {
        m_sound.play(QStringLiteral("save"));
        statusBar()->showMessage(
            t(QStringLiteral("fonts.exported")).arg(QFileInfo(dst).fileName()), 3000);
    }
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
    const QString path = m_promptPane->workflowSelector->currentData().toString();
    renderWorkflowControls(path.isEmpty() ? QString() : File::readText(path));
    onGeneratePrompt();
}

void MainWindow::onDoctypeSelectionChanged(int)
{
    if (m_initializing)
        return;
    loadSelectedDoctype();
}

} // namespace prompt
