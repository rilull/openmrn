/** \copyright
 * Copyright (c) 2024, Balazs Racz
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are met:
 *
 *  - Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 *  - Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * \file CompositeCdiMemorySpace.hxx
 *
 * A read-only MemorySpace that serves multiple data fragments as a single
 * contiguous CDI stream. Pieces marked disabled are skipped so the assembled
 * XML only reflects features that are currently active.
 *
 * @author OpenMRN contributors
 * @date 2024
 */

#ifndef _OPENLCB_COMPOSITECDIMEMORYSPACE_HXX_
#define _OPENLCB_COMPOSITECDIMEMORYSPACE_HXX_

#include <cstring>
#include <vector>

#include "openlcb/MemoryConfig.hxx"

namespace openlcb
{

/// Scatter-gather CDI memory space.
///
/// Assemble multiple const char[] fragments (e.g. base CDI, optional
/// extension segments, closing tag) into one virtual contiguous read-only
/// stream without copying the data into RAM. Each fragment can be
/// independently enabled or disabled at construction time.
///
/// Typical usage:
/// @code
///   auto *space = new CompositeCdiMemorySpace();
///   // Base CDI minus the trailing "</cdi>\n\0" (8 bytes):
///   space->add_piece(openlcb::CDI_DATA, openlcb::CDI_SIZE - 8);
///   // Optional extension segments:
///   space->add_piece(openlcb::CDI_EXT_PORTD_DATA,
///                    openlcb::CDI_EXT_PORTD_SIZE - 1, feat_portd_exclusive);
///   // Always-present closing tag:
///   space->add_piece("</cdi>\n", 7);
///   stack.set_cdi_space(space);
/// @endcode
class CompositeCdiMemorySpace : public MemorySpace
{
public:
    CompositeCdiMemorySpace() = default;

    /// Append a fragment to the virtual CDI stream.
    /// @param data pointer to the fragment bytes (must remain valid for the
    ///        lifetime of this object — typically a flash const array)
    /// @param len number of bytes from data to include
    /// @param enabled if false the fragment is skipped entirely
    void add_piece(const char *data, size_t len, bool enabled = true)
    {
        pieces_.push_back({data, len, enabled});
    }

    bool read_only() override
    {
        return true;
    }

    address_t max_address() override
    {
        size_t total = total_length();
        return total > 0 ? (address_t)(total - 1) : 0;
    }

    size_t read(address_t source, uint8_t *dst, size_t len,
                errorcode_t *error, Notifiable *again) override
    {
        // A read starting at or past the end must report out-of-bounds
        // rather than returning zero bytes with no error: the datagram
        // handler retries indefinitely on a zero-length, error-free read.
        if (source >= (address_t)total_length())
        {
            *error = MemoryConfigDefs::ERROR_OUT_OF_BOUNDS;
            return 0;
        }

        size_t copied = 0;
        size_t logical_offset = 0;

        for (const auto &p : pieces_)
        {
            if (!p.enabled)
            {
                continue;
            }
            size_t piece_end = logical_offset + p.len;

            if (source >= (address_t)piece_end)
            {
                // Request starts after this piece; skip it.
                logical_offset = piece_end;
                continue;
            }

            // How many bytes into this piece does the read start?
            size_t piece_offset =
                (source > (address_t)logical_offset)
                    ? (size_t)(source - (address_t)logical_offset)
                    : 0;

            size_t available = p.len - piece_offset;
            size_t to_copy = (available < (len - copied)) ? available
                                                          : (len - copied);

            memcpy(dst + copied, p.data + piece_offset, to_copy);
            copied += to_copy;
            source += to_copy;

            if (copied >= len)
            {
                break;
            }

            logical_offset = piece_end;
        }

        return copied;
    }

private:
    /// @return total number of bytes served by the enabled fragments.
    size_t total_length() const
    {
        size_t total = 0;
        for (const auto &p : pieces_)
        {
            if (p.enabled)
            {
                total += p.len;
            }
        }
        return total;
    }

    struct Piece
    {
        const char *data;
        size_t len;
        bool enabled;
    };

    std::vector<Piece> pieces_;
};

} // namespace openlcb

#endif // _OPENLCB_COMPOSITECDIMEMORYSPACE_HXX_
