// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "layout.hpp"
#include <psapi.h>

static bool accessible(const void *start, size_t size, bool writing = false) {
    MEMORY_BASIC_INFORMATION page{};
    auto ptr = reinterpret_cast<uintptr_t>(start);
    if (!ptr || !size || ptr + size < ptr)
        return false;
    while (size) {
        if (!VirtualQuery((void *)ptr, &page, sizeof(page)) || page.State != MEM_COMMIT ||
            (page.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
            return false;
        const DWORD readable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ |
                               PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
        if (!(page.Protect & readable))
            return false;
        if (writing && !(page.Protect & (PAGE_READWRITE | PAGE_WRITECOPY)))
            return false;
        size_t left = page.RegionSize - (ptr - (uintptr_t)page.BaseAddress);
        if (!left)
            return false;
        if (left >= size)
            return true;
        ptr += left;
        size -= left;
    }
    return true;
}

static workshop::Image image;
static workshop::Layout layout;

static bool discover(HMODULE mod) {
    MODULEINFO info{};
    if (!mod || !GetModuleInformation(GetCurrentProcess(), mod, &info, sizeof(info)))
        return false;
    auto b = reinterpret_cast<BYTE *>(mod);
    auto base = (uint32_t)b;
    if (info.SizeOfImage < 4096 || base + info.SizeOfImage < base || !accessible(b, 4096))
        return false;
    auto dos = (IMAGE_DOS_HEADER *)b;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0 ||
        (unsigned)dos->e_lfanew > 4096 - sizeof(IMAGE_NT_HEADERS32))
        return false;
    auto nt = (IMAGE_NT_HEADERS32 *)(b + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386 ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC ||
        nt->FileHeader.SizeOfOptionalHeader != sizeof(IMAGE_OPTIONAL_HEADER32))
        return false;
    auto section = IMAGE_FIRST_SECTION(nt);
    if ((BYTE *)(section + nt->FileHeader.NumberOfSections) > b + 4096)
        return false;
    image = {b, base, {}, {}, {}};
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        auto &s = section[i];
        workshop::Range *target = nullptr;
        if (!memcmp(s.Name, ".text", 6))
            target = &image.code;
        if (!memcmp(s.Name, ".data", 6))
            target = &image.data;
        if (!memcmp(s.Name, ".rdata", 7))
            target = &image.constants;
        if (!target)
            continue;
        auto size = s.Misc.VirtualSize;
        if (target->length || size > info.SizeOfImage ||
            s.VirtualAddress > info.SizeOfImage - size || !accessible(b + s.VirtualAddress, size))
            return false;
        *target = {base + s.VirtualAddress, size};
    }
    layout = image.resolve();
    return layout.pending && accessible((void *)layout.pending, 20, true);
}
