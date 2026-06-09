#include "DebugLog.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcessEnvironment>
#include <QTextStream>
#include <QThread>

#include <cstdio>

namespace prompt {

QString DebugLog::stamp()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
}

QString DebugLog::runtimeRoot()
{
    const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    QString raw = env.value(QStringLiteral("PROMPT_DEBUG_ROOT"));
    if (raw.isEmpty())
        raw = env.value(QStringLiteral("PROMPT_RUN_LOG_ROOT"));
    if (!raw.trimmed().isEmpty())
        return QDir(raw.trimmed()).absolutePath();
    // Fall back to the directory containing the executable.
    const QString appDir = QCoreApplication::applicationDirPath();
    if (!appDir.isEmpty())
        return appDir;
    return QDir::currentPath();
}

QString DebugLog::debugLogPath()
{
    const QString raw =
        QProcessEnvironment::systemEnvironment().value(QStringLiteral("PROMPT_DEBUG_LOG")).trimmed();
    if (!raw.isEmpty())
        return QFileInfo(raw).absoluteFilePath();
    return QDir(runtimeRoot()).filePath(QStringLiteral("debug.log"));
}

void DebugLog::writeRaw(const QString &line)
{
    const QString path = debugLogPath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&file);
        out.setEncoding(QStringConverter::Utf8);
        out << line << '\n';
        file.close();
    }
}

void DebugLog::trace(const QString &message, const QString &level, const QString &source,
                     const QString &stream, bool toScreen)
{
    if (message.trimmed().isEmpty())
        return;
    const QString lvl = level.isEmpty() ? QStringLiteral("TRACE") : level.toUpper();
    QString prefix = QStringLiteral("%1 [%2] pid=%3 thread=%4")
                         .arg(stamp(), lvl)
                         .arg(QCoreApplication::applicationPid())
                         .arg(reinterpret_cast<quintptr>(QThread::currentThreadId()));
    if (!source.isEmpty())
        prefix += QStringLiteral(" source=%1").arg(source);
    if (!stream.isEmpty())
        prefix += QStringLiteral(" stream=%1").arg(stream);
    writeRaw(prefix + QLatin1Char(' ') + message.trimmed());

    if (toScreen) {
        const bool err = stream.toLower() == QLatin1String("stderr") ||
                         lvl == QLatin1String("WARN") || lvl == QLatin1String("ERROR") ||
                         lvl == QLatin1String("FATAL");
        const QString screen = QStringLiteral("[%1:%2] %3")
                                   .arg(lvl, source.isEmpty() ? QStringLiteral("Prompt") : source,
                                        message);
        std::fprintf(err ? stderr : stdout, "%s\n", screen.toLocal8Bit().constData());
        std::fflush(err ? stderr : stdout);
    }
}

void DebugLog::stage(const QString &name, const QString &detail, const QString &source)
{
    QString label = name.trimmed();
    if (label.isEmpty())
        label = QStringLiteral("stage");
    const QString suffix = detail.trimmed();
    trace(suffix.isEmpty() ? label : (label + QLatin1Char(' ') + suffix),
          QStringLiteral("STAGE"), source);
}

void DebugLog::exception(const QString &message, const QString &source, const QString &context)
{
    const QString header =
        QStringLiteral("[CAPTURED-EXCEPTION] source=%1 context=%2 message=%3")
            .arg(source, context, message);
    trace(header, QStringLiteral("ERROR"), source, QStringLiteral("stderr"));
}

} // namespace prompt
