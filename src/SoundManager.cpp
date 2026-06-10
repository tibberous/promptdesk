#include "SoundManager.h"

#include "DebugLog.h"
#include "PromptData.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QSettings>

#ifdef Q_OS_WIN
#include <windows.h>
#include <mmsystem.h>
#endif

namespace prompt {

// Mirror of PromptSoundManager.EVENT_FILES (prompt_app.py). The 'enable' entry
// preserves the intentionally-misspelled uploaded asset filename "ebable".
static QHash<QString, QString> eventFiles()
{
    QHash<QString, QString> m;
    m[QStringLiteral("startup")] = QStringLiteral("open_and_close_application");
    m[QStringLiteral("ready")] = QStringLiteral("connect");
    m[QStringLiteral("click")] = QStringLiteral("click");
    m[QStringLiteral("save")] = QStringLiteral("tick");
    m[QStringLiteral("error")] = QStringLiteral("error");
    m[QStringLiteral("open_modal")] = QStringLiteral("open_modal");
    m[QStringLiteral("close_modal")] = QStringLiteral("close_modal");
    m[QStringLiteral("enable")] = QStringLiteral("ebable");
    m[QStringLiteral("disable")] = QStringLiteral("disable");
    m[QStringLiteral("popup")] = QStringLiteral("popup");
    m[QStringLiteral("shell")] = QStringLiteral("shell");
    m[QStringLiteral("minimize")] = QStringLiteral("minimize");
    m[QStringLiteral("maximize")] = QStringLiteral("maximize");
    return m;
}

SoundManager::SoundManager(const AppPaths &paths, SettingsStore *settings)
    : m_root(paths.root), m_settings(settings)
{
    m_soundRoot = QDir(paths.assets).filePath(QStringLiteral("sounds"));
    m_enabled = readBool(QStringLiteral("sounds.enabled"), true);
    DebugLog::trace(QStringLiteral("PROMPT:SOUND:INIT enabled=%1 root=%2 exists=%3")
                        .arg(m_enabled ? QStringLiteral("1") : QStringLiteral("0"),
                             m_soundRoot,
                             QDir(m_soundRoot).exists() ? QStringLiteral("1") : QStringLiteral("0")),
                    QStringLiteral("TRACE"), QStringLiteral("SoundManager.cpp"));
}

bool SoundManager::readBool(const QString &key, bool def) const
{
    QString raw;
    if (m_settings)
        raw = m_settings->getValue(key, QString());
    if (raw.isEmpty())
        return def;
    const QString low = raw.trimmed().toLower();
    return !(low == QStringLiteral("0") || low == QStringLiteral("false")
             || low == QStringLiteral("no") || low == QStringLiteral("off")
             || low == QStringLiteral("disabled"));
}

void SoundManager::setEnabled(bool enabled)
{
    m_enabled = enabled;
    const QString value = m_enabled ? QStringLiteral("true") : QStringLiteral("false");
    if (m_settings)
        m_settings->setValue(QStringLiteral("sounds.enabled"), value);
    // Dual-write to config.ini [sounds] like the Python set_enabled().
    const QString cfg = QDir(m_root).filePath(QStringLiteral("config.ini"));
    QSettings ini(cfg, QSettings::IniFormat);
    ini.beginGroup(QStringLiteral("sounds"));
    ini.setValue(QStringLiteral("enabled"), value);
    ini.endGroup();
    ini.sync();
    DebugLog::trace(QStringLiteral("PROMPT:SOUND:SETTING enabled=%1").arg(value),
                    QStringLiteral("TRACE"), QStringLiteral("SoundManager.cpp"));
}

QString SoundManager::eventPath(const QString &event) const
{
    static const QHash<QString, QString> files = eventFiles();
    const QString key = event.trimmed().toLower();
    const QString stem = files.value(key, key);
    if (stem.isEmpty())
        return QString();
    const QString candidate = QDir(m_soundRoot).filePath(stem + QStringLiteral(".wav"));
    QFileInfo fi(candidate);
    if (fi.exists() && fi.isFile() && fi.size() > 0)
        return candidate;
    return QString();
}

void SoundManager::play(const QString &event, bool force)
{
    if (!force && !m_enabled)
        return;
    const QString path = eventPath(event);
    if (path.isEmpty()) {
        DebugLog::trace(QStringLiteral("PROMPT:SOUND:MISSING event=%1").arg(event),
                        QStringLiteral("TRACE"), QStringLiteral("SoundManager.cpp"));
        return;
    }
#ifdef Q_OS_WIN
    // Async, no-stop-on-repeat playback via the Win32 multimedia API. No extra
    // Qt module or shipped DLL needed (winmm is part of Windows).
    const QString nativePath = QDir::toNativeSeparators(path);
    PlaySoundW(reinterpret_cast<const wchar_t *>(nativePath.utf16()), nullptr,
               SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
    DebugLog::trace(QStringLiteral("PROMPT:SOUND:PLAY event=%1 path=%2").arg(event, path),
                    QStringLiteral("TRACE"), QStringLiteral("SoundManager.cpp"));
#else
    Q_UNUSED(path);
#endif
}

} // namespace prompt
