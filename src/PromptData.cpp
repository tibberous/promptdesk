#include "PromptData.h"
#include "DebugLog.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSettings>
#include <QTextStream>

namespace prompt {

namespace File {

QString readText(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        DebugLog::exception(QStringLiteral("read failed: %1").arg(path),
                            QStringLiteral("PromptData.cpp"), QStringLiteral("File::readText"));
        return QString();
    }
    QTextStream in(&f);
    in.setEncoding(QStringConverter::Utf8);
    const QString text = in.readAll();
    f.close();
    return text;
}

bool writeText(const QString &path, const QString &text)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        DebugLog::exception(QStringLiteral("write failed: %1").arg(path),
                            QStringLiteral("PromptData.cpp"), QStringLiteral("File::writeText"));
        return false;
    }
    QTextStream out(&f);
    out.setEncoding(QStringConverter::Utf8);
    out << text;
    f.close();
    return true;
}

} // namespace File

QString slugify(const QString &value)
{
    QString out;
    out.reserve(value.size());
    for (const QChar c : value) {
        if (c.isLetterOrNumber())
            out.append(c.toLower());
        else if (c == QLatin1Char('-') || c == QLatin1Char('_') || c.isSpace())
            out.append(QLatin1Char('-'));
    }
    while (out.contains(QStringLiteral("--")))
        out.replace(QStringLiteral("--"), QStringLiteral("-"));
    return out.trimmed().remove(QRegularExpression(QStringLiteral("^-+|-+$")));
}

QString friendlyTitle(const QString &stem)
{
    QString s = stem;
    s.replace(QLatin1Char('_'), QLatin1Char(' '));
    s.replace(QLatin1Char('-'), QLatin1Char(' '));
    const QStringList parts = s.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    QStringList out;
    for (QString p : parts) {
        if (!p.isEmpty())
            p[0] = p[0].toUpper();
        out << p;
    }
    return out.join(QLatin1Char(' '));
}

AppPaths buildDefaultPaths(const QString &root)
{
    AppPaths p;
    p.root = QDir(root).absolutePath();
    p.workflows = QDir(p.root).filePath(QStringLiteral("workflows"));
    p.doctypes = QDir(p.root).filePath(QStringLiteral("doctypes"));
    p.prompts = QDir(p.root).filePath(QStringLiteral("prompts"));
    p.generated = QDir(p.root).filePath(QStringLiteral("generated"));
    p.fonts = QDir(p.root).filePath(QStringLiteral("fonts"));
    p.assets = QDir(p.root).filePath(QStringLiteral("assets"));
    p.help = QDir(p.root).filePath(QStringLiteral("help"));
    for (const QString &d : {p.workflows, p.doctypes, p.prompts, p.generated})
        QDir().mkpath(d);
    DebugLog::trace(QStringLiteral("PROMPT:PATHS:RUNTIME-ROOT root=%1").arg(p.root),
                    QStringLiteral("TRACE"), QStringLiteral("PromptData.cpp"));
    return p;
}

PromptDocument parsePromptDocument(const QString &text, const QString &fallbackTitle)
{
    PromptDocument doc;
    doc.title = fallbackTitle;
    QStringList taskLines;
    QStringList contextLines;
    QString current = QStringLiteral("context");
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (const QString &raw : lines) {
        const QString stripped = raw.trimmed();
        const QString lowered = stripped.toLower();
        if (stripped.startsWith(QStringLiteral("# ")) && doc.title == fallbackTitle) {
            const QString t = stripped.mid(2).trimmed();
            doc.title = t.isEmpty() ? fallbackTitle : t;
            continue;
        }
        if (lowered.startsWith(QStringLiteral("@workflow:"))) {
            doc.workflowSlug = stripped.section(QLatin1Char(':'), 1).trimmed();
            continue;
        }
        if (lowered.startsWith(QStringLiteral("@doctype:"))) {
            doc.doctypeName = stripped.section(QLatin1Char(':'), 1).trimmed();
            continue;
        }
        if (lowered.startsWith(QStringLiteral("@bucket:")) ||
            lowered.startsWith(QStringLiteral("@category:"))) {
            doc.bucketName = stripped.section(QLatin1Char(':'), 1).trimmed();
            continue;
        }
        if (lowered == QStringLiteral("## task")) {
            current = QStringLiteral("task");
            continue;
        }
        if (lowered == QStringLiteral("## context")) {
            current = QStringLiteral("context");
            continue;
        }
        if (current == QStringLiteral("task"))
            taskLines << raw;
        else
            contextLines << raw;
    }
    doc.task = taskLines.join(QLatin1Char('\n')).trimmed();
    doc.context = contextLines.join(QLatin1Char('\n')).trimmed();
    if (doc.task.isEmpty() && doc.context.isEmpty())
        doc.context = text.trimmed();
    // Drop [comment]...[/comment] author-notes: they describe the prompt for the
    // librarian, not the model, so they should not show in Context or the output.
    static const QRegularExpression reComment(
        QStringLiteral("\\[comment\\][\\s\\S]*?\\[/comment\\]"),
        QRegularExpression::CaseInsensitiveOption);
    doc.context.remove(reComment);
    doc.context.replace(QRegularExpression(QStringLiteral("\\n{3,}")), QStringLiteral("\n\n"));
    doc.context = doc.context.trimmed();
    return doc;
}

QString serializePromptDocument(const PromptDocument &doc)
{
    QString title = doc.title.trimmed();
    if (title.isEmpty())
        title = QStringLiteral("Untitled Prompt");
    QStringList lines;
    lines << QStringLiteral("# %1").arg(title);
    if (!doc.workflowSlug.trimmed().isEmpty())
        lines << QStringLiteral("@workflow: %1").arg(doc.workflowSlug.trimmed());
    if (!doc.doctypeName.trimmed().isEmpty())
        lines << QStringLiteral("@doctype: %1").arg(doc.doctypeName.trimmed());
    if (!doc.bucketName.trimmed().isEmpty())
        lines << QStringLiteral("@bucket: %1").arg(doc.bucketName.trimmed());
    lines << QString();
    lines << QStringLiteral("## Task");
    lines << doc.task.trimmed();
    lines << QString();
    lines << QStringLiteral("## Context");
    lines << doc.context;
    lines << QString();
    return lines.join(QLatin1Char('\n'));
}

QList<WorkflowDefinition> discoverWorkflows(const QString &workflowsRoot)
{
    QDir().mkpath(workflowsRoot);
    QList<WorkflowDefinition> out;
    QDirIterator it(workflowsRoot, {QStringLiteral("*.md")}, QDir::Files,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QFileInfo fi(path);
        if (fi.fileName().startsWith(QLatin1Char('_')))
            continue;
        WorkflowDefinition w;
        const QString stem = fi.completeBaseName();
        const QString base = stem == QStringLiteral("workflow") ? fi.dir().dirName() : stem;
        w.slug = slugify(base);
        w.title = friendlyTitle(base);
        w.sourcePath = fi.absoluteFilePath();
        w.folder = fi.absolutePath();
        out << w;
    }
    std::sort(out.begin(), out.end(), [](const WorkflowDefinition &a, const WorkflowDefinition &b) {
        return a.title.toLower() < b.title.toLower();
    });
    return out;
}

QStringList discoverDoctypes(const QString &doctypesRoot)
{
    QDir().mkpath(doctypesRoot);
    QDir dir(doctypesRoot);
    QStringList out;
    for (const QFileInfo &fi : dir.entryInfoList({QStringLiteral("*.md")}, QDir::Files)) {
        if (!fi.fileName().startsWith(QLatin1Char('_')))
            out << fi.absoluteFilePath();
    }
    out.sort(Qt::CaseInsensitive);
    return out;
}

QStringList discoverPrompts(const QString &promptsRoot)
{
    QDir().mkpath(promptsRoot);
    QStringList out;
    QDirIterator it(promptsRoot, {QStringLiteral("*.prompt.md")}, QDir::Files,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        if (!QFileInfo(path).fileName().startsWith(QLatin1Char('_')))
            out << path;
    }
    out.sort(Qt::CaseInsensitive);
    return out;
}

// ---- SettingsStore (QSettings ini backend) ----

SettingsStore::SettingsStore(const QString &dbPath)
{
    // The Python store uses a .sqlite3 file; we keep the same root location but
    // swap the extension to .ini for a dependency-free QSettings backend.
    QFileInfo fi(dbPath);
    m_iniPath = fi.absolutePath() + QLatin1Char('/') + fi.completeBaseName() +
                QStringLiteral(".ini");
    QDir().mkpath(fi.absolutePath());
    DebugLog::trace(QStringLiteral("PROMPT:SETTINGS-READY path=%1").arg(m_iniPath),
                    QStringLiteral("TRACE"), QStringLiteral("PromptData.cpp"));
}

QString SettingsStore::getValue(const QString &key, const QString &def) const
{
    QSettings s(m_iniPath, QSettings::IniFormat);
    return s.value(QStringLiteral("settings/") + key, def).toString();
}

void SettingsStore::setValue(const QString &key, const QString &value)
{
    QSettings s(m_iniPath, QSettings::IniFormat);
    s.setValue(QStringLiteral("settings/") + key, value);
}

QVariant SettingsStore::getJson(const QString &key, const QVariant &def) const
{
    const QString raw = getValue(key);
    if (raw.isEmpty())
        return def;
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(raw.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError)
        return def;
    return doc.toVariant();
}

void SettingsStore::setJson(const QString &key, const QVariant &value)
{
    setValue(key, QString::fromUtf8(QJsonDocument::fromVariant(value).toJson(QJsonDocument::Compact)));
}

} // namespace prompt
