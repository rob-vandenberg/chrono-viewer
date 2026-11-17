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

#pragma once

#include <QtGlobal>

#include <mutex>

// --- Version ------------------------------------------------------------
// decode_budget.h 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

// What is being decoded is counted too (14.3.3). Several pictures may be
// decoded at once — the ones read ahead (8.6) — and a folder of
// 100-megapixel scans would otherwise ask for several gigabytes at the same
// moment and put the machine into swap. The decodes in progress together may
// ask for no more than 1 GB, counted from the declared sizes before they
// start.
//
// The picture the person is looking at comes first, whatever room it needs
// (14.3.2.3): it takes what it needs without asking. Only reading ahead is
// held to what is left, and a read-ahead that does not fit is dropped rather
// than made to wait, because by the time room was free the person would
// have moved on.
class DecodeBudget
{
public:
    static constexpr quint64 kAllTheDecodesTogether = 1024ULL * 1024 * 1024;

    // For the picture being shown: it is never refused and never waits.
    void takeWhateverIsNeeded(quint64 bytes);

    // For a picture read ahead: true when it fits beside what is already
    // being decoded. One too large for the whole budget on its own is
    // allowed when nothing else is being decoded, so that it runs alone
    // rather than never.
    bool takeIfItFits(quint64 bytes);

    void giveBack(quint64 bytes);

    quint64 inUse() const;

private:
    mutable std::mutex m_lock;
    quint64 m_inUse = 0;
};
