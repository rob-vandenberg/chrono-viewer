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

#include "decode_budget.h"

// --- Version ------------------------------------------------------------
// decode_budget.cpp 1.0.0

// --- Version history ----------------------------------------------------
// v1.0.0: Initial release

void DecodeBudget::takeWhateverIsNeeded(quint64 bytes)
{
    const std::lock_guard<std::mutex> held(m_lock);
    m_inUse += bytes;
}

bool DecodeBudget::takeIfItFits(quint64 bytes)
{
    const std::lock_guard<std::mutex> held(m_lock);

    // One too large for the budget on its own runs alone (14.3.3).
    if (bytes > kAllTheDecodesTogether) {
        if (m_inUse > 0)
            return false;
        m_inUse += bytes;
        return true;
    }

    if (m_inUse + bytes > kAllTheDecodesTogether)
        return false;

    m_inUse += bytes;
    return true;
}

void DecodeBudget::giveBack(quint64 bytes)
{
    const std::lock_guard<std::mutex> held(m_lock);
    m_inUse = bytes > m_inUse ? 0 : m_inUse - bytes;
}

quint64 DecodeBudget::inUse() const
{
    const std::lock_guard<std::mutex> held(m_lock);
    return m_inUse;
}
