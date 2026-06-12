#include "Localization.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QPixmap>
#include <QProcessEnvironment>
#include <QSettings>
#include <QTextStream>

namespace prompt {

// English base table (flattened dotted keys). Ported from PROMPT_TEXT_EN in
// prompt_app.py. Non-English languages reuse these strings unless overridden;
// the Python app's completion-translation tables mostly keep app.title etc.
// identical, so this faithfully covers the visible UI shell.
static QHash<QString, QString> englishTable()
{
    QHash<QString, QString> en;
    en[QStringLiteral("app.title")] = QStringLiteral("PromptGen 1.0.0");
    en[QStringLiteral("menu.file")] = QStringLiteral("File");
    en[QStringLiteral("menu.language")] = QStringLiteral("Language");
    en[QStringLiteral("menu.help")] = QStringLiteral("Help");
    en[QStringLiteral("action.new_prompt")] = QStringLiteral("New Prompt");
    en[QStringLiteral("action.open_prompt")] = QStringLiteral("Open Prompt...");
    en[QStringLiteral("action.save_prompt")] = QStringLiteral("Save Prompt");
    en[QStringLiteral("action.save_workflow")] = QStringLiteral("Save Workflow");
    en[QStringLiteral("action.save_doctype")] = QStringLiteral("Save Doctype");
    en[QStringLiteral("action.open_font")] = QStringLiteral("Open Font...");
    en[QStringLiteral("action.reload_everything")] = QStringLiteral("Reload Everything");
    en[QStringLiteral("action.about_prompt")] = QStringLiteral("About PromptGen");
    en[QStringLiteral("action.about_prompt_ellipsis")] = QStringLiteral("About PromptGen...");
    en[QStringLiteral("toolbar.main")] = QStringLiteral("Main");
    en[QStringLiteral("toolbar.language")] = QStringLiteral("Language");
    en[QStringLiteral("tab.prompts")] = QStringLiteral("Prompts");
    en[QStringLiteral("tab.doctypes")] = QStringLiteral("Doctypes");
    en[QStringLiteral("tab.fonts")] = QStringLiteral("Fonts");
    en[QStringLiteral("tab.help")] = QStringLiteral("Help");
    en[QStringLiteral("tab.settings")] = QStringLiteral("Settings");
    en[QStringLiteral("pane.prompt")] = QStringLiteral("Prompt");
    en[QStringLiteral("pane.doctype")] = QStringLiteral("Doctype");
    en[QStringLiteral("pane.workflow")] = QStringLiteral("Workflow");
    en[QStringLiteral("button.save")] = QStringLiteral("Save");
    en[QStringLiteral("button.home")] = QStringLiteral("Home");
    en[QStringLiteral("button.reload")] = QStringLiteral("Reload");
    en[QStringLiteral("button.close")] = QStringLiteral("Close");
    en[QStringLiteral("button.save_db")] = QStringLiteral("Save DB Settings");
    en[QStringLiteral("group.about_prompt")] = QStringLiteral("About PromptGen");
    en[QStringLiteral("group.db_connection")] = QStringLiteral("DB Connection");
    en[QStringLiteral("about.title")] = QStringLiteral("About PromptGen");
    en[QStringLiteral("about.badge")] = QStringLiteral("PromptGen 1.0.0");
    en[QStringLiteral("about.description")] = QStringLiteral(
        "A no-code desktop prompt generator for building real-world prompts, "
        "doctypes, and workflows that are powerful right out of the box.");
    en[QStringLiteral("about.license_text")] = QStringLiteral("Released under the MIT License");
    en[QStringLiteral("source.view_source")] = QStringLiteral("\xF0\x9F\x93\x84 View Source");
    en[QStringLiteral("source.view_source_title")] = QStringLiteral("View Source");
    en[QStringLiteral("fonts.open")] = QStringLiteral("Open Font...");
    en[QStringLiteral("fonts.reload")] = QStringLiteral("Reload Fonts");
    en[QStringLiteral("fonts.add_selected")] = QStringLiteral("Add Selected \xE2\x86\x92");
    en[QStringLiteral("fonts.remove_selected")] = QStringLiteral("Remove Selected");
    en[QStringLiteral("fonts.clear")] = QStringLiteral("Clear");
    en[QStringLiteral("fonts.export")] = QStringLiteral("Export Font...");
    en[QStringLiteral("settings.host")] = QStringLiteral("Host");
    en[QStringLiteral("settings.port")] = QStringLiteral("Port");
    en[QStringLiteral("settings.database")] = QStringLiteral("Database");
    en[QStringLiteral("settings.user")] = QStringLiteral("User");
    en[QStringLiteral("settings.password")] = QStringLiteral("Password");
    en[QStringLiteral("settings.sound_effects")] = QStringLiteral("Sound Effects");
    en[QStringLiteral("settings.sound_effects_tip")] =
        QStringLiteral("Play short UI sound effects for app events.");
    en[QStringLiteral("status.saved_db")] = QStringLiteral("Database settings saved.");
    en[QStringLiteral("status.sounds_enabled")] = QStringLiteral("Sound effects enabled.");
    en[QStringLiteral("status.sounds_disabled")] = QStringLiteral("Sound effects disabled.");
    en[QStringLiteral("status.language_set")] = QStringLiteral("Language set: %1");
    en[QStringLiteral("fonts.open_dialog_title")] = QStringLiteral("Open Font");
    en[QStringLiteral("fonts.added")] = QStringLiteral("Added font: %1");
    en[QStringLiteral("fonts.export_dialog_title")] = QStringLiteral("Export Font");
    en[QStringLiteral("fonts.exported")] = QStringLiteral("Exported font: %1");
    en[QStringLiteral("prompt.selector.prompt")] = QStringLiteral("Prompt");
    en[QStringLiteral("prompt.selector.workflow")] = QStringLiteral("Workflow");
    en[QStringLiteral("prompt.selector.doctype")] = QStringLiteral("Doctype");
    // Prompt generator surface (port of the prompt_generator.js dock + form).
    en[QStringLiteral("generator.title")] = QStringLiteral("Prompt Generator");
    en[QStringLiteral("generator.generate")] = QStringLiteral("Generate");
    en[QStringLiteral("generator.copy")] = QStringLiteral("Copy");
    en[QStringLiteral("generator.placeholder")] =
        QStringLiteral("Your generated prompt will appear here.");
    en[QStringLiteral("generator.form.title")] = QStringLiteral("Title");
    en[QStringLiteral("generator.form.task")] = QStringLiteral("Task");
    en[QStringLiteral("generator.form.context")] = QStringLiteral("Context");
    en[QStringLiteral("generator.form.extra_instruction")] =
        QStringLiteral("Extra Instruction");
    en[QStringLiteral("generator.block.instructions")] = QStringLiteral("Instructions");
    en[QStringLiteral("generator.block.workflow_markdown")] =
        QStringLiteral("Workflow markdown");
    en[QStringLiteral("generator.block.doctype")] = QStringLiteral("Doctype");
    en[QStringLiteral("generator.status")] = QStringLiteral("ready lines=%1 chars=%2");
    en[QStringLiteral("generator.copied")] = QStringLiteral("Generated prompt copied.");
    en[QStringLiteral("help.full_help_missing")] = QStringLiteral(
        "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>Prompt Help</title>"
        "</head><body><h1>Prompt Help</h1><p>The full help file was not found at "
        "help/prompt_help.html.</p></body></html>");
    return en;
}

// Spanish overrides for the subset of keys that differ in PROMPT_TEXT_ES.
static QHash<QString, QString> spanishOverrides()
{
    QHash<QString, QString> es;
    es[QStringLiteral("menu.file")] = QStringLiteral("Archivo");
    es[QStringLiteral("menu.language")] = QStringLiteral("Idioma");
    es[QStringLiteral("menu.help")] = QStringLiteral("Ayuda");
    es[QStringLiteral("tab.prompts")] = QStringLiteral("Prompts");
    es[QStringLiteral("tab.doctypes")] = QStringLiteral("Doctypes");
    es[QStringLiteral("tab.fonts")] = QStringLiteral("Fuentes");
    es[QStringLiteral("tab.help")] = QStringLiteral("Ayuda");
    es[QStringLiteral("tab.settings")] = QStringLiteral("Ajustes");
    es[QStringLiteral("button.save")] = QStringLiteral("Guardar");
    es[QStringLiteral("button.home")] = QStringLiteral("Inicio");
    es[QStringLiteral("button.reload")] = QStringLiteral("Recargar");
    es[QStringLiteral("button.close")] = QStringLiteral("Cerrar");
    es[QStringLiteral("settings.host")] = QStringLiteral("Host");
    es[QStringLiteral("settings.password")] = QStringLiteral("Contrase\xC3\xB1""a");
    return es;
}

const QHash<QString, QHash<QString, QString>> &Localization::tables()
{
    static QHash<QString, QHash<QString, QString>> data;
    if (data.isEmpty()) {
        const QHash<QString, QString> en = englishTable();
        data[QStringLiteral("EN")] = en;
        // Each language starts as a copy of EN with its overrides applied so
        // unported keys gracefully fall back to English text (matching the
        // Python flatten+merge behavior).
        QHash<QString, QString> es = en;
        const auto esOver = spanishOverrides();
        for (auto it = esOver.constBegin(); it != esOver.constEnd(); ++it)
            es[it.key()] = it.value();
        data[QStringLiteral("ES")] = es;
        data[QStringLiteral("DE")] = en;
        data[QStringLiteral("RU")] = en;
        data[QStringLiteral("FR")] = en;
        data[QStringLiteral("HI")] = en;
        data[QStringLiteral("ZH")] = en;
        data[QStringLiteral("UK")] = en;
    }
    return data;
}

QStringList Localization::supportedLanguages()
{
    return {QStringLiteral("EN"), QStringLiteral("ES"), QStringLiteral("DE"),
            QStringLiteral("RU"), QStringLiteral("FR"), QStringLiteral("HI"),
            QStringLiteral("ZH"), QStringLiteral("UK")};
}

QString Localization::normalize(const QString &value)
{
    const QString raw = value.trimmed().toUpper();
    if (raw.isEmpty())
        return QStringLiteral("EN");
    if (raw == QLatin1String("ES") || raw == QLatin1String("SPANISH") ||
        raw == QLatin1String("ESP"))
        return QStringLiteral("ES");
    if (raw == QLatin1String("DE") || raw == QLatin1String("GERMAN"))
        return QStringLiteral("DE");
    if (raw == QLatin1String("RU") || raw == QLatin1String("RUSSIAN"))
        return QStringLiteral("RU");
    if (raw == QLatin1String("FR") || raw == QLatin1String("FRENCH"))
        return QStringLiteral("FR");
    if (raw == QLatin1String("HI") || raw == QLatin1String("HINDI"))
        return QStringLiteral("HI");
    if (raw == QLatin1String("ZH") || raw == QLatin1String("CN") ||
        raw == QLatin1String("CHINESE"))
        return QStringLiteral("ZH");
    if (raw == QLatin1String("UK") || raw == QLatin1String("UA") ||
        raw == QLatin1String("UKRAINIAN"))
        return QStringLiteral("UK");
    if (supportedLanguages().contains(raw))
        return raw;
    return QStringLiteral("EN");
}

QString Localization::resolve(const QString &root, const QStringList &argv)
{
    // 1) CLI flags like --es / --language=de
    for (const QString &tokenRaw : argv) {
        const QString token = tokenRaw.trimmed().toLower();
        for (const QString &code : {QStringLiteral("en"), QStringLiteral("es"),
                                    QStringLiteral("de"), QStringLiteral("ru"),
                                    QStringLiteral("fr"), QStringLiteral("hi"),
                                    QStringLiteral("zh"), QStringLiteral("uk")}) {
            if (token == code || token == QStringLiteral("--") + code ||
                token == QStringLiteral("-") + code || token == QStringLiteral("/") + code)
                return normalize(code);
        }
        for (const QString &prefix : {QStringLiteral("--language="), QStringLiteral("--lang="),
                                      QStringLiteral("-language="), QStringLiteral("-lang=")}) {
            if (token.startsWith(prefix))
                return normalize(token.mid(prefix.length()));
        }
    }
    // 2) env override
    const QString env =
        QProcessEnvironment::systemEnvironment().value(QStringLiteral("PROMPT_LANGUAGE")).trimmed();
    if (!env.isEmpty())
        return normalize(env);
    // 3) config.ini [ui] language
    const QString cfgPath = QDir(root).filePath(QStringLiteral("config.ini"));
    if (QFile::exists(cfgPath)) {
        QSettings cfg(cfgPath, QSettings::IniFormat);
        for (const QString &group : {QStringLiteral("ui/language"),
                                     QStringLiteral("prompt/language"),
                                     QStringLiteral("language/current")}) {
            const QString v = cfg.value(group).toString().trimmed();
            if (!v.isEmpty())
                return normalize(v);
        }
    }
    return QStringLiteral("EN");
}

Localization::Localization(const QString &language) : m_language(normalize(language)) {}

void Localization::setLanguage(const QString &language) { m_language = normalize(language); }

// Base64-encoded SVG flags, copied verbatim from LANGUAGE_FLAG_SVG_BLOBS in
// prompt_app.py so the C++ language bar shows the same crisp vector flags.
static QString flagBlob(const QString &code)
{
    static QHash<QString, QString> blobs;
    if (blobs.isEmpty()) {
        blobs[QStringLiteral("EN")] = QStringLiteral(
            "PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2MC"
            "A0MCI+PHJlY3Qgd2lkdGg9IjYwIiBoZWlnaHQ9IjQwIiBmaWxsPSIjMDEyMTY5Ii8+PHBhdGgg"
            "ZD0iTTAgMCA2MCA0ME02MCAwIDAgNDAiIHN0cm9rZT0iI2ZmZiIgc3Ryb2tlLXdpZHRoPSI4Ii"
            "8+PHBhdGggZD0iTTAgMCA2MCA0ME02MCAwIDAgNDAiIHN0cm9rZT0iI2M4MTAyZSIgc3Ryb2tl"
            "LXdpZHRoPSI0Ii8+PHBhdGggZD0iTTMwIDB2NDBNMCAyMGg2MCIgc3Ryb2tlPSIjZmZmIiBzdH"
            "Jva2Utd2lkdGg9IjEyIi8+PHBhdGggZD0iTTMwIDB2NDBNMCAyMGg2MCIgc3Ryb2tlPSIjYzgx"
            "MDJlIiBzdHJva2Utd2lkdGg9IjYiLz48L3N2Zz4=");
        blobs[QStringLiteral("ES")] = QStringLiteral(
            "PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2MC"
            "A0MCI+PHJlY3Qgd2lkdGg9IjYwIiBoZWlnaHQ9IjQwIiBmaWxsPSIjYWExNTFiIi8+PHJlY3Qg"
            "eT0iMTAiIHdpZHRoPSI2MCIgaGVpZ2h0PSIyMCIgZmlsbD0iI2YxYmYwMCIvPjwvc3ZnPg==");
        blobs[QStringLiteral("FR")] = QStringLiteral(
            "PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2MC"
            "A0MCI+PHJlY3Qgd2lkdGg9IjIwIiBoZWlnaHQ9IjQwIiBmaWxsPSIjMDA1NWE0Ii8+PHJlY3Qg"
            "eD0iMjAiIHdpZHRoPSIyMCIgaGVpZ2h0PSI0MCIgZmlsbD0iI2ZmZiIvPjxyZWN0IHg9IjQwIi"
            "B3aWR0aD0iMjAiIGhlaWdodD0iNDAiIGZpbGw9IiNlZjQxMzUiLz48L3N2Zz4=");
        blobs[QStringLiteral("DE")] = QStringLiteral(
            "PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2MC"
            "A0MCI+PHJlY3Qgd2lkdGg9IjYwIiBoZWlnaHQ9IjEzLjM0IiBmaWxsPSIjMDAwIi8+PHJlY3Qg"
            "eT0iMTMuMzMiIHdpZHRoPSI2MCIgaGVpZ2h0PSIxMy4zNCIgZmlsbD0iI2RkMDAwMCIvPjxyZW"
            "N0IHk9IjI2LjY2IiB3aWR0aD0iNjAiIGhlaWdodD0iMTMuMzQiIGZpbGw9IiNmZmNlMDAiLz48"
            "L3N2Zz4=");
        blobs[QStringLiteral("RU")] = QStringLiteral(
            "PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2MC"
            "A0MCI+PHJlY3Qgd2lkdGg9IjYwIiBoZWlnaHQ9IjEzLjM0IiBmaWxsPSIjZmZmIi8+PHJlY3Qg"
            "eT0iMTMuMzMiIHdpZHRoPSI2MCIgaGVpZ2h0PSIxMy4zNCIgZmlsbD0iIzAwMzlhNiIvPjxyZW"
            "N0IHk9IjI2LjY2IiB3aWR0aD0iNjAiIGhlaWdodD0iMTMuMzQiIGZpbGw9IiNkNTJiMWUiLz48"
            "L3N2Zz4=");
        blobs[QStringLiteral("UK")] = QStringLiteral(
            "PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2MC"
            "A0MCI+PHJlY3Qgd2lkdGg9IjYwIiBoZWlnaHQ9IjIwIiBmaWxsPSIjMDA1N2I3Ii8+PHJlY3Qg"
            "eT0iMjAiIHdpZHRoPSI2MCIgaGVpZ2h0PSIyMCIgZmlsbD0iI2ZmZDcwMCIvPjwvc3ZnPg==");
        blobs[QStringLiteral("ZH")] = QStringLiteral(
            "PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2MC"
            "A0MCI+PHJlY3Qgd2lkdGg9IjYwIiBoZWlnaHQ9IjQwIiBmaWxsPSIjZGUyOTEwIi8+PHBvbHln"
            "b24gcG9pbnRzPSIxMiw2IDE0LDEyIDIwLDEyIDE1LDE2IDE3LDIyIDEyLDE4IDcsMjIgOSwxNi"
            "A0LDEyIDEwLDEyIiBmaWxsPSIjZmZkZTAwIi8+PC9zdmc+");
        blobs[QStringLiteral("HI")] = QStringLiteral(
            "PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCA2MC"
            "A0MCI+PHJlY3Qgd2lkdGg9IjYwIiBoZWlnaHQ9IjEzLjMzMyIgZmlsbD0iI2ZmOTkzMyIvPjxy"
            "ZWN0IHk9IjEzLjMzMyIgd2lkdGg9IjYwIiBoZWlnaHQ9IjEzLjMzNCIgZmlsbD0iI2ZmZiIvPj"
            "xyZWN0IHk9IjI2LjY2NyIgd2lkdGg9IjYwIiBoZWlnaHQ9IjEzLjMzMyIgZmlsbD0iIzEzODgw"
            "OCIvPjxjaXJjbGUgY3g9IjMwIiBjeT0iMjAiIHI9IjUuMiIgZmlsbD0ibm9uZSIgc3Ryb2tlPS"
            "IjMDAwMDgwIiBzdHJva2Utd2lkdGg9IjEuMiIvPjxjaXJjbGUgY3g9IjMwIiBjeT0iMjAiIHI9"
            "IjEiIGZpbGw9IiMwMDAwODAiLz48L3N2Zz4=");
    }
    return blobs.value(code);
}

QString Localization::languageName(const QString &code)
{
    // Native language names (UTF-8 escapes; ASCII-only source per house style).
    static QHash<QString, QString> names;
    if (names.isEmpty()) {
        names[QStringLiteral("EN")] = QStringLiteral("English");
        names[QStringLiteral("ES")] = QString::fromUtf8("Espa\xC3\xB1ol");
        names[QStringLiteral("HI")] = QString::fromUtf8("\xE0\xA4\xB9\xE0\xA4\xBF\xE0\xA4\xA8\xE0\xA5\x8D\xE0\xA4\xA6\xE0\xA5\x80");
        names[QStringLiteral("ZH")] = QString::fromUtf8("\xE7\xAE\x80\xE4\xBD\x93\xE4\xB8\xAD\xE6\x96\x87");
        names[QStringLiteral("RU")] = QString::fromUtf8("\xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9");
        names[QStringLiteral("UK")] = QString::fromUtf8("\xD0\xA3\xD0\xBA\xD1\x80\xD0\xB0\xD1\x97\xD0\xBD\xD1\x81\xD1\x8C\xD0\xBA\xD0\xB0");
        names[QStringLiteral("DE")] = QStringLiteral("Deutsch");
        names[QStringLiteral("FR")] = QString::fromUtf8("Fran\xC3\xA7""ais");
    }
    const QString norm = normalize(code);
    return names.value(norm, norm);
}

QIcon Localization::flagIcon(const QString &code)
{
    const QString blob = flagBlob(normalize(code));
    if (blob.isEmpty())
        return QIcon();
    const QByteArray svg = QByteArray::fromBase64(blob.toLatin1());
    QPixmap pixmap;
    if (!pixmap.loadFromData(svg, "SVG"))
        return QIcon();
    return QIcon(pixmap);
}

QString Localization::t(const QString &key) const
{
    const auto &all = tables();
    const auto langIt = all.constFind(m_language);
    if (langIt != all.constEnd()) {
        const auto v = langIt->constFind(key);
        if (v != langIt->constEnd())
            return v.value();
    }
    const auto en = all.constFind(QStringLiteral("EN"));
    if (en != all.constEnd()) {
        const auto v = en->constFind(key);
        if (v != en->constEnd())
            return v.value();
    }
    return key; // last-resort: echo the key, matching the Python fallback
}

} // namespace prompt
