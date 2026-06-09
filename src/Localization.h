// Localization.h — C++/Qt port of the PromptLocalization layer in prompt_app.py
// plus Localization.py. Flattened dotted keys (e.g. "tab.prompts") resolve to
// the active language, falling back to English. Languages: EN/ES/DE/RU/FR/HI/ZH/UK.
#pragma once

#include <QHash>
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

private:
    static const QHash<QString, QHash<QString, QString>> &tables();
    QString m_language;
};

} // namespace prompt
