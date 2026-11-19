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

#include "picture_details.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QStringList>

#include <cmath>

// --- Version ------------------------------------------------------------
// picture_details.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

// **How far any walk through a file may go** before it gives up: a file
// made to send a reader round in circles, or simply damaged, ends the walk
// rather than the program (chapter 14).
constexpr int kMostSteps = 10000;
constexpr int kMostEntriesInADirectory = 1000;
constexpr int kLongestText = 256;

// The tags of the details, as the EXIF standard numbers them.
constexpr quint16 kTagMake = 0x010F;
constexpr quint16 kTagModel = 0x0110;
constexpr quint16 kTagExifDirectory = 0x8769;
constexpr quint16 kTagGpsDirectory = 0x8825;
constexpr quint16 kTagExposure = 0x829A;
constexpr quint16 kTagFNumber = 0x829D;
constexpr quint16 kTagIso = 0x8827;
constexpr quint16 kTagSensitivity = 0x8833;
constexpr quint16 kTagTaken = 0x9003;
constexpr quint16 kTagFocalLength = 0x920A;
constexpr quint16 kTagLens = 0xA434;
constexpr quint16 kTagLatitudeSide = 0x0001;
constexpr quint16 kTagLatitude = 0x0002;
constexpr quint16 kTagLongitudeSide = 0x0003;
constexpr quint16 kTagLongitude = 0x0004;

// **A part of the file, and nothing outside it.** Every read says where in
// the part it reads and how much, and a read that would go past either end
// of the part is refused before the disk is touched.
class APart
{
public:
    APart(QIODevice *device, qint64 start, qint64 size)
        : m_device(device)
        , m_start(start)
        , m_size(size)
    {
    }

    qint64 size() const { return m_size; }

    bool read(qint64 at, qint64 howMuch, char *into) const
    {
        if (at < 0 || howMuch < 0 || at > m_size || howMuch > m_size - at)
            return false;
        if (!m_device->seek(m_start + at))
            return false;
        return m_device->read(into, howMuch) == howMuch;
    }

    QByteArray bytes(qint64 at, qint64 howMuch) const
    {
        if (howMuch < 0 || howMuch > 64)
            return QByteArray();
        QByteArray read(int(howMuch), Qt::Uninitialized);
        if (!this->read(at, howMuch, read.data()))
            return QByteArray();
        return read;
    }

    // Numbers in the order of bytes the format uses.
    bool big16(qint64 at, quint16 *number) const
    {
        uchar two[2];
        if (!read(at, 2, reinterpret_cast<char *>(two)))
            return false;
        *number = quint16((two[0] << 8) | two[1]);
        return true;
    }

    bool big32(qint64 at, quint32 *number) const
    {
        uchar four[4];
        if (!read(at, 4, reinterpret_cast<char *>(four)))
            return false;
        *number = (quint32(four[0]) << 24) | (quint32(four[1]) << 16) | (quint32(four[2]) << 8) | four[3];
        return true;
    }

    bool big64(qint64 at, quint64 *number) const
    {
        quint32 high = 0;
        quint32 low = 0;
        if (!big32(at, &high) || !big32(at + 4, &low))
            return false;
        *number = (quint64(high) << 32) | low;
        return true;
    }

    bool little32(qint64 at, quint32 *number) const
    {
        uchar four[4];
        if (!read(at, 4, reinterpret_cast<char *>(four)))
            return false;
        *number = (quint32(four[3]) << 24) | (quint32(four[2]) << 16) | (quint32(four[1]) << 8) | four[0];
        return true;
    }

    // A part of this part, which is refused if it does not lie inside it.
    bool inner(qint64 at, qint64 size, APart *part) const
    {
        if (at < 0 || size < 0 || at > m_size || size > m_size - at)
            return false;
        *part = APart(m_device, m_start + at, size);
        return true;
    }

private:
    QIODevice *m_device;
    qint64 m_start;
    qint64 m_size;
};

// --- The EXIF block itself: a small TIFF ------------------------------------

class TheBlock
{
public:
    explicit TheBlock(const APart &part)
        : m_part(part)
    {
    }

    bool read(PictureDetails *details)
    {
        const QByteArray order = m_part.bytes(0, 2);
        if (order == "II")
            m_little = true;
        else if (order == "MM")
            m_little = false;
        else
            return false;
        quint16 magic = 0;
        quint32 first = 0;
        if (!number16(2, &magic) || magic != 42 || !number32(4, &first))
            return false;

        quint32 exifAt = 0;
        quint32 gpsAt = 0;
        walk(first, [&](quint16 tag, qint64 entry) {
            switch (tag) {
            case kTagMake:
                details->make = text(entry);
                break;
            case kTagModel:
                details->model = text(entry);
                break;
            case kTagExifDirectory:
                wholeNumber(entry, &exifAt);
                break;
            case kTagGpsDirectory:
                wholeNumber(entry, &gpsAt);
                break;
            default:
                break;
            }
        });

        // **Each directory is followed once, and only from the first one**:
        // a directory that points back at another can never send the walk
        // round again.
        if (exifAt != 0) {
            quint32 sensitivity = 0;
            walk(exifAt, [&](quint16 tag, qint64 entry) {
                double value = 0.0;
                quint32 whole = 0;
                switch (tag) {
                case kTagExposure:
                    if (fraction(entry, 0, &value) && value > 0.0 && value <= 3600.0)
                        details->exposure = value;
                    break;
                case kTagFNumber:
                    if (fraction(entry, 0, &value) && value >= 0.5 && value <= 128.0)
                        details->fNumber = value;
                    break;
                case kTagIso:
                    if (wholeNumber(entry, &whole) && whole >= 1 && whole <= 10000000)
                        details->iso = int(whole);
                    break;
                case kTagSensitivity:
                    if (wholeNumber(entry, &whole) && whole >= 1 && whole <= 10000000)
                        sensitivity = whole;
                    break;
                case kTagTaken:
                    details->taken = aDateOrNothing(text(entry));
                    break;
                case kTagFocalLength:
                    if (fraction(entry, 0, &value) && value > 0.0 && value <= 10000.0)
                        details->focalLength = value;
                    break;
                case kTagLens:
                    details->lens = text(entry);
                    break;
                default:
                    break;
                }
            });
            if (details->iso == 0 && sensitivity != 0)
                details->iso = int(sensitivity);
        }

        if (gpsAt != 0) {
            QString latitudeSide;
            QString longitudeSide;
            double latitude = -1.0;
            double longitude = -1.0;
            walk(gpsAt, [&](quint16 tag, qint64 entry) {
                switch (tag) {
                case kTagLatitudeSide:
                    latitudeSide = text(entry);
                    break;
                case kTagLatitude:
                    latitude = degrees(entry);
                    break;
                case kTagLongitudeSide:
                    longitudeSide = text(entry);
                    break;
                case kTagLongitude:
                    longitude = degrees(entry);
                    break;
                default:
                    break;
                }
            });
            const bool sidesKnown = (latitudeSide == QLatin1String("N") || latitudeSide == QLatin1String("S"))
                                    && (longitudeSide == QLatin1String("E") || longitudeSide == QLatin1String("W"));
            if (sidesKnown && latitude >= 0.0 && latitude <= 90.0 && longitude >= 0.0 && longitude <= 180.0
                && !(latitude == 0.0 && longitude == 0.0)) {
                details->hasLocation = true;
                details->latitude = latitudeSide == QLatin1String("S") ? -latitude : latitude;
                details->longitude = longitudeSide == QLatin1String("W") ? -longitude : longitude;
            }
        }
        return true;
    }

private:
    bool number16(qint64 at, quint16 *number) const
    {
        uchar two[2];
        if (!m_part.read(at, 2, reinterpret_cast<char *>(two)))
            return false;
        *number = m_little ? quint16(two[0] | (two[1] << 8)) : quint16((two[0] << 8) | two[1]);
        return true;
    }

    bool number32(qint64 at, quint32 *number) const
    {
        uchar four[4];
        if (!m_part.read(at, 4, reinterpret_cast<char *>(four)))
            return false;
        *number = m_little ? (quint32(four[3]) << 24) | (quint32(four[2]) << 16) | (quint32(four[1]) << 8) | four[0]
                           : (quint32(four[0]) << 24) | (quint32(four[1]) << 16) | (quint32(four[2]) << 8) | four[3];
        return true;
    }

    template<typename Each>
    void walk(quint32 directory, Each each) const
    {
        quint16 howMany = 0;
        if (!number16(directory, &howMany))
            return;
        const int entries = qMin<int>(howMany, kMostEntriesInADirectory);
        for (int one = 0; one < entries; ++one) {
            const qint64 entry = qint64(directory) + 2 + 12 * qint64(one);
            quint16 tag = 0;
            if (!number16(entry, &tag))
                return;
            each(tag, entry);
        }
    }

    static qint64 sizeOfType(quint16 type)
    {
        switch (type) {
        case 1: case 2: case 6: case 7:
            return 1;
        case 3: case 8:
            return 2;
        case 4: case 9:
            return 4;
        case 5: case 10:
            return 8;
        default:
            return 0;
        }
    }

    // Where the value of an entry stands, and its type and count: inside the
    // entry when it fits in four bytes, elsewhere in the block when not.
    bool whereTheValueIs(qint64 entry, quint16 *type, quint32 *count, qint64 *at) const
    {
        if (!number16(entry + 2, type) || !number32(entry + 4, count))
            return false;
        const qint64 size = sizeOfType(*type);
        if (size == 0 || *count == 0 || *count > 0x00FFFFFF)
            return false;
        if (size * qint64(*count) <= 4) {
            *at = entry + 8;
            return true;
        }
        quint32 offset = 0;
        if (!number32(entry + 8, &offset))
            return false;
        *at = offset;
        return true;
    }

    QString text(qint64 entry) const
    {
        quint16 type = 0;
        quint32 count = 0;
        qint64 at = 0;
        if (!whereTheValueIs(entry, &type, &count, &at) || (type != 2 && type != 7 && type != 1))
            return QString();
        const qint64 howMuch = qMin<qint64>(count, kLongestText);
        QByteArray read(int(howMuch), Qt::Uninitialized);
        if (!m_part.read(at, howMuch, read.data()))
            return QString();
        const int end = read.indexOf('\0');
        if (end >= 0)
            read.truncate(end);
        QString words = QString::fromUtf8(read);

        // **Plain text and nothing else** (14.10): a character that moves
        // the cursor, or is no character at all, is not shown.
        for (QChar &one : words) {
            if (one.category() == QChar::Other_Control || one.category() == QChar::Other_Format)
                one = QLatin1Char(' ');
        }
        return words.simplified();
    }

    bool wholeNumber(qint64 entry, quint32 *number) const
    {
        quint16 type = 0;
        quint32 count = 0;
        qint64 at = 0;
        if (!whereTheValueIs(entry, &type, &count, &at))
            return false;
        if (type == 3) {
            quint16 small = 0;
            if (!number16(at, &small))
                return false;
            *number = small;
            return true;
        }
        if (type == 4)
            return number32(at, number);
        return false;
    }

    bool fraction(qint64 entry, int which, double *value) const
    {
        quint16 type = 0;
        quint32 count = 0;
        qint64 at = 0;
        if (!whereTheValueIs(entry, &type, &count, &at) || (type != 5 && type != 10) || quint32(which) >= count)
            return false;
        quint32 above = 0;
        quint32 below = 0;
        if (!number32(at + 8 * qint64(which), &above) || !number32(at + 8 * qint64(which) + 4, &below) || below == 0)
            return false;
        *value = type == 10 ? double(qint32(above)) / double(qint32(below)) : double(above) / double(below);
        return std::isfinite(*value);
    }

    // Degrees, minutes and seconds, as three fractions: -1 for anything that
    // is not a place on the earth.
    double degrees(qint64 entry) const
    {
        double whole = 0.0;
        double minutes = 0.0;
        double seconds = 0.0;
        if (!fraction(entry, 0, &whole) || !fraction(entry, 1, &minutes) || !fraction(entry, 2, &seconds))
            return -1.0;
        if (whole < 0.0 || minutes < 0.0 || minutes >= 60.0 || seconds < 0.0 || seconds >= 60.0)
            return -1.0;
        return whole + minutes / 60.0 + seconds / 3600.0;
    }

    // `YYYY:MM:DD HH:MM:SS`, or nothing: a date of another shape is not one
    // this program would show right.
    static QString aDateOrNothing(const QString &written)
    {
        if (written.size() < 16)
            return QString();
        static const QString shape = QStringLiteral("dddd:dd:dd dd:dd");
        for (int at = 0; at < shape.size(); ++at) {
            if (shape.at(at) == QLatin1Char('d') ? !written.at(at).isDigit() : written.at(at) != shape.at(at))
                return QString();
        }
        if (written.startsWith(QLatin1String("0000")))
            return QString();
        return written.left(19);
    }

    APart m_part;
    bool m_little = true;
};

bool readTheBlockIn(const APart &part, PictureDetails *details)
{
    // Some files put the six bytes of a JPEG's header before the block.
    APart block = part;
    if (part.bytes(0, 6) == QByteArray("Exif\0\0", 6) && !part.inner(6, part.size() - 6, &block))
        return false;
    return TheBlock(block).read(details);
}

// --- Where each kind of file keeps the block ------------------------------

bool inAJpeg(const APart &file, PictureDetails *details)
{
    qint64 at = 2;
    for (int step = 0; step < kMostSteps; ++step) {
        const QByteArray marker = file.bytes(at, 2);
        if (marker.size() != 2 || uchar(marker.at(0)) != 0xFF)
            return false;
        const uchar kind = uchar(marker.at(1));
        if (kind == 0xFF) { // a byte that only fills
            ++at;
            continue;
        }
        if (kind == 0xD9 || kind == 0xDA) // the end, or the picture itself
            return false;
        if (kind == 0x01 || (kind >= 0xD0 && kind <= 0xD7)) {
            at += 2;
            continue;
        }
        quint16 length = 0;
        if (!file.big16(at + 2, &length) || length < 2)
            return false;
        if (kind == 0xE1 && length >= 8 && file.bytes(at + 4, 6) == QByteArray("Exif\0\0", 6)) {
            APart block(nullptr, 0, 0);
            if (file.inner(at + 10, length - 8, &block))
                return TheBlock(block).read(details);
        }
        at += 2 + qint64(length);
    }
    return false;
}

bool inAPng(const APart &file, PictureDetails *details)
{
    qint64 at = 8;
    for (int step = 0; step < kMostSteps; ++step) {
        quint32 length = 0;
        if (!file.big32(at, &length) || length > 0x7FFFFFFF)
            return false;
        const QByteArray kind = file.bytes(at + 4, 4);
        if (kind == "eXIf") {
            APart block(nullptr, 0, 0);
            return file.inner(at + 8, length, &block) && readTheBlockIn(block, details);
        }
        if (kind == "IEND" || kind.size() != 4)
            return false;
        at += 12 + qint64(length);
    }
    return false;
}

bool inAWebP(const APart &file, PictureDetails *details)
{
    qint64 at = 12;
    for (int step = 0; step < kMostSteps; ++step) {
        const QByteArray kind = file.bytes(at, 4);
        quint32 length = 0;
        if (kind.size() != 4 || !file.little32(at + 4, &length))
            return false;
        if (kind == "EXIF") {
            APart block(nullptr, 0, 0);
            return file.inner(at + 8, length, &block) && readTheBlockIn(block, details);
        }
        at += 8 + qint64(length) + (length & 1);
    }
    return false;
}

// **A box of HEIC**: its kind, where its content starts and how big that is.
struct ABox
{
    QByteArray kind;
    qint64 content = 0;
    qint64 size = 0;
    qint64 next = 0;
};

bool theBoxAt(const APart &part, qint64 at, qint64 end, ABox *box)
{
    quint32 size = 0;
    if (!part.big32(at, &size))
        return false;
    box->kind = part.bytes(at + 4, 4);
    if (box->kind.size() != 4)
        return false;
    qint64 header = 8;
    qint64 whole = size;
    if (size == 1) {
        quint64 large = 0;
        if (!part.big64(at + 8, &large) || large > quint64(end - at))
            return false;
        header = 16;
        whole = qint64(large);
    } else if (size == 0) {
        whole = end - at;
    }
    if (whole < header || whole > end - at)
        return false;
    box->content = at + header;
    box->size = whole - header;
    box->next = at + whole;
    return true;
}

bool theBoxWithin(const APart &part, qint64 from, qint64 end, const char *kind, ABox *found)
{
    qint64 at = from;
    for (int step = 0; step < kMostSteps && at < end; ++step) {
        ABox box;
        if (!theBoxAt(part, at, end, &box))
            return false;
        if (box.kind == kind) {
            *found = box;
            return true;
        }
        at = box.next;
    }
    return false;
}

// A number of 0, 4 or 8 bytes, as the location box writes its sizes.
bool aNumberOfSize(const APart &part, qint64 *at, int size, quint64 *number)
{
    if (size == 0) {
        *number = 0;
        return true;
    }
    if (size == 4) {
        quint32 four = 0;
        if (!part.big32(*at, &four))
            return false;
        *number = four;
        *at += 4;
        return true;
    }
    if (size == 8) {
        if (!part.big64(*at, number))
            return false;
        *at += 8;
        return true;
    }
    return false;
}

bool inAHeic(const APart &file, PictureDetails *details)
{
    ABox meta;
    if (!theBoxWithin(file, 0, file.size(), "meta", &meta) || meta.size < 4)
        return false;
    const qint64 metaStart = meta.content + 4; // a full box: version and flags first
    const qint64 metaEnd = meta.content + meta.size;

    // **Which item is the EXIF block**, from the list of items.
    ABox list;
    if (!theBoxWithin(file, metaStart, metaEnd, "iinf", &list) || list.size < 6)
        return false;
    const QByteArray listVersion = file.bytes(list.content, 1);
    if (listVersion.size() != 1)
        return false;
    qint64 at = list.content + 4;
    quint64 items = 0;
    if (listVersion.at(0) == 0) {
        quint16 few = 0;
        if (!file.big16(at, &few))
            return false;
        items = few;
        at += 2;
    } else {
        quint32 many = 0;
        if (!file.big32(at, &many))
            return false;
        items = many;
        at += 4;
    }
    const qint64 listEnd = list.content + list.size;
    quint32 theBlockItem = 0;
    bool itWasFound = false;
    for (quint64 one = 0; one < items && one < quint64(kMostSteps) && at < listEnd; ++one) {
        ABox entry;
        if (!theBoxAt(file, at, listEnd, &entry))
            return false;
        at = entry.next;
        if (entry.kind != "infe" || entry.size < 4)
            continue;
        const QByteArray version = file.bytes(entry.content, 1);
        if (version.size() != 1 || version.at(0) < 2)
            continue;
        qint64 field = entry.content + 4;
        quint32 id = 0;
        if (version.at(0) == 2) {
            quint16 small = 0;
            if (!file.big16(field, &small))
                continue;
            id = small;
            field += 2;
        } else {
            if (!file.big32(field, &id))
                continue;
            field += 4;
        }
        field += 2; // its protection
        if (file.bytes(field, 4) == "Exif") {
            theBlockItem = id;
            itWasFound = true;
            break;
        }
    }
    if (!itWasFound)
        return false;

    // **Where that item lies in the file**, from the location box.
    ABox where;
    if (!theBoxWithin(file, metaStart, metaEnd, "iloc", &where) || where.size < 8)
        return false;
    const QByteArray head = file.bytes(where.content, 6);
    if (head.size() != 6)
        return false;
    const int version = uchar(head.at(0));
    if (version > 2)
        return false;
    const int offsetSize = uchar(head.at(4)) >> 4;
    const int lengthSize = uchar(head.at(4)) & 0x0F;
    const int baseSize = uchar(head.at(5)) >> 4;
    const int indexSize = (version == 1 || version == 2) ? (uchar(head.at(5)) & 0x0F) : 0;
    at = where.content + 6;
    quint32 count = 0;
    if (version < 2) {
        quint16 few = 0;
        if (!file.big16(at, &few))
            return false;
        count = few;
        at += 2;
    } else {
        if (!file.big32(at, &count))
            return false;
        at += 4;
    }
    for (quint32 one = 0; one < count && one < quint32(kMostSteps); ++one) {
        quint32 id = 0;
        if (version < 2) {
            quint16 small = 0;
            if (!file.big16(at, &small))
                return false;
            id = small;
            at += 2;
        } else {
            if (!file.big32(at, &id))
                return false;
            at += 4;
        }
        int method = 0;
        if (version == 1 || version == 2) {
            quint16 both = 0;
            if (!file.big16(at, &both))
                return false;
            method = both & 0x0F;
            at += 2;
        }
        at += 2; // which data reference
        quint64 base = 0;
        if (!aNumberOfSize(file, &at, baseSize, &base))
            return false;
        quint16 extents = 0;
        if (!file.big16(at, &extents))
            return false;
        at += 2;
        quint64 firstOffset = 0;
        quint64 firstLength = 0;
        for (quint16 extent = 0; extent < extents; ++extent) {
            quint64 index = 0;
            quint64 offset = 0;
            quint64 length = 0;
            if (!aNumberOfSize(file, &at, indexSize, &index) || !aNumberOfSize(file, &at, offsetSize, &offset)
                || !aNumberOfSize(file, &at, lengthSize, &length))
                return false;
            if (extent == 0) {
                firstOffset = offset;
                firstLength = length;
            }
        }
        if (id != theBlockItem)
            continue;
        if (method != 0 || extents == 0 || base > quint64(file.size()) || firstOffset > quint64(file.size()))
            return false;
        const qint64 start = qint64(base) + qint64(firstOffset);
        const qint64 length = firstLength == 0 ? file.size() - start : qint64(qMin<quint64>(firstLength, quint64(file.size())));
        APart item(nullptr, 0, 0);
        if (!file.inner(start, length, &item))
            return false;

        // The item begins with how far into it the block's own header lies.
        quint32 skip = 0;
        if (!item.big32(0, &skip) || skip > quint32(item.size()))
            return false;
        APart block(nullptr, 0, 0);
        return item.inner(4 + qint64(skip), item.size() - 4 - qint64(skip), &block) && readTheBlockIn(block, details);
    }
    return false;
}

PictureDetails readFrom(QIODevice *device, qint64 size)
{
    PictureDetails details;
    const APart file(device, 0, size);
    const QByteArray start = file.bytes(0, 12);
    if (start.size() < 12)
        return details;

    bool read = false;
    if (uchar(start.at(0)) == 0xFF && uchar(start.at(1)) == 0xD8)
        read = inAJpeg(file, &details);
    else if (start.startsWith(QByteArray("\x89PNG\r\n\x1a\n", 8)))
        read = inAPng(file, &details);
    else if (start.startsWith("RIFF") && start.mid(8, 4) == "WEBP")
        read = inAWebP(file, &details);
    else if (start.startsWith("II*") || start.startsWith(QByteArray("MM\0*", 4)))
        read = TheBlock(file).read(&details);
    else if (start.mid(4, 4) == "ftyp")
        read = inAHeic(file, &details);

    // Half of a damaged block is not shown as if it were the whole of it.
    if (!read)
        return PictureDetails();
    return details;
}

QString aNumberWritten(double number, int decimals)
{
    QString written = QString::number(number, 'f', decimals);
    if (written.contains(QLatin1Char('.'))) {
        while (written.endsWith(QLatin1Char('0')))
            written.chop(1);
        if (written.endsWith(QLatin1Char('.')))
            written.chop(1);
    }
    return written;
}

QString said(const char *words)
{
    return QCoreApplication::translate("PictureDetails", words);
}

} // namespace

bool PictureDetails::isEmpty() const
{
    return make.isEmpty() && model.isEmpty() && lens.isEmpty() && focalLength == 0.0 && fNumber == 0.0
           && exposure == 0.0 && iso == 0 && taken.isEmpty() && !hasLocation;
}

PictureDetails readThePictureDetails(const QString &path)
{
    // **Only a plain file** (14.8): a pipe or a device could be read for ever.
    const QFileInfo info(path);
    if (!info.isFile())
        return PictureDetails();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return PictureDetails();
    return readFrom(&file, file.size());
}

PictureDetails readThePictureDetailsIn(const QByteArray &file)
{
    QBuffer buffer;
    buffer.setData(file);
    if (!buffer.open(QIODevice::ReadOnly))
        return PictureDetails();
    return readFrom(&buffer, file.size());
}

QString theDetailsInOneLine(const PictureDetails &details)
{
    QStringList fields;

    // **The camera**: most makers write their name in the model as well, and
    // it is said once.
    const QString make = details.make.trimmed();
    const QString model = details.model.trimmed();
    const QString firstWordOfTheMake = make.section(QLatin1Char(' '), 0, 0);
    if (!model.isEmpty() && (make.isEmpty() || model.startsWith(firstWordOfTheMake, Qt::CaseInsensitive)))
        fields << model;
    else if (!model.isEmpty())
        fields << make + QLatin1Char(' ') + model;
    else if (!make.isEmpty())
        fields << make;

    if (!details.lens.trimmed().isEmpty())
        fields << details.lens.trimmed();
    if (details.focalLength > 0.0)
        fields << said("%1 mm").arg(aNumberWritten(details.focalLength, 1));
    if (details.fNumber > 0.0)
        fields << said("f/%1").arg(aNumberWritten(details.fNumber, 1));
    if (details.exposure > 0.0) {
        if (details.exposure >= 1.0)
            fields << said("%1 s").arg(aNumberWritten(details.exposure, 1));
        else
            fields << said("1/%1 s").arg(qMax(1, qRound(1.0 / details.exposure)));
    }
    if (details.iso > 0)
        fields << said("ISO %1").arg(details.iso);
    if (details.taken.size() >= 16) {
        // `2024:06:01 14:23:05` is written `2024-06-01 14:23`.
        QString when = details.taken.left(16);
        when[4] = QLatin1Char('-');
        when[7] = QLatin1Char('-');
        fields << when;
    }
    if (details.hasLocation) {
        const QString north = details.latitude >= 0.0 ? said("%1° N") : said("%1° S");
        const QString east = details.longitude >= 0.0 ? said("%1° E") : said("%1° W");
        fields << north.arg(QString::number(std::abs(details.latitude), 'f', 4)) + QStringLiteral(", ")
                      + east.arg(QString::number(std::abs(details.longitude), 'f', 4));
    }
    return fields.join(QStringLiteral(" · "));
}
