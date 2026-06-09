// FileOps.h — C++/Qt port of File.py + Files.py (the canonical traced file
// value-object + batch collection from the original Prompt app).
//
// Python surface ported:
//   File.py  -> prompt::fs::File   (instance + static read/write/copy/hash API)
//   Files.py -> prompt::fs::Files  (chainable batch ops: zip, filter, map,
//                                   totalSize, allExist, deleteAll, copyAllTo,
//                                   moveAllTo, glob, fromDir, md5Manifest...)
//
// Lives in nested namespace prompt::fs so it does not collide with the existing
// back-compat free functions in `namespace prompt::File` (PromptData.cpp), which
// MainWindow still calls as File::readText(path) / File::writeText(path,text).
//
// Notes on fidelity:
//  - All raw I/O routes through this module, matching the Python "everything
//    goes through File" rule.
//  - Hashes use Qt's QCryptographicHash (md5/sha1/sha256) — same digests as
//    Python's hashlib.
//  - zip() is implemented (QuaZip is not a dependency, so it shells out to the
//    OS — see FileOps.cpp). tar()/rar() are stubbed: // TODO port Files.py:tar.
//  - Lock-process probing (who_locks / restartmgr) is Windows-RestartManager
//    only and is left stubbed: // TODO port File.py:_who_locks.
#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>

namespace prompt {
namespace fs {

// Port of File.py — a traced file value object + static gateway.
class File {
public:
    File() = default;
    explicit File(const QString &path) : m_path(path) {}

    // --- identity --------------------------------------------------------
    QString path() const { return m_path; }
    QString name() const;        // File.name
    QString stem() const;        // File.stem
    QString suffix() const;      // File.suffix (lowercased, with dot)

    // --- existence / metadata -------------------------------------------
    bool exists() const;         // File.exists
    qint64 size() const;         // File.size (bytes; 0 on error)
    qint64 mtime() const;        // File.mtime (epoch seconds; 0 on error)
    bool setMtime(qint64 epochSeconds = -1); // File.setMtime (now if <0)

    // --- read ------------------------------------------------------------
    QString readText() const;            // File.readText (utf-8, replace)
    QByteArray readBytes() const;        // File.readBytes
    QStringList readLines() const;       // File.readLines

    // --- write -----------------------------------------------------------
    qint64 writeText(const QString &text) const;          // File.writeText
    qint64 writeBytes(const QByteArray &payload) const;   // File.writeBytes
    qint64 appendText(const QString &text) const;         // File.appendText

    // --- move / copy / delete -------------------------------------------
    File copyTo(const QString &target) const;   // File.copyTo
    bool moveTo(const QString &target);         // File.moveTo (mutates path)
    bool remove() const;                        // File.delete (delete is a kw)
    bool zeroOut() const;                       // File.zeroOut
    bool deleteSecure() const;                  // File.deleteSecure

    // --- hashing ---------------------------------------------------------
    QString md5Hex() const;      // File.md5Hex
    QString sha1Hex() const;     // File.sha1Hex
    QString sha256Hex() const;   // File.sha256Hex
    QString base64Encode() const;// File.base64Encode

    // --- static gateway (File.ensureParent / File.copy2 / File.copytree) -
    static QString ensureParent(const QString &path); // mkpath(parent), returns path
    static bool copy2(const QString &src, const QString &dst);     // File.copy2
    static bool copytree(const QString &src, const QString &dst);  // File.copytree

private:
    QString m_path;
};

// Port of Files.py — a chainable collection of File with batch operations.
class Files {
public:
    Files() = default;
    explicit Files(const QVector<File> &files) : m_files(files) {}

    // --- alternate constructors -----------------------------------------
    static Files glob(const QString &root, const QString &pattern);  // Files.glob
    static Files fromDir(const QString &dir, bool recursive = false,
                         const QString &pattern = QStringLiteral("*")); // Files.fromDir

    // --- collection interface -------------------------------------------
    int size() const { return m_files.size(); }
    bool isEmpty() const { return m_files.isEmpty(); }
    const File &at(int i) const { return m_files.at(i); }
    QVector<File> toList() const { return m_files; }
    QStringList toPaths() const;
    Files &append(const File &f) { m_files.append(f); return *this; }
    Files &append(const QString &p) { m_files.append(File(p)); return *this; }

    // --- filtering / mapping --------------------------------------------
    Files filter(const std::function<bool(const File &)> &pred) const; // Files.filter
    Files existing() const;                                            // Files.existing
    Files missing() const;                                             // Files.missing
    Files withSuffix(const QStringList &suffixes) const;               // Files.withSuffix

    // --- aggregate stats -------------------------------------------------
    qint64 totalSize() const;    // Files.totalSize
    bool allExist() const;       // Files.allExist
    bool anyExist() const;       // Files.anyExist

    // --- batch operations ------------------------------------------------
    int deleteAll() const;                       // Files.deleteAll
    int copyAllTo(const QString &dir) const;     // Files.copyAllTo
    int moveAllTo(const QString &dir);           // Files.moveAllTo
    int touchAll();                              // Files.touchAll

    // --- archive ---------------------------------------------------------
    bool zip(const QString &dest, bool flatten = true,
             const QString &root = QString()) const; // Files.zip
    // bool tar(...) — TODO: port from Files.py:tar (needs libarchive/tar shell)
    // bool rar(...) — TODO: port from Files.py:rar (Windows WinRAR only)

    // --- checksum manifest ----------------------------------------------
    QVector<QPair<QString, QString>> md5Manifest() const;  // Files.md5Manifest
    QVector<QPair<QString, QString>> sha1Manifest() const; // Files.sha1Manifest

private:
    QVector<File> m_files;
};

} // namespace fs
} // namespace prompt
