#include "Panes.h"
#include "Localization.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFontDatabase>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace prompt {

static QTextBrowser *makePreview()
{
    auto *b = new QTextBrowser;
    b->setOpenExternalLinks(true);
    b->setReadOnly(true);
    return b;
}

EditorPreviewPane::EditorPreviewPane(const QString &title, const Localization *loc, QWidget *parent)
    : QWidget(parent)
{
    titleLabel = new QLabel(QStringLiteral("<b>%1</b>").arg(title));
    selector = new QComboBox;
    selector->setEditable(true);
    selector->setInsertPolicy(QComboBox::NoInsert);
    saveButton = new QPushButton(loc->t(QStringLiteral("button.save")));
    reloadButton = new QPushButton(loc->t(QStringLiteral("button.reload")));
    infoLabel = new QLabel(QString());
    infoLabel->setWordWrap(true);

    auto *controls = new QHBoxLayout;
    controls->addWidget(titleLabel);
    controls->addStretch(1);
    controls->addWidget(selector, 1);
    controls->addWidget(saveButton);
    controls->addWidget(reloadButton);

    editor = new QPlainTextEdit;
    editor->setLineWrapMode(QPlainTextEdit::NoWrap);
    preview = makePreview();

    auto *splitter = new QSplitter(Qt::Vertical);
    splitter->addWidget(editor);
    splitter->addWidget(preview);
    splitter->setSizes({420, 420});

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(controls);
    layout->addWidget(infoLabel);
    layout->addWidget(splitter);
}

PromptPane::PromptPane(const Localization *loc, QWidget *parent) : QWidget(parent)
{
    titleLabel = new QLabel(QStringLiteral("<b>%1</b>").arg(loc->t(QStringLiteral("pane.prompt"))));
    promptSelector = new QComboBox;
    const QFont fixed = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    promptSelector->setFont(fixed);
    workflowSelector = new QComboBox;
    workflowSelector->setEditable(true);
    workflowSelector->setInsertPolicy(QComboBox::NoInsert);
    doctypeSelector = new QComboBox;
    saveButton = new QPushButton(loc->t(QStringLiteral("button.save")));
    homeButton = new QPushButton(loc->t(QStringLiteral("button.home")));

    auto *controls = new QHBoxLayout;
    controls->addWidget(titleLabel);
    controls->addWidget(new QLabel(loc->t(QStringLiteral("prompt.selector.prompt"))));
    controls->addWidget(promptSelector, 1);
    controls->addWidget(new QLabel(loc->t(QStringLiteral("prompt.selector.workflow"))));
    controls->addWidget(workflowSelector, 1);
    controls->addWidget(new QLabel(loc->t(QStringLiteral("prompt.selector.doctype"))));
    controls->addWidget(doctypeSelector, 1);
    controls->addWidget(saveButton);
    controls->addWidget(homeButton);

    // ---- Generator form (left) ----
    titleEdit = new QLineEdit;
    taskEdit = new QPlainTextEdit;
    contextEdit = new QPlainTextEdit;
    extraInstructionEdit = new QPlainTextEdit;
    const QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    taskEdit->setFont(mono);
    contextEdit->setFont(mono);
    extraInstructionEdit->setFont(mono);

    auto *formWidget = new QWidget;
    auto *form = new QVBoxLayout(formWidget);
    form->setContentsMargins(0, 0, 0, 0);
    form->addWidget(new QLabel(QStringLiteral("<b>%1</b>")
                                   .arg(loc->t(QStringLiteral("generator.form.title")))));
    form->addWidget(titleEdit);
    form->addWidget(new QLabel(QStringLiteral("<b>%1</b>")
                                   .arg(loc->t(QStringLiteral("generator.form.task")))));
    form->addWidget(taskEdit, 2);

    // Interactive workflow controls (the checkboxes/radios/inputs the workflow
    // markdown compiles into). Lives in a scroll area so long workflows stay usable.
    form->addWidget(new QLabel(QStringLiteral("<b>Workflow options</b>")));
    workflowControls = new QWidget;
    auto *wcLayout = new QVBoxLayout(workflowControls);
    wcLayout->setContentsMargins(0, 0, 0, 0);
    wcLayout->setSpacing(3);
    wcLayout->addStretch(1);
    auto *wcScroll = new QScrollArea;
    wcScroll->setWidgetResizable(true);
    wcScroll->setFrameShape(QFrame::NoFrame);
    // Never scroll sideways: long option labels wrap to the pane width instead.
    wcScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    wcScroll->setWidget(workflowControls);
    form->addWidget(wcScroll, 3);

    form->addWidget(new QLabel(QStringLiteral("<b>%1</b>")
                                   .arg(loc->t(QStringLiteral("generator.form.context")))));
    form->addWidget(contextEdit, 3);
    form->addWidget(new QLabel(QStringLiteral("<b>%1</b>")
                                   .arg(loc->t(QStringLiteral("generator.form.extra_instruction")))));
    form->addWidget(extraInstructionEdit, 2);

    // ---- Generated-prompt output dock (right) ----
    generatorTitleLabel = new QLabel(QStringLiteral("<b>%1</b>")
                                         .arg(loc->t(QStringLiteral("generator.title"))));
    generateButton = new QPushButton(loc->t(QStringLiteral("generator.generate")));
    generateButton->setObjectName(QStringLiteral("generatorPrimaryButton"));
    copyButton = new QPushButton(loc->t(QStringLiteral("generator.copy")));
    statusLabel = new QLabel(QString());
    statusLabel->setObjectName(QStringLiteral("generatorStatus"));
    generatedEdit = new QPlainTextEdit;
    generatedEdit->setReadOnly(true);
    generatedEdit->setObjectName(QStringLiteral("generatedPrompt"));
    generatedEdit->setFont(mono);
    generatedEdit->setPlaceholderText(loc->t(QStringLiteral("generator.placeholder")));

    auto *dockWidget = new QWidget;
    dockWidget->setObjectName(QStringLiteral("generatorDock"));
    auto *dock = new QVBoxLayout(dockWidget);
    dock->setContentsMargins(8, 8, 8, 8);
    dock->setSpacing(8);

    // Blue header strip holding the title, Generate/Copy buttons, and status.
    auto *generatorHeader = new QWidget;
    generatorHeader->setObjectName(QStringLiteral("generatorHeader"));
    auto *dockToolbar = new QHBoxLayout(generatorHeader);
    dockToolbar->setContentsMargins(12, 8, 12, 8);
    dockToolbar->addWidget(generatorTitleLabel);
    dockToolbar->addWidget(generateButton);
    dockToolbar->addWidget(copyButton);
    dockToolbar->addStretch(1);
    dockToolbar->addWidget(statusLabel);
    dock->addWidget(generatorHeader);
    dock->addWidget(generatedEdit, 1);

    // Light card dock with a blue header strip and a black Generate button.
    // The Generate rule uses the same QPushButton#id specificity as the global
    // theme so this widget-level (closer) rule wins the merge.
    dockWidget->setStyleSheet(QStringLiteral(
        "#generatorDock{background:#f6f8fb;border:1px solid #dfe3e8;border-radius:12px;}"
        "#generatorHeader{background:#1a6dff;border-radius:8px;}"
        "#generatorHeader QLabel{color:#ffffff;}"
        "#generatorStatus{color:#dbe7ff;}"
        "#generatedPrompt{background:#ffffff;color:#1f2733;border:1px solid #dfe3e8;"
        "border-radius:8px;padding:10px;}"
        // Copy (generic header button) first, then the black Generate rule last so
        // it wins the equal-specificity tie for the primary button.
        "#generatorHeader QPushButton{background:rgba(255,255,255,0.18);color:#ffffff;"
        "border:1px solid rgba(255,255,255,0.45);border-radius:8px;padding:7px 16px;"
        "font-weight:600;}"
        "#generatorHeader QPushButton:hover{background:rgba(255,255,255,0.30);}"
        "QPushButton#generatorPrimaryButton{background:#111418;color:#ffffff;"
        "border:1px solid #111418;border-radius:8px;padding:7px 16px;font-weight:600;}"
        "QPushButton#generatorPrimaryButton:hover{background:#2a2f37;border:1px solid #2a2f37;}"
        "QPushButton#generatorPrimaryButton:pressed{background:#000000;}"));

    auto *bodySplitter = new QSplitter(Qt::Horizontal);
    bodySplitter->addWidget(formWidget);
    bodySplitter->addWidget(dockWidget);
    bodySplitter->setSizes({1, 1});

    // Home overview (shown when no prompt is open) lives on a second page.
    web = makePreview();
    m_stack = new QStackedWidget;
    m_stack->addWidget(bodySplitter); // page 0 = generator
    m_stack->addWidget(web);          // page 1 = home overview
    m_stack->setCurrentIndex(0);

    auto *layout = new QVBoxLayout(this);
    // Small left/top indent so the form labels aren't jammed against the edge.
    layout->setContentsMargins(12, 10, 8, 8);
    layout->addLayout(controls);
    layout->addWidget(m_stack, 1);
}

void PromptPane::showGenerator()
{
    m_stack->setCurrentIndex(0);
}

void PromptPane::showHome()
{
    m_stack->setCurrentIndex(1);
}

HelpPane::HelpPane(const Localization *loc, QWidget *parent) : QWidget(parent)
{
    helpView = makePreview();
    aboutView = makePreview();
    auto *aboutGroup = new QGroupBox(loc->t(QStringLiteral("about.title")));
    auto *rightLayout = new QVBoxLayout(aboutGroup);
    rightLayout->setContentsMargins(8, 8, 8, 8);
    rightLayout->addWidget(aboutView, 1);

    auto *splitter = new QSplitter(Qt::Horizontal);
    splitter->addWidget(helpView);
    splitter->addWidget(aboutGroup);
    splitter->setSizes({3, 2});

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(splitter, 1);
}

SettingsPane::SettingsPane(const Localization *loc, QWidget *parent) : QWidget(parent)
{
    dbHostEdit = new QLineEdit;
    dbPortEdit = new QLineEdit;
    dbNameEdit = new QLineEdit;
    dbUserEdit = new QLineEdit;
    dbPasswordEdit = new QLineEdit;
    dbPasswordEdit->setEchoMode(QLineEdit::Password);
    saveDbButton = new QPushButton(loc->t(QStringLiteral("button.save_db")));
    soundEffectsCheckBox = new QCheckBox(loc->t(QStringLiteral("settings.sound_effects")));
    soundEffectsCheckBox->setToolTip(loc->t(QStringLiteral("settings.sound_effects_tip")));
    soundEffectsCheckBox->setChecked(true);

    auto *dbGroup = new QGroupBox(loc->t(QStringLiteral("group.db_connection")));
    auto *form = new QFormLayout(dbGroup);
    form->addRow(loc->t(QStringLiteral("settings.host")), dbHostEdit);
    form->addRow(loc->t(QStringLiteral("settings.port")), dbPortEdit);
    form->addRow(loc->t(QStringLiteral("settings.database")), dbNameEdit);
    form->addRow(loc->t(QStringLiteral("settings.user")), dbUserEdit);
    form->addRow(loc->t(QStringLiteral("settings.password")), dbPasswordEdit);
    form->addRow(QString(), soundEffectsCheckBox);
    form->addRow(QString(), saveDbButton);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(dbGroup);
    layout->addStretch(1);
}

FontsPane::FontsPane(const QString &fontsDir, const Localization *loc, QWidget *parent)
    : QWidget(parent), m_fontsDir(fontsDir)
{
    titleLabel = new QLabel(QStringLiteral("<b>%1</b>").arg(loc->t(QStringLiteral("tab.fonts"))));
    fontList = new QListWidget;
    openButton = new QPushButton(loc->t(QStringLiteral("fonts.open")));
    reloadButton = new QPushButton(loc->t(QStringLiteral("fonts.reload")));
    exportButton = new QPushButton(loc->t(QStringLiteral("fonts.export")));
    infoLabel = new QLabel(QString());
    infoLabel->setWordWrap(true);

    auto *controls = new QHBoxLayout;
    controls->addWidget(titleLabel);
    controls->addStretch(1);
    controls->addWidget(openButton);
    controls->addWidget(reloadButton);
    controls->addWidget(exportButton);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(controls);
    layout->addWidget(fontList, 1);
    layout->addWidget(infoLabel);

    connect(reloadButton, &QPushButton::clicked, this, &FontsPane::reloadFonts);
    reloadFonts();
}

void FontsPane::reloadFonts()
{
    fontList->clear();
    QDir dir(m_fontsDir);
    const QStringList fonts =
        dir.entryList({QStringLiteral("*.ttf"), QStringLiteral("*.otf")}, QDir::Files, QDir::Name);
    for (const QString &f : fonts)
        fontList->addItem(f);
    infoLabel->setText(QStringLiteral("Bundled fonts: %1").arg(fonts.size()));
}

} // namespace prompt
