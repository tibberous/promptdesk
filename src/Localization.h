// Localization.h — C++/Qt port of the PromptLocalization layer in prompt_app.py
// plus Localization.py. Flattened dotted keys (e.g. "tab.prompts") resolve to
// the active language, falling back to English. Languages: EN/ES/DE/RU/FR/HI/ZH/UK.
#pragma once

#include <QHash>
#include <QIcon>
#include <QString>
#include <QStringList>

namespace prompt {

class Localization {
public:
    // Resolve language code (EN/ES/...) from CLI args, env, then config.ini.
    static QString resolve(const QString &root, const QStringList &argv);
    // Normalize an arbitrary language token to a canonical code; default EN.
    static QString normalize(const QString &value);

    explicit Localization(const QString &language = QStringLiteral("EN"));

    // Look up a flattened dotted key for the active language (EN fallback).
    QString t(const QString &key) const;
    QString language() const { return m_language; }
    void setLanguage(const QString &language);

    static QStringList supportedLanguages();
    // Native-name label for a language code (e.g. "Espanol"), as shown in the
    // language picker. Port of PROMPT_LANGUAGE_NAMES.
    static QString languageName(const QString &code);
    // Decode the bundled base64 SVG flag for a language code into a crisp icon.
    // Port of _language_flag_icon() + LANGUAGE_FLAG_SVG_BLOBS in prompt_app.py.
    static QIcon flagIcon(const QString &code);

private:
    static const QHash<QString, QHash<QString, QString>> &tables();
    QString m_language;
};

} // namespace prompt
