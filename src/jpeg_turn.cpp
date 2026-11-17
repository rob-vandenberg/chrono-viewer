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

#include "jpeg_turn.h"

#include <array>
#include <csetjmp>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" {
#include <jpeglib.h>
}

// --- Version ------------------------------------------------------------
// jpeg_turn.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

namespace {

// --- Which way the blocks go -----------------------------------------------
//
// Every way a picture can be turned or mirrored is a 2 by 2 matrix on its
// coordinates (x to the right, y down). The EXIF orientation says how the
// stored picture must be turned to stand upright, and the person's quarter
// turns come on top of that. The whole is written as "swap x and y or not,
// then mirror left-right or not, then mirror top-bottom or not", which is
// what is done to the blocks.

using Matrix = std::array<int, 4>; // a, b, c, d of [[a, b], [c, d]]

Matrix times(const Matrix &m, const Matrix &n)
{
    return {m[0] * n[0] + m[1] * n[2], m[0] * n[1] + m[1] * n[3],
            m[2] * n[0] + m[3] * n[2], m[2] * n[1] + m[3] * n[3]};
}

constexpr Matrix kSame{1, 0, 0, 1};
constexpr Matrix kSwap{0, 1, 1, 0};
constexpr Matrix kQuarterRight{0, -1, 1, 0};

Matrix uprightBy(int orientation)
{
    switch (orientation) {
    case 2: return {-1, 0, 0, 1};  // mirrored left-right
    case 3: return {-1, 0, 0, -1}; // upside down
    case 4: return {1, 0, 0, -1};  // mirrored top-bottom
    case 5: return {0, 1, 1, 0};   // x and y swapped
    case 6: return {0, -1, 1, 0};  // a quarter to the right
    case 7: return {0, -1, -1, 0}; // x and y swapped the other way
    case 8: return {0, 1, -1, 0};  // a quarter to the left
    default: return kSame;
    }
}

struct Move
{
    bool swap = false;
    bool mirrorLeftRight = false;
    bool mirrorTopBottom = false;

    bool nothing() const { return !swap && !mirrorLeftRight && !mirrorTopBottom; }
};

Move theMove(int orientation, int quarterTurnsRight)
{
    Matrix whole = uprightBy(orientation);
    for (int i = 0; i < ((quarterTurnsRight % 4) + 4) % 4; ++i)
        whole = times(kQuarterRight, whole);
    Move move;
    move.swap = whole[0] == 0;
    const Matrix mirrors = move.swap ? times(whole, kSwap) : whole;
    move.mirrorLeftRight = mirrors[0] < 0;
    move.mirrorTopBottom = mirrors[3] < 0;
    return move;
}

// --- The EXIF block ---------------------------------------------------------

struct Exif
{
    QByteArray &bytes; // the TIFF part, after "Exif\0\0"
    bool littleEnd;

    bool has(qsizetype at, qsizetype size) const { return at >= 0 && size >= 0 && at + size <= bytes.size(); }

    quint32 read(qsizetype at, int size) const
    {
        quint32 value = 0;
        for (int i = 0; i < size; ++i) {
            const quint32 byte = quint8(bytes[at + i]);
            value |= littleEnd ? byte << (8 * i) : byte << (8 * (size - 1 - i));
        }
        return value;
    }

    void write(qsizetype at, int size, quint32 value)
    {
        for (int i = 0; i < size; ++i) {
            const int shift = littleEnd ? 8 * i : 8 * (size - 1 - i);
            bytes[at + i] = char((value >> shift) & 0xFF);
        }
    }
};

const QByteArray kExifStart = QByteArray("Exif\0\0", 6);

// Where the EXIF block's payload stands in a JPEG, and how long it is; -1
// when there is none. Only the markers before the picture data are read.
qsizetype findTheExif(const QByteArray &jpeg, qsizetype &length)
{
    if (jpeg.size() < 4 || quint8(jpeg[0]) != 0xFF || quint8(jpeg[1]) != 0xD8)
        return -1;
    qsizetype at = 2;
    while (at + 4 <= jpeg.size()) {
        if (quint8(jpeg[at]) != 0xFF)
            return -1;
        const int marker = quint8(jpeg[at + 1]);
        if (marker == 0xDA || marker == 0xD9)
            return -1; // the picture data begins: no EXIF before it
        const qsizetype size = (qsizetype(quint8(jpeg[at + 2])) << 8) | quint8(jpeg[at + 3]);
        if (size < 2 || at + 2 + size > jpeg.size())
            return -1;
        if (marker == 0xE1 && size - 2 >= kExifStart.size() && jpeg.mid(at + 4, kExifStart.size()) == kExifStart) {
            length = size - 2;
            return at + 4;
        }
        at += 2 + size;
    }
    return -1;
}

// The orientation, and with `makeItUpright` the block changed: the
// orientation set to 1, and the small copy of the picture dropped — its
// bytes cleared and the directory that points at it cut off.
int theOrientation(QByteArray &tiff, bool makeItUpright)
{
    if (tiff.size() < 8)
        return 1;
    const bool littleEnd = tiff.startsWith("II");
    if (!littleEnd && !tiff.startsWith("MM"))
        return 1;
    Exif exif{tiff, littleEnd};
    const quint32 first = exif.read(4, 4);
    if (!exif.has(first, 2))
        return 1;
    const int entries = int(exif.read(first, 2));
    if (!exif.has(first + 2, qsizetype(entries) * 12 + 4))
        return 1;

    int orientation = 1;
    for (int i = 0; i < entries; ++i) {
        const qsizetype entry = first + 2 + qsizetype(i) * 12;
        if (exif.read(entry, 2) == 0x0112 && exif.read(entry + 2, 2) == 3) {
            const int value = int(exif.read(entry + 8, 2));
            orientation = value >= 1 && value <= 8 ? value : 1;
            if (makeItUpright)
                exif.write(entry + 8, 2, 1);
        }
    }

    if (makeItUpright) {
        // The second directory holds the small copy (4.7, 7.12.6.3).
        const qsizetype next = first + 2 + qsizetype(entries) * 12;
        const quint32 second = exif.read(next, 4);
        if (second != 0 && exif.has(second, 2)) {
            const int count = int(exif.read(second, 2));
            if (exif.has(second + 2, qsizetype(count) * 12)) {
                quint32 where = 0;
                quint32 howLong = 0;
                for (int i = 0; i < count; ++i) {
                    const qsizetype entry = second + 2 + qsizetype(i) * 12;
                    if (exif.read(entry, 2) == 0x0201)
                        where = exif.read(entry + 8, 4);
                    if (exif.read(entry, 2) == 0x0202)
                        howLong = exif.read(entry + 8, 4);
                }
                if (where != 0 && howLong != 0 && exif.has(where, howLong))
                    std::memset(tiff.data() + where, 0, howLong);
            }
        }
        exif.write(next, 4, 0);
    }
    return orientation;
}

// --- The library ------------------------------------------------------------

struct Failing
{
    jpeg_error_mgr manager;
    std::jmp_buf back;
};

void failWithoutStopping(j_common_ptr info)
{
    std::longjmp(reinterpret_cast<Failing *>(info->err)->back, 1);
}

void sayNothing(j_common_ptr, int) {}

void turnTheBlock(const JCOEF *from, JCOEF *to, const Move &move)
{
    // Within a block the same move is made on the frequencies: swapping x
    // and y swaps the two indices, and a mirror turns the sign of every odd
    // frequency along it.
    for (int row = 0; row < DCTSIZE; ++row) {
        for (int column = 0; column < DCTSIZE; ++column) {
            JCOEF value = move.swap ? from[column * DCTSIZE + row] : from[row * DCTSIZE + column];
            if (move.mirrorLeftRight && (column & 1))
                value = JCOEF(-value);
            if (move.mirrorTopBottom && (row & 1))
                value = JCOEF(-value);
            to[row * DCTSIZE + column] = value;
        }
    }
}

// Everything the library touches stands here, with nothing that has a
// destructor, because a failure inside the library comes back by a jump.
JpegTurn theWork(const unsigned char *in, unsigned long inSize, const Move &move,
                 const unsigned char *exif, unsigned long exifSize,
                 unsigned char **out, unsigned long *outSize)
{
    jpeg_decompress_struct source;
    jpeg_compress_struct target;
    Failing sourceFailing;
    Failing targetFailing;
    source.err = jpeg_std_error(&sourceFailing.manager);
    target.err = jpeg_std_error(&targetFailing.manager);
    sourceFailing.manager.error_exit = failWithoutStopping;
    targetFailing.manager.error_exit = failWithoutStopping;
    sourceFailing.manager.emit_message = sayNothing;
    targetFailing.manager.emit_message = sayNothing;
    jpeg_create_decompress(&source);
    jpeg_create_compress(&target);

    // Each failure comes back here, by a jump from inside the library.
    if (setjmp(sourceFailing.back) != 0) {
        jpeg_destroy_compress(&target);
        jpeg_destroy_decompress(&source);
        return JpegTurn::NotAJpeg;
    }
    if (setjmp(targetFailing.back) != 0) {
        jpeg_destroy_compress(&target);
        jpeg_destroy_decompress(&source);
        return JpegTurn::NotAJpeg;
    }

    jpeg_mem_src(&source, in, inSize);
    jpeg_save_markers(&source, JPEG_COM, 0xFFFF);
    for (int m = 0; m < 16; ++m)
        jpeg_save_markers(&source, JPEG_APP0 + m, 0xFFFF);
    jpeg_read_header(&source, TRUE);

    // **Exact only when the sides are whole blocks** (7.12.6.1): the blocks
    // at a ragged edge would land inside the picture after the turn.
    int widest = 1;
    int tallest = 1;
    for (int c = 0; c < source.num_components; ++c) {
        widest = source.comp_info[c].h_samp_factor > widest ? source.comp_info[c].h_samp_factor : widest;
        tallest = source.comp_info[c].v_samp_factor > tallest ? source.comp_info[c].v_samp_factor : tallest;
    }
    if (!move.nothing()
        && (source.image_width % JDIMENSION(widest * DCTSIZE) != 0
            || source.image_height % JDIMENSION(tallest * DCTSIZE) != 0)) {
        jpeg_destroy_compress(&target);
        jpeg_destroy_decompress(&source);
        return JpegTurn::NotWholeBlocks;
    }

    // Room for the turned blocks, asked for before the blocks are read.
    jvirt_barray_ptr turnedBlocks[MAX_COMPONENTS] = {};
    for (int c = 0; c < source.num_components; ++c) {
        const jpeg_component_info &one = source.comp_info[c];
        const JDIMENSION across = move.swap ? one.height_in_blocks : one.width_in_blocks;
        const JDIMENSION down = move.swap ? one.width_in_blocks : one.height_in_blocks;
        const int acrossStep = move.swap ? one.v_samp_factor : one.h_samp_factor;
        const int downStep = move.swap ? one.h_samp_factor : one.v_samp_factor;
        turnedBlocks[c] = (*source.mem->request_virt_barray)(
            reinterpret_cast<j_common_ptr>(&source), JPOOL_IMAGE, FALSE,
            JDIMENSION((across + acrossStep - 1) / acrossStep * acrossStep),
            JDIMENSION((down + downStep - 1) / downStep * downStep), JDIMENSION(downStep));
    }

    jvirt_barray_ptr *blocks = jpeg_read_coefficients(&source);
    jpeg_copy_critical_parameters(&source, &target);

    if (move.swap) {
        const JDIMENSION width = target.image_width;
        target.image_width = target.image_height;
        target.image_height = width;
#if JPEG_LIB_VERSION >= 80
        // The library of the version-8 interface writes these, not the two
        // above, into the file.
        const JDIMENSION jpegWidth = target.jpeg_width;
        target.jpeg_width = target.jpeg_height;
        target.jpeg_height = jpegWidth;
#endif
        for (int c = 0; c < target.num_components; ++c) {
            const int h = target.comp_info[c].h_samp_factor;
            target.comp_info[c].h_samp_factor = target.comp_info[c].v_samp_factor;
            target.comp_info[c].v_samp_factor = h;
        }
        // The tables of steps belong to the frequencies, so they are swapped
        // with them.
        for (int t = 0; t < NUM_QUANT_TBLS; ++t) {
            JQUANT_TBL *table = target.quant_tbl_ptrs[t];
            if (table == nullptr)
                continue;
            for (int row = 0; row < DCTSIZE; ++row) {
                for (int column = row + 1; column < DCTSIZE; ++column) {
                    const UINT16 kept = table->quantval[row * DCTSIZE + column];
                    table->quantval[row * DCTSIZE + column] = table->quantval[column * DCTSIZE + row];
                    table->quantval[column * DCTSIZE + row] = kept;
                }
            }
        }
    }

    for (int c = 0; c < source.num_components; ++c) {
        const jpeg_component_info &one = source.comp_info[c];
        const JDIMENSION across = move.swap ? one.height_in_blocks : one.width_in_blocks;
        const JDIMENSION down = move.swap ? one.width_in_blocks : one.height_in_blocks;
        for (JDIMENSION row = 0; row < down; ++row) {
            JBLOCKARRAY to = (*source.mem->access_virt_barray)(reinterpret_cast<j_common_ptr>(&source),
                                                               turnedBlocks[c], row, 1, TRUE);
            for (JDIMENSION column = 0; column < across; ++column) {
                const JDIMENSION r = move.mirrorTopBottom ? down - 1 - row : row;
                const JDIMENSION k = move.mirrorLeftRight ? across - 1 - column : column;
                const JDIMENSION fromRow = move.swap ? k : r;
                const JDIMENSION fromColumn = move.swap ? r : k;
                JBLOCKARRAY from = (*source.mem->access_virt_barray)(reinterpret_cast<j_common_ptr>(&source),
                                                                     blocks[c], fromRow, 1, FALSE);
                turnTheBlock(from[0][fromColumn], to[0][column], move);
            }
        }
    }

    if (source.progressive_mode)
        jpeg_simple_progression(&target);
    target.optimize_coding = TRUE;
    jpeg_mem_dest(&target, out, outSize);
    jpeg_write_coefficients(&target, turnedBlocks);

    // **Everything the file carries goes with it** (7.12.6.0), but for the
    // two blocks the library writes itself and the EXIF, which is written
    // upright in its place.
    for (jpeg_saved_marker_ptr marker = source.marker_list; marker != nullptr; marker = marker->next) {
        const bool jfif = marker->marker == JPEG_APP0 && marker->data_length >= 5
                          && std::memcmp(marker->data, "JFIF", 5) == 0;
        const bool adobe = marker->marker == JPEG_APP0 + 14 && marker->data_length >= 5
                           && std::memcmp(marker->data, "Adobe", 5) == 0;
        const bool isExif = marker->marker == JPEG_APP0 + 1 && marker->data_length >= 6
                            && std::memcmp(marker->data, "Exif\0\0", 6) == 0;
        if ((jfif && target.write_JFIF_header) || (adobe && target.write_Adobe_marker))
            continue;
        if (isExif) {
            if (exifSize > 0)
                jpeg_write_marker(&target, JPEG_APP0 + 1, exif, unsigned(exifSize));
            continue;
        }
        jpeg_write_marker(&target, int(marker->marker), marker->data, marker->data_length);
    }

    jpeg_finish_compress(&target);
    jpeg_finish_decompress(&source);
    jpeg_destroy_compress(&target);
    jpeg_destroy_decompress(&source);
    return JpegTurn::Done;
}

} // namespace

int exifOrientationOf(const QByteArray &jpeg)
{
    qsizetype length = 0;
    const qsizetype at = findTheExif(jpeg, length);
    if (at < 0)
        return 1;
    QByteArray tiff = jpeg.mid(at + kExifStart.size(), length - kExifStart.size());
    return theOrientation(tiff, false);
}

QByteArray uprightExifOf(const QByteArray &jpeg)
{
    qsizetype length = 0;
    const qsizetype at = findTheExif(jpeg, length);
    if (at < 0)
        return {};
    QByteArray tiff = jpeg.mid(at + kExifStart.size(), length - kExifStart.size());
    theOrientation(tiff, true);
    return kExifStart + tiff;
}

QByteArray withThisExif(const QByteArray &jpeg, const QByteArray &exif)
{
    if (exif.isEmpty() || exif.size() > 65533 || jpeg.size() < 4)
        return jpeg;
    QByteArray rest = jpeg;
    qsizetype length = 0;
    const qsizetype old = findTheExif(rest, length);
    if (old >= 0)
        rest.remove(old - 4, length + 4);

    // After the start of the file, and after a JFIF block if there is one.
    qsizetype at = 2;
    if (rest.size() > 6 && quint8(rest[2]) == 0xFF && quint8(rest[3]) == 0xE0)
        at = 4 + ((qsizetype(quint8(rest[4])) << 8) | quint8(rest[5]));
    QByteArray marker;
    marker.append(char(0xFF));
    marker.append(char(0xE1));
    marker.append(char(((exif.size() + 2) >> 8) & 0xFF));
    marker.append(char((exif.size() + 2) & 0xFF));
    marker.append(exif);
    rest.insert(at, marker);
    return rest;
}

JpegTurn turnTheJpeg(const QByteArray &jpeg, int quarterTurnsRight, QByteArray &turned)
{
    const Move move = theMove(exifOrientationOf(jpeg), quarterTurnsRight);
    const QByteArray exif = uprightExifOf(jpeg);

    unsigned char *out = nullptr;
    unsigned long outSize = 0;
    const JpegTurn answer = theWork(reinterpret_cast<const unsigned char *>(jpeg.constData()),
                                    static_cast<unsigned long>(jpeg.size()), move,
                                    reinterpret_cast<const unsigned char *>(exif.constData()),
                                    static_cast<unsigned long>(exif.size()), &out, &outSize);
    if (answer == JpegTurn::Done && out != nullptr)
        turned = QByteArray(reinterpret_cast<const char *>(out), qsizetype(outSize));
    std::free(out);
    return answer;
}
