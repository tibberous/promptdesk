// SoundManager.h -- C++/Qt port of PromptSoundManager (prompt_app.py).
// Plays short UI sound effects (.wav) from assets/sounds. The Python build used
// QtMultimedia/QSoundEffect; this build uses the Win32 PlaySound API (winmm) so
// it needs no extra Qt module or shipped DLL. Enable state persists to the
// SettingsStore and config.ini, matching Python set_enabled()'s dual write.
#pragma once

#include <QString>

namespace prompt {

struct AppPaths;
class SettingsStore;

class SoundManager {
public:
    SoundManager(const AppPaths &paths, SettingsStore *settings);

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);            // persists to settings + config.ini
    void play(const QString &event, bool force = false);

private:
    QString eventPath(const QString &event) const;
    bool readBool(const QString &key, bool def) const;

    QString m_soundRoot;
    QString m_root;
    SettingsStore *m_settings = nullptr;
    bool m_enabled = true;
};

} // namespace prompt
