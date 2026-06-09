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
#include <QSplitter>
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
    web = makePreview();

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

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(controls);
    layout->addWidget(web, 1);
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
