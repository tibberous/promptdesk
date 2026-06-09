// FileOps.cpp — implementation of the File.py + Files.py port (see FileOps.h).
#include "FileOps.h"
#include "DebugLog.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <algorithm>

namespace prompt {
namespace fs {

// ---------------------------------------------------------------------------
// File — identity
// ---------------------------------------------------------------------------

QString File::name() const { return QFileInfo(m_path).fileName(); }

QString File::stem() const { return QFileInfo(m_path).completeBaseName(); }

QString File::suffix() const
{
    const QString s = QFileInfo(m_path).suffix();
    return s.isEmpty() ? QString() : (QStringLiteral(".") + s.toLower());
}

// ---------------------------------------------------------------------------
// File — metadata
// ---------------------------------------------------------------------------

bool File::exists() const { return QFileInfo::exists(m_path); }

qint64 File::size() const
{
    const QFileInfo fi(m_path);
    return fi.exists() ? fi.size() : 0;
}

qint64 File::mtime() const
{
    const QFileInfo fi(m_path);
    return fi.exists() ? fi.lastModified().toSecsSinceEpoch() : 0;
}

bool File::setMtime(qint64 epochSeconds)
{
    // Qt has no portable utime; touch by re-stamping via QFile open/close is not
    // sufficient to set an arbitrary time. We set "now" by opening for append,
    // and honor an explicit time on Windows/Unix is left as a TODO.
    QFile f(m_path);
    if (!f.exists())
        return false;
    if (epochSeconds < 0) {
        // Touch to now: open RW and write zero bytes updates mtime on most FS.
        if (!f.open(QIODevice::ReadWrite))
            return false;
        f.close();
        return true;
    }
    // TODO: port File.py:setMtime arbitrary-timestamp (needs utime()/SetFileTime).
    return false;
}

// ---------------------------------------------------------------------------
// File — read
// ---------------------------------------------------------------------------

QString File::readText() const
{
    QFile f(m_path);
    if (!f.open(QIODevice::ReadOnly)) {
        DebugLog::exception(QStringLiteral("readText failed: %1").arg(m_path),
                            QStringLiteral("FileOps.cpp"), QStringLiteral("File::readText"));
        return QString();
    }
    const QByteArray raw = f.readAll();
    return QString::fromUtf8(raw);
}

QByteArray File::readBytes() const
{
    QFile f(m_path);
    if (!f.open(QIODevice::ReadOnly)) {
        DebugLog::exception(QStringLiteral("readBytes failed: %1").arg(m_path),
                            QStringLiteral("FileOps.cpp"), QStringLiteral("File::readBytes"));
        return QByteArray();
    }
    return f.readAll();
}

QStringList File::readLines() const
{
    const QString text = readText();
    return text.split(QRegularExpression(QStringLiteral("\r\n|\r|\n")));
}

// ---------------------------------------------------------------------------
// File — write
// ---------------------------------------------------------------------------

qint64 File::writeText(const QString &text) const
{
    ensureParent(m_path);
    QFile f(m_path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        DebugLog::exception(QStringLiteral("writeText failed: %1").arg(m_path),
                            QStringLiteral("FileOps.cpp"), QStringLiteral("File::writeText"));
        return 0;
    }
    const QByteArray data = text.toUtf8();
    const qint64 n = f.write(data);
    return n < 0 ? 0 : n;
}

qint64 File::writeBytes(const QByteArray &payload) const
{
    ensureParent(m_path);
    QFile f(m_path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        DebugLog::exception(QStringLiteral("writeBytes failed: %1").arg(m_path),
                            QStringLiteral("FileOps.cpp"), QStringLiteral("File::writeBytes"));
        return 0;
    }
    const qint64 n = f.write(payload);
    return n < 0 ? 0 : n;
}

qint64 File::appendText(const QString &text) const
{
    ensureParent(m_path);
    QFile f(m_path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Append)) {
        DebugLog::exception(QStringLiteral("appendText failed: %1").arg(m_path),
                            QStringLiteral("FileOps.cpp"), QStringLiteral("File::appendText"));
        return 0;
    }
    const qint64 n = f.write(text.toUtf8());
    return n < 0 ? 0 : n;
}

// ---------------------------------------------------------------------------
// File — move / copy / delete
// ---------------------------------------------------------------------------

File File::copyTo(const QString &target) const
{
    copy2(m_path, target);
    return File(target);
}

bool File::moveTo(const QString &target)
{
    ensureParent(target);
    if (QFile::exists(target))
        QFile::remove(target);
    if (QFile::rename(m_path, target)) {
        m_path = target;
        return true;
    }
    // Cross-device fallback: copy + delete.
    if (copy2(m_path, target) && QFile::remove(m_path)) {
        m_path = target;
        return true;
    }
    DebugLog::exception(QStringLiteral("moveTo failed: %1 -> %2").arg(m_path, target),
                        QStringLiteral("FileOps.cpp"), QStringLiteral("File::moveTo"));
    return false;
}

bool File::remove() const { return QFile::remove(m_path); }

bool File::zeroOut() const
{
    const qint64 n = size();
    return writeBytes(QByteArray(static_cast<int>(n), '\0')) >= 0;
}

bool File::deleteSecure() const { return zeroOut() && remove(); }

// ---------------------------------------------------------------------------
// File — hashing
// ---------------------------------------------------------------------------

static QString hashHex(const QByteArray &data, QCryptographicHash::Algorithm algo)
{
    return QString::fromLatin1(QCryptographicHash::hash(data, algo).toHex());
}

QString File::md5Hex() const { return hashHex(readBytes(), QCryptographicHash::Md5); }
QString File::sha1Hex() const { return hashHex(readBytes(), QCryptographicHash::Sha1); }
QString File::sha256Hex() const { return hashHex(readBytes(), QCryptographicHash::Sha256); }
QString File::base64Encode() const { return QString::fromLatin1(readBytes().toBase64()); }

// ---------------------------------------------------------------------------
// File — static gateway
// ---------------------------------------------------------------------------

QString File::ensureParent(const QString &path)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    return path;
}

bool File::copy2(const QString &src, const QString &dst)
{
    ensureParent(dst);
    if (QFile::exists(dst))
        QFile::remove(dst);
    return QFile::copy(src, dst);
}

bool File::copytree(const QString &src, const QString &dst)
{
    const QDir srcDir(src);
    if (!srcDir.exists())
        return false;
    QDir().mkpath(dst);
    bool ok = true;
    QDirIterator it(src, QDir::AllEntries | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QString rel = srcDir.relativeFilePath(it.filePath());
        const QString target = QDir(dst).filePath(rel);
        if (it.fileInfo().isDir())
            QDir().mkpath(target);
        else
            ok = copy2(it.filePath(), target) && ok;
    }
    return ok;
}

// ===========================================================================
// Files — collection
// ===========================================================================

Files Files::glob(const QString &root, const QString &pattern)
{
    QVector<File> out;
    // Support a leading "**/" recursive marker like the Python glob patterns.
    const bool recursive = pattern.startsWith(QStringLiteral("**/"));
    const QString pat = recursive ? pattern.mid(3) : pattern;
    QDir::Filters filt = QDir::Files;
    QStringList names = pat.isEmpty() ? QStringList{QStringLiteral("*")} : QStringList{pat};
    QDirIterator::IteratorFlags flags =
        recursive ? QDirIterator::Subdirectories : QDirIterator::NoIteratorFlags;
    QDirIterator it(root, names, filt, flags);
    while (it.hasNext()) {
        it.next();
        out.append(File(it.filePath()));
    }
    std::sort(out.begin(), out.end(),
              [](const File &a, const File &b) { return a.path() < b.path(); });
    return Files(out);
}

Files Files::fromDir(const QString &dir, bool recursive, const QString &pattern)
{
    return glob(dir, recursive ? (QStringLiteral("**/") + pattern) : pattern);
}

QStringList Files::toPaths() const
{
    QStringList paths;
    paths.reserve(m_files.size());
    for (const File &f : m_files)
        paths.append(f.path());
    return paths;
}

Files Files::filter(const std::function<bool(const File &)> &pred) const
{
    QVector<File> out;
    for (const File &f : m_files)
        if (pred(f))
            out.append(f);
    return Files(out);
}

Files Files::existing() const
{
    return filter([](const File &f) { return f.exists(); });
}

Files Files::missing() const
{
    return filter([](const File &f) { return !f.exists(); });
}

Files Files::withSuffix(const QStringList &suffixes) const
{
    QStringList wanted;
    for (const QString &s : suffixes) {
        const QString lc = s.toLower();
        wanted.append(lc.startsWith(QLatin1Char('.')) ? lc : (QStringLiteral(".") + lc));
    }
    return filter([&wanted](const File &f) { return wanted.contains(f.suffix()); });
}

qint64 Files::totalSize() const
{
    qint64 total = 0;
    for (const File &f : m_files)
        total += f.size();
    return total;
}

bool Files::allExist() const
{
    for (const File &f : m_files)
        if (!f.exists())
            return false;
    return true;
}

bool Files::anyExist() const
{
    for (const File &f : m_files)
        if (f.exists())
            return true;
    return false;
}

int Files::deleteAll() const
{
    int n = 0;
    for (const File &f : m_files)
        if (f.remove())
            ++n;
    return n;
}

int Files::copyAllTo(const QString &dir) const
{
    QDir().mkpath(dir);
    int n = 0;
    for (const File &f : m_files)
        if (File::copy2(f.path(), QDir(dir).filePath(f.name())))
            ++n;
    return n;
}

int Files::moveAllTo(const QString &dir)
{
    QDir().mkpath(dir);
    int n = 0;
    for (File &f : m_files)
        if (f.moveTo(QDir(dir).filePath(f.name())))
            ++n;
    return n;
}

int Files::touchAll()
{
    int n = 0;
    for (File &f : m_files)
        if (f.setMtime())
            ++n;
    return n;
}

bool Files::zip(const QString &dest, bool flatten, const QString &root) const
{
    // QuaZip is not a dependency. Shell out to a system zipper. On Windows 10+,
    // tar.exe (bsdtar) ships in System32 and can produce a real .zip via
    // `-a -c -f out.zip <files>`. This keeps the dependency surface at zero.
    File::ensureParent(dest);
    if (QFile::exists(dest))
        QFile::remove(dest);

    QStringList args;
    args << QStringLiteral("-a") << QStringLiteral("-c") << QStringLiteral("-f") << dest;

    const QString base = root.isEmpty() ? QDir::currentPath() : root;
    QString workDir = base;
    for (const File &f : m_files) {
        if (!f.exists())
            continue;
        if (flatten) {
            // Add by absolute path; arcname flattening isn't supported by tar
            // directly, so we cd into each file's dir per entry is overkill —
            // for flatten we pass the relative name from its own directory.
            args << f.path();
        } else {
            const QString rel = QDir(base).relativeFilePath(f.path());
            args << (rel.startsWith(QStringLiteral("..")) ? f.path() : rel);
        }
    }

    QProcess proc;
    if (!flatten)
        proc.setWorkingDirectory(workDir);
    proc.start(QStringLiteral("tar"), args);
    if (!proc.waitForStarted(5000)) {
        DebugLog::exception(QStringLiteral("zip: tar.exe not available"),
                            QStringLiteral("FileOps.cpp"), QStringLiteral("Files::zip"));
        return false;
    }
    proc.waitForFinished(120000);
    return proc.exitStatus() == QProcess::NormalExit && proc.exitCode() == 0;
}

QVector<QPair<QString, QString>> Files::md5Manifest() const
{
    QVector<QPair<QString, QString>> out;
    for (const File &f : m_files)
        if (f.exists())
            out.append({f.name(), f.md5Hex()});
    return out;
}

QVector<QPair<QString, QString>> Files::sha1Manifest() const
{
    QVector<QPair<QString, QString>> out;
    for (const File &f : m_files)
        if (f.exists())
            out.append({f.name(), f.sha1Hex()});
    return out;
}

} // namespace fs
} // namespace prompt
