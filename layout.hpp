// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <cstring>

// All addresses are local to the already loaded 32-bit Portal 2 client.
// Match both request types through MSVC type descriptors and their enqueue calls.
namespace workshop {
using U = uint32_t;
struct Range {
    U start, length;
    bool has(U address, U n) const {
        return address >= start && n <= length && address - start <= length - n;
    }
};
struct Layout {
    U pending{}, history{};
};
struct Image {
    const unsigned char *bytes;
    U base;
    Range code, constants, data;
    U read(U address) const {
        U result;
        std::memcpy(&result, bytes + (address - base), 4);
        return result;
    }
    bool type(U table, const char *name) const {
        if (table % 4 || !constants.has(table - 4, 12) || !code.has(read(table), 1))
            return false;
        U locator = read(table - 4);
        if (!constants.has(locator, 20) || read(locator) != 0 || read(locator + 4) != 0)
            return false;
        U descriptor = read(locator + 12);
        if (!data.has(descriptor, 8 + std::strlen(name) + 1))
            return false;
        return !std::strcmp((const char *)bytes + (descriptor - base) + 8, name);
    }
    struct Path {
        U table{}, manager{}, enqueue{};
    };
    bool find(const char *name, const char *suffix, U len, Path &out) const {
        if (code.length < 6 + len + 9)
            return false;
        for (U i = 0; i <= code.length - (6 + len + 9); ++i) {
            U a = code.start + i;
            auto p = bytes + (a - base);
            if (p[0] != 0xc7 || p[1] != 0 || std::memcmp(p + 6, suffix, len))
                continue;
            // Last suffix byte is mov ecx,imm32. Followed by call rel32.
            U arg = a + 6 + len;
            if (p[6 + len + 4] != 0xe8 || !type(read(a + 2), name))
                continue;
            if (out.table)
                return false; // ambiguous
            out = {read(a + 2), read(arg), arg + 9 + read(arg + 5)};
        }
        return out.table != 0;
    }
    Layout resolve() const {
        Path h, q;
        if (!find(".?AVCQueueHistoryEntryRequest@@",
                  "\x89\x48\x10\x89\x50\x14\xeb\x02\x33\xc0\x57\x6a\x01\x50\xb9", 15, h) ||
            !find(".?AVCCommunityMapSPQuickplayRequest@@", "\xeb\x02\x33\xc0\x6a\x01\x50\xb9", 8,
                  q))
            return {};
        if (h.manager != q.manager || h.enqueue != q.enqueue || h.table == q.table ||
            h.manager % 4 || !data.has(h.manager, 0xec) || !code.has(h.enqueue, 12))
            return {};
        // Confirm +0x70 file-info subobject and vector push implementation.
        if (std::memcmp(bytes + (h.enqueue - base), "\x55\x8b\xec\x83\xc1\x70\x5d\xe9", 8))
            return {};
        U fn = h.enqueue + 12 + read(h.enqueue + 8);
        if (!code.has(fn, 0xd0))
            return {};
        auto f = bytes + (fn - base);
        if (std::memcmp(f + 0x7b, "\x8b\x46\x60\x57\x8b\x7e\x68\x8d\x57\x01", 10) ||
            std::memcmp(f + 0x97, "\xff\x46\x68\x8b\x46\x68\x8b\x4e\x5c\x2b\xc7\x48\x89\x4e\x6c",
                        15) ||
            std::memcmp(f + 0xc2, "\x8b\x46\x5c\x89\x1c\xb8", 6))
            return {};
        return {h.manager + 0x70 + 0x5c, h.table};
    }
};
} // namespace workshop
