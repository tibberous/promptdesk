// PromptData.h — C++/Qt port of the Prompt data layer.
// Combines: AppPaths + build_default_paths (prompt_app.py), PromptDocument +
// parse/serialize_prompt_document, discover_workflows/doctypes/prompts, and the
// File/Files helpers (File.py, Files.py). The Python app stores settings in a
// SQLAlchemy/SQLite DB; here SettingsStore wraps QSettings (ini) for the same
// get/set/json API surface.
#pragma once

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVariant>

namespace prompt {

// Mirror of AppPaths (prompt_app.py): the writable runtime root + content dirs.
struct AppPaths {
    QString root;
    QString workflows;
    QString doctypes;
    QString prompts;
    QString generated;
    QString fonts;
    QString assets;
    QString help;
};

// build_default_paths(root): resolve content dirs and ensure they exist.
AppPaths buildDefaultPaths(const QString &root);

// PromptDocument (@dataclass in prompt_app.py).
struct PromptDocument {
    QString title;
    QString task;
    QString context;
    QString workflowSlug;
    QString doctypeName;
    QString bucketName;
};

// parse_prompt_document / serialize_prompt_document (prompt_app.py).
PromptDocument parsePromptDocument(const QString &text, const QString &fallbackTitle);
QString serializePromptDocument(const PromptDocument &doc);

// A discovered workflow (WorkflowDefinition).
struct WorkflowDefinition {
    QString slug;
    QString title;
    QString sourcePath;
    QString folder;
};

// discover_* helpers — walk the content dirs and return sorted entries.
QList<WorkflowDefinition> discoverWorkflows(const QString &workflowsRoot);
QStringList discoverDoctypes(const QString &doctypesRoot);
QStringList discoverPrompts(const QString &promptsRoot);

// File helpers (File.py): traced read/write of UTF-8 text.
namespace File {
QString readText(const QString &path);
bool writeText(const QString &path, const QString &text);
} // namespace File

// Slug / friendly-title helpers used across discovery (_slugify, _friendly...).
QString slugify(const QString &value);
QString friendlyTitle(const QString &stem);

// SettingsStore — QSettings(ini)-backed replacement for the SQLAlchemy store.
// Same get_value/set_value/get_json/set_json contract as prompt_app.py.
class SettingsStore {
public:
    explicit SettingsStore(const QString &dbPath);

    QString getValue(const QString &key, const QString &def = QString()) const;
    void setValue(const QString &key, const QString &value);
    QVariant getJson(const QString &key, const QVariant &def = QVariant()) const;
    void setJson(const QString &key, const QVariant &value);
    QString path() const { return m_iniPath; }

private:
    QString m_iniPath;
};

} // namespace prompt
