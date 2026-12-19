// SPDX-License-Identifier: GPL-3.0-only
// Exercise the Windows queue guards and the exported plugin API without a game.
#include "plugin.cpp"
#include <cassert>
int main() {
    HMODULE dll = LoadLibraryA("historylast.dll");
    assert(dll);
    using Factory = void *(__cdecl *)(const char *, int *);
    Factory factory{};
    auto symbol = GetProcAddress(dll, "CreateInterface");
    static_assert(sizeof(factory) == sizeof(symbol));
    std::memcpy(&factory, &symbol, sizeof(symbol));
    int status = 0;
    assert(factory && !factory("wrong", &status) && status == 1);
    auto api = static_cast<Plugin *>(factory("ISERVERPLUGINCALLBACKS002", &status));
    assert(api && !status && !api->Load(nullptr, nullptr));
    FreeLibrary(dll);

    uint32_t tables[2]{0x1000, 0x1004};
    auto base = (uint32_t)tables;
    image = {(BYTE *)tables, base, {0x1000, 8}, {base, 8}, {}};
    layout.history = base;
    Request a{tables}, b{tables}, c{tables + 1}, d{tables + 1};
    Request *items[] = {&a, &b, &c};
    Pending q{items, 3, 0, 3, items};
    prioritize(q);
    assert(items[0] == &c && items[1] == &a && items[2] == &b);
    // Changed middle entry, same storage, tail and count.
    items[0] = &a;
    items[1] = &d;
    prioritize(q);
    assert(items[0] == &d && items[1] == &a && items[2] == &b);
    items[0] = &a;
    items[1] = &d;
    q.capacity = 2;
    prioritize(q);
    assert(items[0] == &a);
    q.capacity = 3;
    q.mirror = nullptr;
    prioritize(q);
    assert(items[0] == &a);
    q.mirror = items;
    items[2] = nullptr;
    prioritize(q);
    assert(items[0] == &a);
    auto page = VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_NOACCESS);
    assert(page && !accessible(page, 4));
    items[2] = (Request *)page;
    prioritize(q);
    assert(items[0] == &a);
    VirtualFree(page, 0, MEM_RELEASE);
    return 0;
}
