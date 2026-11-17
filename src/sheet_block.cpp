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

#include "sheet_block.h"

#include <QFile>
#include <QHash>

#include <cmath>
#include <cstring>
#include <memory>
#include <vector>
#include <zlib.h>

// --- Version ------------------------------------------------------------
// sheet_block.cpp 1.0.2

// --- Version history ----------------------------------------------------
// v1.0.2: The video, not the film
// v1.0.1: A click is compared as it stands, so a thumbnail's edge is where it looks (12.5.3)
// v1.0.0: Carried over from the owner's own code (12.5), renamed and relicensed

// This is the one file that reads the block, so it is the one file that may name the things inside it
// (OR-7). The names below are the names the block itself carries; nothing is found without them.

namespace
{

// the markers that hold the block together, and the shape of it
const QByteArray kBegin = QByteArrayLiteral("-VTXBGN-");
const QByteArray kLength = QByteArrayLiteral("-VTXLEN-");
const QByteArray kEnd = QByteArrayLiteral("-VTXEND-");

// A block of a real sheet is a few thousand bytes. Everything below is a cap on what a file may ask us to
// do, so a damaged or hostile picture costs nothing and can take no room it has not got (OR-4).
constexpr int kLargestBlock = 16 * 1024 * 1024;
constexpr int kMostPlaces = 1000000; // places in one row
constexpr int kMostThings = 1000000; // objects, lines of text and places in the whole stream
constexpr int kMostRanks = 32; // ranks of a row of rows
constexpr int kDeepest = 64; // records inside records: a real block nests a handful (OR-4)
constexpr int kMostDigits = 24; // the figures that say how long the block is

// the kinds of value the stream writes where it stands
constexpr int kBoolean = 1;
constexpr int kByte = 2;
constexpr int kDouble = 6;
constexpr int kInt16 = 7;
constexpr int kInt32 = 8;
constexpr int kInt64 = 9;
constexpr int kSingle = 11;
constexpr int kString = 18;

// the names the block carries (OR-7: here and in this file's test, nowhere else)
const QString kRootClassEnd = QStringLiteral("VTXBean");
const QString kVideoList = QStringLiteral("<collection>k__BackingField");
const QString kThumbnails = QStringLiteral("picturesSizes");
const QString kItems = QStringLiteral("_items");
const QString kUsed = QStringLiteral("_size");
const QString kRectangle = QStringLiteral("<rect>k__BackingField");
const QString kVideoOfThumbnail = QStringLiteral("<pathToVideo>k__BackingField");
const QString kMoment = QStringLiteral("time");

/** Anything a member of the stream can hold. */
class Node;
class Value
{
public:
    enum Kind { Empty, Whole, Real, Line, Thing, Later };

    Kind kind = Empty;
    qint64 whole = 0; // a number, or the number of the object a Later stands for
    double real = 0.0;
    QString line;
    Node *thing = nullptr;
};

/** An object of the stream, or one row of its places. */
class Node
{
public:
    QString name; // the class, empty for a row
    QHash<QString, Value> members;
    std::vector<Value> places;
};

/** What a member of a class holds, as the class record tells it. */
class Kind
{
public:
    enum What { Primitive, Line, Other };

    What what = Other;
    int primitive = 0;
};

class Reader
{
public:
    explicit Reader(const QByteArray &data)
        : mData(data)
    {
    }

    /** The root object, or nothing at all when these bytes are not a stream of this kind, or are damaged. */
    Node *run()
    {
        while (true) {
            const int record = byte();
            if (record == 11) // the stream says it ends here
                break;
            take(record);
        }
        settle();
        const auto it = mObjects.find(mRoot);
        return it == mObjects.end() ? nullptr : it.value();
    }

private:
    class Damaged
    {
    };

    /** Counts how deep one record stands inside another, and lets go again on the way out. */
    class Deeper
    {
    public:
        explicit Deeper(int &depth)
            : mDepth(depth)
        {
            if (++mDepth > kDeepest)
                throw Damaged{}; // a stream made of records inside records, which would run the stack out
        }

        ~Deeper()
        {
            --mDepth;
        }

        Deeper(const Deeper &) = delete;
        Deeper &operator=(const Deeper &) = delete;

    private:
        int &mDepth;
    };

    // ---------------------------------------------------------------- the bytes themselves
    void need(int count) const
    {
        if (count < 0 || mAt + count > mData.size())
            throw Damaged{};
    }

    int byte()
    {
        need(1);
        return static_cast<unsigned char>(mData.at(mAt++));
    }

    template<typename T> T fixed()
    {
        need(static_cast<int>(sizeof(T)));
        T value;
        std::memcpy(&value, mData.constData() + mAt, sizeof(T));
        mAt += static_cast<int>(sizeof(T));
        return value;
    }

    qint32 whole()
    {
        return fixed<qint32>();
    }

    /** The length of a line of text. .NET writes it in five bytes at most; more than that is damaged (OR-4). */
    int length()
    {
        qint64 number = 0;
        int shift = 0;
        for (int step = 0; step < 5; ++step) {
            const int part = byte();
            number |= static_cast<qint64>(part & 0x7F) << shift;
            shift += 7;
            if (!(part & 0x80)) {
                if (number < 0 || number > kLargestBlock)
                    throw Damaged{};
                return static_cast<int>(number);
            }
        }
        throw Damaged{};
    }

    QString text()
    {
        const int size = length();
        need(size);
        const QString value = QString::fromUtf8(mData.constData() + mAt, size);
        mAt += size;
        return value;
    }

    /** Keeps a damaged or hostile stream from asking for more room than any sheet ever needs (OR-4). */
    void count(qint64 things)
    {
        mThings += things;
        if (mThings > kMostThings)
            throw Damaged{};
    }

    Node *keep()
    {
        mOwned.push_back(std::make_unique<Node>());
        return mOwned.back().get();
    }

    // ---------------------------------------------------------------- the values
    Value primitive(int kind)
    {
        Value value;
        switch (kind) {
        case kString:
            value.kind = Value::Line;
            value.line = text();
            return value;
        case kBoolean:
            value.kind = Value::Whole;
            value.whole = byte() ? 1 : 0;
            return value;
        case kByte:
            value.kind = Value::Whole;
            value.whole = byte();
            return value;
        case kInt16:
            value.kind = Value::Whole;
            value.whole = fixed<qint16>();
            return value;
        case kInt32:
            value.kind = Value::Whole;
            value.whole = fixed<qint32>();
            return value;
        case kInt64:
            value.kind = Value::Whole;
            value.whole = fixed<qint64>();
            return value;
        case kSingle:
            value.kind = Value::Real;
            value.real = fixed<float>();
            return value;
        case kDouble:
            value.kind = Value::Real;
            value.real = fixed<double>();
            return value;
        default:
            throw Damaged{}; // a kind this block never holds
        }
    }

    std::vector<Kind> kinds(int howMany)
    {
        std::vector<int> codes;
        codes.reserve(static_cast<size_t>(howMany));
        for (int i = 0; i < howMany; ++i)
            codes.push_back(byte());

        std::vector<Kind> out;
        out.reserve(static_cast<size_t>(howMany));
        for (const int code : codes) {
            Kind kind;
            switch (code) {
            case 0:
                kind.what = Kind::Primitive;
                kind.primitive = byte();
                break;
            case 7:
                byte(); // a row of numbers: the kind of its numbers is told here and read with the row
                break;
            case 3:
                text();
                break;
            case 4:
                text();
                whole();
                break;
            case 1:
                kind.what = Kind::Line;
                break;
            default:
                break; // anything else is read as whatever record stands there
            }
            out.push_back(kind);
        }
        return out;
    }

    Value value(const Kind &kind)
    {
        if (kind.what == Kind::Primitive)
            return primitive(kind.primitive);

        // a run of empty places counts for the row it stands in, never for whatever is read after it
        const qint64 keep = mRun;
        const Value read = any();
        mRun = keep;
        return read;
    }

    /** Whatever record stands here, which may be a mention of an object further on in the stream. */
    Value any()
    {
        const Deeper deeper(mDepth);
        const int record = byte();
        Value value;
        switch (record) {
        case 9: // a mention of an object that may still be further on
            value.kind = Value::Later;
            value.whole = whole();
            return value;
        case 10: // nothing
            return value;
        case 13:
            value.kind = Value::Empty;
            mRun = byte();
            return value;
        case 14: {
            value.kind = Value::Empty;
            const qint32 run = whole();
            if (run < 0)
                throw Damaged{};
            mRun = run;
            return value;
        }
        case 8:
            return primitive(byte());
        case 12: // a collection of code may be named right where the object that needs it stands
            take(record);
            return any();
        default:
            return take(record);
        }
    }

    // ---------------------------------------------------------------- the records
    Value take(int record)
    {
        const Deeper deeper(mDepth);
        Value value;
        switch (record) {
        case 0: { // the head of the stream, which says which object is the root
            mRoot = whole();
            whole();
            whole();
            whole();
            return value;
        }
        case 12: { // a collection of code
            whole();
            text();
            return value;
        }
        case 4:
        case 5: {
            const qint32 number = whole();
            const QString name = text();
            const qint32 howMany = whole();
            if (howMany < 0 || howMany > kMostPlaces) // a real class has about a hundred members (OR-4)
                throw Damaged{};
            count(howMany);
            std::vector<QString> names;
            names.reserve(static_cast<size_t>(howMany));
            for (int i = 0; i < howMany; ++i)
                names.push_back(text());
            std::vector<Kind> what = kinds(howMany);
            if (record == 5)
                whole(); // which collection of code the class belongs to
            count(1);
            mClasses.insert(number, Class{name, names, what});
            return fill(number, name, names, what);
        }
        case 1: { // another object of a class already told
            const qint32 number = whole();
            const qint32 told = whole();
            const auto it = mClasses.find(told);
            if (it == mClasses.end())
                throw Damaged{};
            const Class known = it.value();
            return fill(number, known.name, known.names, known.what);
        }
        case 6: { // a line of text, which may be mentioned again later
            const qint32 number = whole();
            count(1);
            value.kind = Value::Line;
            value.line = text();
            mLines.insert(number, value.line);
            return value;
        }
        case 16:
        case 17: { // a row of objects
            const qint32 number = whole();
            const qint32 howMany = whole();
            count(1);
            Node *row = keep();
            row->places = places(howMany);
            mObjects.insert(number, row);
            value.kind = Value::Thing;
            value.thing = row;
            return value;
        }
        case 15: { // a row of numbers
            const qint32 number = whole();
            const qint32 howMany = whole();
            if (howMany < 0 || howMany > kMostPlaces)
                throw Damaged{};
            count(static_cast<qint64>(howMany) + 1);
            const int kind = byte();
            Node *row = keep();
            row->places.reserve(static_cast<size_t>(howMany));
            for (int i = 0; i < howMany; ++i)
                row->places.push_back(primitive(kind));
            mObjects.insert(number, row);
            value.kind = Value::Thing;
            value.thing = row;
            return value;
        }
        case 7:
            return rows();
        default:
            throw Damaged{}; // a record this block never holds
        }
    }

    /** A row of rows, of which a sheet only ever has the plainest kind. */
    Value rows()
    {
        const qint32 number = whole();
        const int shape = byte();
        const qint32 rank = whole();
        if (rank < 1 || rank > kMostRanks) // a real one has one or two ranks, never thousands (OR-4)
            throw Damaged{};
        std::vector<qint32> sizes;
        sizes.reserve(static_cast<size_t>(rank));
        for (int i = 0; i < rank; ++i)
            sizes.push_back(whole());
        if (shape == 3 || shape == 4 || shape == 5) {
            for (int i = 0; i < rank; ++i)
                whole();
        }
        const std::vector<Kind> kind = kinds(1);
        qint64 total = 1;
        for (const qint32 size : sizes) {
            if (size < 0)
                throw Damaged{};
            total *= size;
            if (total > kMostPlaces) // checked while counted, never after a number that grew and grew (OR-4)
                throw Damaged{};
        }
        count(total);
        count(1);
        Node *row = keep();
        if (kind.front().what == Kind::Primitive) {
            row->places.reserve(static_cast<size_t>(total));
            for (qint64 i = 0; i < total; ++i)
                row->places.push_back(value(kind.front()));
        } else {
            row->places = places(static_cast<qint32>(total));
        }
        mObjects.insert(number, row);
        Value value;
        value.kind = Value::Thing;
        value.thing = row;
        return value;
    }

    /**
     * The places of a row. A run of empty places is written once and stands for several of them; a run longer
     * than the row's own room is a damaged stream and never makes us ask for room we have not got (OR-4).
     */
    std::vector<Value> places(qint32 howMany)
    {
        if (howMany < 0 || howMany > kMostPlaces)
            throw Damaged{};
        count(howMany);
        std::vector<Value> out;
        out.reserve(static_cast<size_t>(howMany));
        while (static_cast<qint32>(out.size()) < howMany) {
            mRun = -1;
            const Value item = any();
            if (mRun >= 0) {
                const qint32 room = howMany - static_cast<qint32>(out.size());
                // a run of less than no places is a damaged stream
                const qint32 run = mRun > room ? room : static_cast<qint32>(mRun);
                for (qint32 i = 0; i < run; ++i)
                    out.push_back(Value{});
                mRun = -1;
            } else {
                out.push_back(item);
            }
        }
        return out;
    }

    Value fill(qint32 number, const QString &name, const std::vector<QString> &names, const std::vector<Kind> &what)
    {
        count(1 + static_cast<qint64>(names.size()));
        Node *thing = keep();
        thing->name = name;
        mObjects.insert(number, thing);
        for (size_t i = 0; i < names.size() && i < what.size(); ++i)
            thing->members.insert(names[i], value(what[i]));
        Value value;
        value.kind = Value::Thing;
        value.thing = thing;
        return value;
    }

    /** Puts every mention of an object in the place of that mention, now the whole stream is read. */
    void settle()
    {
        for (const auto &owned : mOwned) {
            for (auto it = owned->members.begin(); it != owned->members.end(); ++it)
                pick(*it);
            for (Value &place : owned->places)
                pick(place);
        }
    }

    void pick(Value &value) const
    {
        if (value.kind != Value::Later)
            return;
        const auto thing = mObjects.find(static_cast<qint32>(value.whole));
        if (thing != mObjects.end()) {
            value.kind = Value::Thing;
            value.thing = thing.value();
            return;
        }
        const auto line = mLines.find(static_cast<qint32>(value.whole));
        if (line != mLines.end()) {
            value.kind = Value::Line;
            value.line = line.value();
            return;
        }
        value = Value{}; // a mention of something the stream never wrote
    }

    class Class
    {
    public:
        QString name;
        std::vector<QString> names;
        std::vector<Kind> what;
    };

    const QByteArray &mData;
    int mAt = 0;
    int mDepth = 0;
    qint32 mRoot = 0;
    qint64 mThings = 0;
    qint64 mRun = -1; // how many empty places the record just read stands for
    QHash<qint32, Node *> mObjects;
    QHash<qint32, QString> mLines;
    QHash<qint32, Class> mClasses;
    std::vector<std::unique_ptr<Node>> mOwned;
};

/** The stream, unpacked, or nothing when it is not one or is damaged. Never raises. */
Node *readStream(const QByteArray &bytes, Reader &reader)
{
    Q_UNUSED(bytes)
    try {
        return reader.run();
    } catch (...) {
        return nullptr;
    }
}

qint64 wholeOf(const Node *thing, const QString &name)
{
    const auto it = thing->members.find(name);
    if (it == thing->members.end() || it->kind != Value::Whole)
        return 0;
    return it->whole;
}

double numberOf(const Node *thing, const QString &name)
{
    const auto it = thing->members.find(name);
    if (it == thing->members.end())
        return 0.0;
    if (it->kind == Value::Real)
        return it->real;
    if (it->kind == Value::Whole)
        return static_cast<double>(it->whole);
    return 0.0;
}

QString lineOf(const Node *thing, const QString &name)
{
    const auto it = thing->members.find(name);
    return (it != thing->members.end() && it->kind == Value::Line) ? it->line : QString();
}

Node *thingOf(const Node *thing, const QString &name)
{
    const auto it = thing->members.find(name);
    return (it != thing->members.end() && it->kind == Value::Thing) ? it->thing : nullptr;
}

} // namespace

namespace
{
/** A number out of a file, brought inside what a picture can ever be (OR-4). */
int placeOf(qint64 number)
{
    constexpr qint64 kFurthest = 1000000;
    if (number > kFurthest)
        return static_cast<int>(kFurthest);
    if (number < -kFurthest)
        return static_cast<int>(-kFurthest);
    return static_cast<int>(number);
}
}

int SheetData::frameAt(const QPointF &inPicture) const
{
    // **The point is compared as it stands, fraction and all.** A click
    // arrives with a fraction whenever the picture is zoomed, and rounding
    // it to a whole pixel first moved every thumbnail's edge by half a
    // pixel: a click just inside a thumbnail rounded outwards and missed
    // it, and a click just outside rounded inwards and hit it.
    //
    // A rectangle of whole pixels covers the area from its own corner up to
    // the corner of the pixel after it: a rectangle at 10 with a width of
    // 100 holds everything from 10 up to, but **not** including, 110,
    // because 110 is the first pixel of whatever stands next to it. On a
    // sheet whose thumbnails touch, counting 110 as both would put a click
    // on the wrong video. `QRectF::contains` counts its far edge as inside,
    // so the comparison is written out rather than asked of it.
    if (!std::isfinite(inPicture.x()) || !std::isfinite(inPicture.y()))
        return -1; // a point that is no number is on no thumbnail (OR-4)

    for (int i = 0; i < frames.size(); ++i) {
        const QRect &place = frames.at(i).place;
        const bool across = inPicture.x() >= place.x()
                            && inPicture.x() < qreal(place.x()) + place.width();
        const bool down = inPicture.y() >= place.y()
                          && inPicture.y() < qreal(place.y()) + place.height();
        if (across && down)
            return i;
    }
    return -1;
}

SheetData SheetBlock::readBytes(const QByteArray &fileBytes)
{
    SheetData empty;

    if (!fileBytes.endsWith(kEnd))
        return empty;

    // the figures between the two last markers say how long the block is, so we can step back to its start
    const int tailFrom = qMax(0, fileBytes.size() - kEnd.size() - kMostDigits);
    const QByteArray tail = fileBytes.mid(tailFrom, fileBytes.size() - tailFrom - kEnd.size());
    const int marker = tail.lastIndexOf(kLength);
    if (marker < 0)
        return empty;
    const QByteArray digits = tail.mid(marker + kLength.size());
    if (digits.isEmpty() || digits.size() > kMostDigits)
        return empty;
    bool figures = false;
    const qlonglong size = digits.toLongLong(&figures);
    if (!figures || size < 5 || size > kLargestBlock)
        return empty;

    const int stop = fileBytes.size() - kEnd.size() - digits.size() - kLength.size();
    const int start = static_cast<int>(stop - size);
    if (start < kBegin.size() || stop > fileBytes.size())
        return empty;
    if (fileBytes.mid(start - kBegin.size(), kBegin.size()) != kBegin)
        return empty;

    const QByteArray body = fileBytes.mid(start, static_cast<int>(size));
    if (body.size() != size)
        return empty;

    qint32 told = 0;
    std::memcpy(&told, body.constData(), sizeof(told));
    if (told <= 0 || told > kLargestBlock)
        return empty;

    // unpacked no further than the block itself says, so a packed stream made to swell cannot run away (OR-4)
    QByteArray unpacked(told, Qt::Uninitialized);
    z_stream stream;
    std::memset(&stream, 0, sizeof(stream));
    if (inflateInit2(&stream, 16 + MAX_WBITS) != Z_OK)
        return empty;
    stream.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(body.constData()) + 4);
    stream.avail_in = static_cast<uInt>(body.size() - 4);
    stream.next_out = reinterpret_cast<Bytef *>(unpacked.data());
    stream.avail_out = static_cast<uInt>(told);
    inflate(&stream, Z_FINISH);
    const uInt got = static_cast<uInt>(told) - stream.avail_out;
    inflateEnd(&stream);
    if (got != static_cast<uInt>(told))
        return empty; // it says one length and holds another: damaged

    Reader reader(unpacked);
    const Node *root = readStream(unpacked, reader);
    if (root == nullptr || !root->name.endsWith(kRootClassEnd))
        return empty;

    SheetData sheet;

    // the video stands in a list of its own, and again on every thumbnail
    const Node *videos = thingOf(root, kVideoList);
    if (videos != nullptr) {
        const Node *items = thingOf(videos, kItems);
        if (items != nullptr && !items->places.empty() && items->places.front().kind == Value::Line)
            sheet.video = items->places.front().line;
    }

    const Node *thumbnails = thingOf(root, kThumbnails);
    if (thumbnails != nullptr) {
        const Node *items = thingOf(thumbnails, kItems);
        const qint64 used = wholeOf(thumbnails, kUsed);
        if (items != nullptr && used > 0) {
            // only the first few places hold thumbnails; the row behind them is longer and holds rubbish
            const qint64 howMany = qMin<qint64>(used, static_cast<qint64>(items->places.size()));
            for (qint64 i = 0; i < howMany; ++i) {
                const Value &place = items->places.at(static_cast<size_t>(i));
                if (place.kind != Value::Thing || place.thing == nullptr)
                    continue;
                const Node *rectangle = thingOf(place.thing, kRectangle);
                if (rectangle == nullptr)
                    continue;
                SheetFrame frame;
                frame.place = QRect(placeOf(wholeOf(rectangle, QStringLiteral("x"))),
                                    placeOf(wholeOf(rectangle, QStringLiteral("y"))),
                                    placeOf(wholeOf(rectangle, QStringLiteral("width"))),
                                    placeOf(wholeOf(rectangle, QStringLiteral("height"))));
                frame.seconds = numberOf(place.thing, kMoment);
                sheet.frames.append(frame);
                if (sheet.video.isEmpty())
                    sheet.video = lineOf(place.thing, kVideoOfThumbnail);
            }
        }
    }

    return sheet;
}

SheetData SheetBlock::read(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
        return SheetData();

    // Only the end of the file is read, and of that as little as possible: first the last few bytes, which
    // say whether there is a block at all and how long it is, and only then the block itself. An ordinary
    // picture therefore costs one read of a few dozen bytes, whatever its size (OR-5).
    const qint64 size = file.size();
    const qint64 tailRoom = qMin<qint64>(size, kEnd.size() + kMostDigits + kLength.size());
    if (!file.seek(size - tailRoom))
        return SheetData();

    const QByteArray tail = file.read(tailRoom);
    if (!tail.endsWith(kEnd))
        return SheetData();

    const int marker = tail.lastIndexOf(kLength);
    if (marker < 0)
        return SheetData();
    const QByteArray digits = tail.mid(marker + kLength.size(), tail.size() - marker - kLength.size() - kEnd.size());
    bool figures = false;
    const qlonglong told = digits.toLongLong(&figures);
    if (!figures || told < 5 || told > kLargestBlock)
        return SheetData();

    // the block itself, its begin marker, and the figures and markers behind it
    const qint64 whole = told + kBegin.size() + kLength.size() + digits.size() + kEnd.size();
    if (whole > size)
        return SheetData();
    if (!file.seek(size - whole))
        return SheetData();

    return readBytes(file.read(whole));
}
