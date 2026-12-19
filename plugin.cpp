// SPDX-License-Identifier: GPL-3.0-only
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "order.hpp"
#include "runtime.hpp"

struct Request {
    const void *type;
};
struct Pending {
    Request **items;
    int capacity, grow, count;
    Request **mirror;
};
static_assert(sizeof(void *) == 4 && sizeof(Pending) == 20);
static BYTE *client;
static HWND window;
static bool paused;
static const char name[] = "Portal2HistoryLast_620";
static HINSTANCE instance;
static Request *temp[4096];
static Request *previous[4096];
static int previousCount;
static DWORD checkedAt;
static void prioritize(Pending &q) {
    if (q.count < 2 || q.count > 4096 || q.count > q.capacity || q.items != q.mirror || !q.items) {
        previousCount = 0;
        return;
    }
    const size_t size = q.count * sizeof(Request *);
    if (!accessible(q.items, size, true)) {
        previousCount = 0;
        return;
    }
    // Compare the entire sequence and periodically revalidate even reused addresses.
    const DWORD now = GetTickCount();
    if (previousCount == q.count && now - checkedAt < 250 && !std::memcmp(previous, q.items, size))
        return;
    previousCount = 0;
    for (int i = 0; i < q.count; i++) {
        auto r = q.items[i];
        if (!accessible(r, sizeof(Request)) || !image.constants.has((uint32_t)r->type, 4) ||
            !image.code.has(image.read((uint32_t)r->type), 1))
            return;
    }
    reorder(q.items, q.count, temp, [](Request *r) { return r->type == (void *)layout.history; });
    std::memcpy(previous, q.items, size);
    previousCount = q.count;
    checkedAt = now;
}

// Same thread as plugin Load. No timer thread, detours or changes to game code.
// Menu activity continues even when server GameFrame isn't running.
static LRESULT CALLBACK tick(HWND w, UINT msg, WPARAM id, LPARAM data) {
    if (msg != WM_TIMER)
        return DefWindowProcA(w, msg, id, data);
    if (paused || w != window || !client || GetModuleHandleA("client.dll") != (HMODULE)client)
        return 0;
    // Workshop manager -> file info manager -> pending vector. Never touch in-flight slot.
    auto &q = *reinterpret_cast<Pending *>(layout.pending);
    prioritize(q);
    return 0;
}

// IServerPluginCallbacks002, Portal 2 slot order.
struct Plugin {
    virtual bool Load(void *, void *) {
        if (window)
            return false;
        client = (BYTE *)GetModuleHandleA("client.dll");
        if (!discover((HMODULE)client)) {
            client = nullptr;
            return false;
        }
        WNDCLASSA wc{};
        wc.lpfnWndProc = tick;
        wc.hInstance = instance;
        wc.lpszClassName = name;
        if (!RegisterClassA(&wc))
            return false;
        window =
            CreateWindowExA(0, name, "", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, instance, nullptr);
        if (!window || !SetTimer(window, 1, 25, nullptr)) {
            Unload();
            return false;
        }
        return true;
    }
    virtual void Unload() {
        if (window) {
            KillTimer(window, 1);
            DestroyWindow(window);
            window = nullptr;
        }
        UnregisterClassA(name, instance);
        client = nullptr;
        paused = false;
        previousCount = 0;
    }
    virtual void Pause() {
        paused = true;
        previousCount = 0;
    }
    virtual void UnPause() { paused = false; }
    virtual const char *GetPluginDescription() { return "Portal 2 History Last 1.2.1"; }
    virtual void LevelInit(const char *) {}
    virtual void ServerActivate(void *, int, int) {}
    virtual void GameFrame(bool) {}
    virtual void LevelShutdown() {}
    virtual void ClientFullyConnect(void *) {}
    virtual void ClientActive(void *) {}
    virtual void ClientDisconnect(void *) {}
    virtual void ClientPutInServer(void *, const char *) {}
    virtual void SetCommandClient(int) {}
    virtual void ClientSettingsChanged(void *) {}
    virtual int ClientConnect(bool *, void *, const char *, const char *, char *, int) { return 0; }
    virtual int ClientCommand(void *, const void *&) { return 0; }
    virtual int NetworkIDValidated(const char *, const char *) { return 0; }
    virtual void OnQueryCvarValueFinished(int, void *, int, const char *, const char *) {}
    virtual void OnEdictAllocated(void *) {}
    virtual void OnEdictFreed(const void *) {}
};
static Plugin plugin;
extern "C" __declspec(dllexport) void *CreateInterface(const char *api, int *status) {
    bool ok = api && !std::strcmp(api, "ISERVERPLUGINCALLBACKS002");
    if (status)
        *status = ok ? 0 : 1;
    return ok ? &plugin : nullptr;
}
BOOL WINAPI DllMain(HINSTANCE dll, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH)
        instance = dll;
    return TRUE;
}
