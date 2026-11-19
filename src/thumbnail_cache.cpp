// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono Viewer, a picture viewer.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#include "thumbnail_cache.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QImageWriter>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUuid>

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// thumbnail_cache.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

// The mark that says a folder is ours (9.7.6), left in every folder this
// class makes.
constexpr auto kOurMark = "chrono-viewer-thumbnails";

// The record of which entry was used when (9.7.2.1): one line to a use, the
// entry's name and the moment, added to as entries are used and written
// again whole when the cache is trimmed.
constexpr auto kTheRecord = "cv-used.log";

// A thumbnail is no larger than this on disk; anything larger is no entry of
// ours and is not read (14.3).
constexpr qint64 kLargestEntry = 16 * 1024 * 1024;

// Trimmed to four fifths of the size, so that it is not trimmed again at the
// very next start (9.7.2).
constexpr qint64 kKeepFourParts = 4;
constexpr qint64 kOfFive = 5;

const QRegularExpression &theShapeOfOurNames()
{
    // A thumbnail, and one still being written: the second is made whole
    // beside the first and then put in its place (9.7.4).
    static const QRegularExpression shape(
        QStringLiteral("^cv-[0-9a-f]{40}-[0-9]{1,5}\\.thumb(\\.part-[0-9a-f]{32})?$"));
    return shape;
}

bool isAThumbnail(const QString &name)
{
    return name.endsWith(QLatin1String(".thumb")) && theShapeOfOurNames().match(name).hasMatch();
}

} // namespace

QString ThumbnailCache::theUsualFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/thumbnails");
}

ThumbnailCache::ThumbnailCache(const QString &folder)
    : m_folder(QDir::cleanPath(folder))
{
}

ThumbnailCache::~ThumbnailCache()
{
    writeTheUses();
}

QString ThumbnailCache::folder() const
{
    return m_folder;
}

QString ThumbnailCache::theNameFor(const QString &path,
                                   qint64 fileSize,
                                   const QDateTime &changed,
                                   int realEdge)
{
    QCryptographicHash hash(QCryptographicHash::Sha1);
    hash.addData(path.toUtf8());
    hash.addData(QByteArrayView("\n"));
    hash.addData(QByteArray::number(fileSize));
    hash.addData(QByteArrayView("\n"));
    hash.addData(QByteArray::number(changed.isValid() ? changed.toMSecsSinceEpoch() : 0));
    return QStringLiteral("cv-%1-%2.thumb")
        .arg(QString::fromLatin1(hash.result().toHex()))
        .arg(qBound(1, realEdge, 99999));
}

bool ThumbnailCache::isOneOfOurs(const QString &fileName)
{
    return fileName == QLatin1String(kTheRecord) || theShapeOfOurNames().match(fileName).hasMatch();
}

QString ThumbnailCache::thePathOf(const QString &name) const
{
    return m_folder + QLatin1Char('/') + name;
}

bool ThumbnailCache::theFolderIsOurs() const
{
    // **Never through a link** (9.7.6): a folder that is a link may lead
    // anywhere at all.
    const QFileInfo folder(m_folder);
    if (!folder.exists() || !folder.isDir() || folder.isSymLink())
        return false;
    const QFileInfo mark(thePathOf(QLatin1String(kOurMark)));
    return mark.isFile() && !mark.isSymLink();
}

bool ThumbnailCache::makeTheFolderIfNeeded()
{
    if (theFolderIsOurs())
        return true;

    std::lock_guard<std::mutex> oneAtATime(m_making);
    if (theFolderIsOurs())
        return true; // another thread made it meanwhile

    // A folder that is there and is not ours is left alone: nothing is
    // written into it and nothing is ever deleted from it (9.7.6). **One
    // that holds nothing at all is taken**, so that a program stopped
    // between making the folder and marking it does not leave the cache
    // dead for good.
    const QFileInfo folder(m_folder);
    if (folder.exists()) {
        if (!folder.isDir() || folder.isSymLink())
            return false;
        if (!QDir(m_folder).isEmpty(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System))
            return false;
    } else if (!QDir().mkpath(m_folder)) {
        return false;
    }

    QFile mark(thePathOf(QLatin1String(kOurMark)));
    if (!mark.open(QIODevice::WriteOnly))
        return false;
    mark.write("The thumbnails Chrono Viewer keeps. Everything here may be deleted.\n");
    return mark.error() == QFileDevice::NoError;
}

QImage ThumbnailCache::read(const QString &path,
                            qint64 fileSize,
                            const QDateTime &changed,
                            int realEdge)
{
    if (!theFolderIsOurs())
        return {};

    const QString name = theNameFor(path, fileSize, changed, realEdge);
    const QString whole = thePathOf(name);
    const QFileInfo entry(whole);
    if (!entry.exists())
        return {};

    // **Only a plain file of ours, and a small one** (9.7.6, 14.3): anything
    // else standing under our name is damaged and goes.
    QImage image;
    if (entry.isFile() && !entry.isSymLink() && entry.size() <= kLargestEntry) {
        QImageReader reader(whole);
        const QSize size = reader.size();
        if (size.isValid() && size.width() <= realEdge && size.height() <= realEdge)
            image = reader.read();
    }

    if (image.isNull()) {
        // **Damaged or unreadable: thrown away and made again** (9.7.3).
        if (!entry.isSymLink() && !entry.isDir())
            QFile::remove(whole);
        return {};
    }

    std::lock_guard<std::mutex> hold(m_lock);
    m_usesNotWritten.insert(name, QDateTime::currentMSecsSinceEpoch());
    return image;
}

bool ThumbnailCache::has(const QString &path, qint64 fileSize, const QDateTime &changed, int realEdge) const
{
    if (!theFolderIsOurs())
        return false;
    const QFileInfo entry(thePathOf(theNameFor(path, fileSize, changed, realEdge)));
    return entry.isFile() && !entry.isSymLink();
}

bool ThumbnailCache::write(const QString &path,
                           qint64 fileSize,
                           const QDateTime &changed,
                           int realEdge,
                           const QImage &thumbnail)
{
    if (thumbnail.isNull() || !makeTheFolderIfNeeded())
        return false;

    // A picture with nothing see-through in it is kept as a JPEG, which is a
    // tenth of the size; one with transparency keeps it, as a PNG. The
    // reader tells them apart by what is in the file, not by its name.
    QByteArray bytes;
    {
        QBuffer buffer(&bytes);
        buffer.open(QIODevice::WriteOnly);
        const bool seeThrough = thumbnail.hasAlphaChannel();
        QImageWriter writer(&buffer, seeThrough ? QByteArray("png") : QByteArray("jpeg"));
        if (!seeThrough)
            writer.setQuality(88);
        if (!writer.write(seeThrough ? thumbnail : thumbnail.convertToFormat(QImage::Format_RGB32)))
            return false;
    }

    // **Made whole beside the entry, then put in its place in one move**
    // (9.7.4): several threads, and two starts at once, may write the same
    // entry, and nothing must ever read half of one.
    const QString name = theNameFor(path, fileSize, changed, realEdge);
    const QString whole = thePathOf(name);
    const QString beside = whole + QStringLiteral(".part-")
                           + QUuid::createUuid().toString(QUuid::Id128);
    {
        QFile part(beside);
        if (!part.open(QIODevice::WriteOnly))
            return false;
        if (part.write(bytes) != bytes.size()) {
            part.close();
            QFile::remove(beside);
            return false;
        }
        part.close();
        if (part.error() != QFileDevice::NoError) {
            QFile::remove(beside);
            return false;
        }
    }

    // Another thread may have put the same entry in place meanwhile; then
    // that one stands and this one goes.
    if (!QFile::rename(beside, whole)) {
        QFile::remove(beside);
        return QFileInfo::exists(whole);
    }

    std::lock_guard<std::mutex> hold(m_lock);
    m_usesNotWritten.insert(name, QDateTime::currentMSecsSinceEpoch());
    return true;
}

void ThumbnailCache::writeTheUses()
{
    QHash<QString, qint64> uses;
    {
        std::lock_guard<std::mutex> hold(m_lock);
        uses.swap(m_usesNotWritten);
    }
    if (uses.isEmpty() || !theFolderIsOurs())
        return;

    const QString whole = thePathOf(QLatin1String(kTheRecord));
    if (QFileInfo(whole).isSymLink())
        return;

    QByteArray lines;
    for (auto one = uses.constBegin(); one != uses.constEnd(); ++one)
        lines += one.key().toLatin1() + '\t' + QByteArray::number(one.value()) + '\n';

    QFile record(whole);
    if (record.open(QIODevice::Append))
        record.write(lines);
}

QHash<QString, qint64> ThumbnailCache::theRecordOfUse() const
{
    QHash<QString, qint64> record;
    const QString whole = thePathOf(QLatin1String(kTheRecord));
    QFile file(whole);
    if (QFileInfo(whole).isSymLink() || !file.open(QIODevice::ReadOnly))
        return record;

    while (!file.atEnd()) {
        const QByteArray line = file.readLine(256).trimmed();
        const int tab = line.indexOf('\t');
        if (tab <= 0)
            continue;
        const QString name = QString::fromLatin1(line.left(tab));
        bool itIsANumber = false;
        const qint64 when = line.mid(tab + 1).toLongLong(&itIsANumber);
        if (!itIsANumber || !isAThumbnail(name))
            continue;
        if (when > record.value(name, -1))
            record.insert(name, when);
    }
    return record;
}

void ThumbnailCache::writeTheRecordAgain(const QHash<QString, qint64> &record)
{
    QByteArray lines;
    for (auto one = record.constBegin(); one != record.constEnd(); ++one)
        lines += one.key().toLatin1() + '\t' + QByteArray::number(one.value()) + '\n';

    const QString whole = thePathOf(QLatin1String(kTheRecord));
    const QString beside = whole + QStringLiteral(".new");
    QFile file(beside);
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.write(lines);
    file.close();
    QFile::remove(whole);
    if (!QFile::rename(beside, whole))
        QFile::remove(beside);
}

ThumbnailCache::Measured ThumbnailCache::measure() const
{
    Measured measured;
    const QFileInfo folder(m_folder);
    measured.there = folder.exists();
    measured.ours = theFolderIsOurs();
    if (!measured.ours)
        return measured;

    const QFileInfoList all = QDir(m_folder).entryInfoList(QDir::Files | QDir::Hidden | QDir::System);
    for (const QFileInfo &one : all) {
        if (one.isSymLink() || !isAThumbnail(one.fileName()))
            continue;
        measured.bytes += one.size();
        ++measured.entries;
    }
    return measured;
}

ThumbnailCache::Trimmed ThumbnailCache::trimTo(qint64 mostBytes)
{
    writeTheUses();

    if (!QFileInfo::exists(m_folder))
        return Trimmed::NothingToDo; // nothing kept yet, which is no fault
    if (!theFolderIsOurs())
        return Trimmed::NotOurs;

    struct Entry
    {
        QString name;
        qint64 bytes = 0;
        qint64 used = 0;
    };

    const QHash<QString, qint64> record = theRecordOfUse();
    QList<Entry> entries;
    qint64 total = 0;
    const qint64 anHourAgo = QDateTime::currentMSecsSinceEpoch() - 60 * 60 * 1000;
    const QFileInfoList all = QDir(m_folder).entryInfoList(QDir::Files | QDir::Hidden | QDir::System);
    for (const QFileInfo &one : all) {
        if (one.isSymLink())
            continue;
        const QString name = one.fileName();
        if (!theShapeOfOurNames().match(name).hasMatch())
            continue;

        // A thumbnail left half written by a program that stopped: ours,
        // and of no use to anybody.
        if (!isAThumbnail(name)) {
            if (one.lastModified().toMSecsSinceEpoch() < anHourAgo)
                QFile::remove(one.absoluteFilePath());
            continue;
        }

        // **An entry the record does not know counts as the oldest of all**
        // (9.7.2.1): the time the machine keeps on the file is not believed.
        entries.append({name, one.size(), record.value(name, 0)});
        total += one.size();
    }

    QHash<QString, qint64> stillThere;
    if (total > mostBytes) {
        std::sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
            if (a.used != b.used)
                return a.used < b.used;
            return a.name < b.name;
        });

        const qint64 underThis = mostBytes / kOfFive * kKeepFourParts;
        for (const Entry &one : std::as_const(entries)) {
            if (total >= underThis && QFile::remove(thePathOf(one.name))) {
                total -= one.bytes;
                continue;
            }
            stillThere.insert(one.name, one.used);
        }
        writeTheRecordAgain(stillThere);
        return Trimmed::Trimmed;
    }

    // Nothing to trim; the record is still written again without the lines
    // of entries that are gone, so that it does not grow for ever.
    for (const Entry &one : std::as_const(entries)) {
        if (record.contains(one.name))
            stillThere.insert(one.name, one.used);
    }
    writeTheRecordAgain(stillThere);
    return Trimmed::NothingToDo;
}

ThumbnailCache::Emptied ThumbnailCache::empty(qint64 *bytesFreed)
{
    {
        std::lock_guard<std::mutex> hold(m_lock);
        m_usesNotWritten.clear();
    }
    if (bytesFreed != nullptr)
        *bytesFreed = 0;

    if (!QFileInfo::exists(m_folder))
        return Emptied::NotThere;
    if (!theFolderIsOurs())
        return Emptied::NotOurs;

    // **Our own files, by their own shape of name, and nothing else**
    // (9.7.6): not a folder, not a link, not a file somebody else put here.
    const QFileInfoList all = QDir(m_folder).entryInfoList(QDir::Files | QDir::Hidden | QDir::System);
    for (const QFileInfo &one : all) {
        if (one.isSymLink() || !isOneOfOurs(one.fileName()))
            continue;
        const qint64 size = one.size();
        if (QFile::remove(one.absoluteFilePath()) && bytesFreed != nullptr && isAThumbnail(one.fileName()))
            *bytesFreed += size;
    }
    return Emptied::Emptied;
}

int theRealEdgeFor(int edgeAtOneHundred, int programScalePercent, qreal devicePixelRatio)
{
    const qreal ratio = devicePixelRatio > 0 ? devicePixelRatio : 1.0;
    const qreal real = edgeAtOneHundred * (programScalePercent / 100.0) * ratio;
    const int wanted = qMax(1, int(std::ceil(real - 1e-6)));
    constexpr int kStep = 32;
    return (wanted + kStep - 1) / kStep * kStep;
}
