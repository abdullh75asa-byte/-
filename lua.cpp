#include "lua.h"
#include "log.h"
#include <windows.h>
#include <psapi.h>
#include <MinHook.h>
#include <atomic>
#include <vector>
#include <string>
#include <deque>
#include <mutex>
#include <cstdio>
#include <cstring>

typedef void* lua_State;
typedef int (*t_loadbuffer)(lua_State*, const char*, size_t, const char*);
typedef int (*t_pcall)(lua_State*, int, int, int);
typedef int (*t_pcallk)(lua_State*, int, int, int, intptr_t, void*);
typedef lua_State* (*t_newthread)(lua_State*);
typedef int (*t_pushthread)(lua_State*);
typedef const char* (*t_tolstring)(lua_State*, int, size_t*);
typedef void (*t_settop)(lua_State*, int);
typedef int (*t_gettop)(lua_State*);
typedef int (*t_checkstack)(lua_State*, int);
typedef int (*t_getglobal)(lua_State*, const char*);
typedef int (*t_type)(lua_State*, int);
typedef int (*t_getfield)(lua_State*, int, const char*);
typedef void (*t_setfield)(lua_State*, int, const char*);
typedef const char* (*t_setupvalue)(lua_State*, int, int);
typedef int (*t_getstack)(lua_State*, int, void*);
typedef int (*t_getinfo)(lua_State*, const char*, void*);
typedef const char* (*t_getupvalue)(lua_State*, int, int);

struct lua_DebugX {
    int event; const char* name; const char* namewhat; const char* what;
    const char* source; size_t srclen; int currentline, linedefined, lastlinedefined;
    unsigned char nups, nparams; char isvararg, istailcall;
    unsigned short ftransfer, ntransfer; char short_src[60]; void* i_ci;
};

namespace {
    t_loadbuffer p_loadbuffer;
    t_pcall  p_pcall;   t_pcallk p_pcallk;
    t_newthread p_newthread; t_pushthread p_pushthread;
    t_tolstring p_tolstring; t_settop p_settop; t_gettop p_gettop;
    t_checkstack p_checkstack; t_getglobal p_getglobal; t_type p_type;
    t_getfield p_getfield; t_setfield p_setfield; t_setupvalue p_setupvalue;
    t_getstack p_getstack; t_getinfo p_getinfo; t_getupvalue p_getupvalue;

    t_pcall  o_pcall;   t_pcallk o_pcallk;

    std::atomic<lua_State*> g_main{ nullptr };
    std::atomic<bool> g_hooked{ false }, g_ready{ false }, g_run{ false };
    std::atomic<bool> g_is54{ false };
    std::atomic<int>  g_depth{ 0 };

    HANDLE g_worker = nullptr;
    char g_status[192] = "init...";

    std::mutex g_qmx, g_omx, g_nmx;
    std::deque<std::string> g_queue;
    std::deque<std::string> g_errs;
    std::string c_esp, c_plr, c_out;

    void PushErr(const char* e) {
        std::lock_guard<std::mutex> lk(g_nmx);
        if (g_errs.size() < 8) g_errs.push_back(e);
    }

    bool Plausible(void* p) {
        if (!p || (uintptr_t)p < 0x10000 || ((uintptr_t)p & 7)) return false;
        __try {
            uint8_t tt = *(uint8_t*)((uintptr_t)p + 8);   // GCObject*next ثم tt
            if (tt != 8 && tt != 9) return false;
            int n = p_gettop((lua_State*)p);
            return n >= 0 && n < 5000;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }

    bool BuildEnv(lua_State* L) {
        if (!p_getstack || !p_getinfo || !p_getupvalue || !p_getglobal) return false;
        int base = p_gettop(L);
        lua_DebugX ar{};
        for (int lvl = 0; lvl < 20; ++lvl) {
            if (!p_getstack(L, lvl, &ar)) break;
            if (!p_getinfo(L, "f", &ar)) continue;
            for (int uv = 1; uv <= 4; ++uv) {
                if (!p_getupvalue(L, -1, uv)) break;
                if (p_type(L, -1) == 5) {
                    p_getfield(L, -1, "PlayerPedId");
                    if (p_type(L, -1) != 6) { p_settop(L, p_gettop(L) - 1); continue; }
                    p_settop(L, p_gettop(L) - 1);
                    p_getglobal(L, "_G");
                    p_getupvalue(L, -3, uv);           // نفس الـ env تاني فوق الـ _G
                    if (p_type(L, -1) == 5) p_setfield(L, -2, "_aryaEnv");
                    else p_settop(L, p_gettop(L) - 1);
                    p_settop(L, base);
                    return true;
                }
                p_settop(L, p_gettop(L) - 1);
            }
            p_settop(L, p_gettop(L) - 1);
        }
        p_settop(L, base);
        return false;
    }

    // كله كائنات خام — SEH آمن
    int RunInner(lua_State* L, const char* code, size_t len) {
        __try {
            int base = p_gettop(L);
            if (p_checkstack && !p_checkstack(L, 48)) return -1;
            lua_State* C = p_newthread(L);         // thread ملكي، بيتبني من الـ main
            if (!C) { p_settop(L, base); return -2; }

            if (p_loadbuffer(C, code, len, "=arya") != 0) {
                const char* e = p_tolstring(C, -1, nullptr);
                if (e) { AryaLog("lua load: %s", e); PushErr(e); }
                p_settop(L, base);
                return -3;
            }
            p_getglobal(C, "_aryaEnv");
            if (p_type(C, -1) != 5) { p_settop(L, base); return -4; }
            p_setupvalue(C, -2, 1);

            int r = p_pcall(C, 0, 0, 0);
            if (r != 0) {
                const char* e = p_tolstring(C, -1, nullptr);
                if (e) { AryaLog("lua err: %s", e); PushErr(e); }
            }
            p_settop(L, base);
            return r;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return -9; }
    }

    bool Run(const std::string& code) {
        lua_State* L = g_main.load();
        if (!L || !g_ready.load()) return false;
        return RunInner(L, code.c_str(), code.size()) == 0;
    }

    std::string ReadGlobal(lua_State* L, const char* name) {
        if (!L || !p_tolstring) return {};
        int top = p_gettop(L);
        if (p_checkstack) p_checkstack(L, 10);
        p_getglobal(L, "_aryaEnv");
        if (p_type(L, -1) != 5) { p_settop(L, top); return {}; }
        p_getfield(L, -1, name);
        size_t len = 0;
        const char* s = p_tolstring(L, -1, &len);
        std::string out = s ? std::string(s, len) : "";
        p_settop(L, top);
        return out;
    }

    void ReadGlobals() {
        lua_State* L = g_main.load();
        if (!L || !g_ready.load()) return;
        std::string e = ReadGlobal(L, "_aryaEsp");
        std::string p = ReadGlobal(L, "_aryaPlayers");
        std::string o = ReadGlobal(L, "_aryaOut");
        {
            std::lock_guard<std::mutex> lk(g_omx);
            c_esp = std::move(e); c_plr = std::move(p);
            if (!o.empty()) c_out += o;
        }
        if (!o.empty() && g_ready.load()) RunInner(L, "_aryaOut = \"\"", 15);
    }

    // capture فقط — مفيش تنفيذ من جوه الهوك
    void Enter(lua_State* L) {
        if (g_ready.load(std::memory_order_relaxed)) return;
        if (!Plausible(L)) return;
        if (p_pushthread) {
            int isMain = p_pushthread(L);
            p_settop(L, p_gettop(L) - 1);
            if (!isMain) return;
        }
        if (!BuildEnv(L)) return;
        g_main = L;
        g_ready = true;
        snprintf(g_status, sizeof g_status, "lua: ready (%s)", g_is54.load() ? "5.4" : "5.1");
        AryaLog("lua: env adopted %s", g_is54.load() ? "5.4" : "5.1");
    }

    int hk_pcallk(lua_State* L, int na, int nr, int msgh, intptr_t ctx, void* k) {
        if (g_depth.fetch_add(1) == 0) Enter(L);
        int r = o_pcallk(L, na, nr, msgh, ctx, k);
        g_depth.fetch_sub(1);
        return r;
    }
    int hk_pcall(lua_State* L, int na, int nr, int msgh) {
        if (g_depth.fetch_add(1) == 0) Enter(L);
        int r = o_pcall(L, na, nr, msgh);
        g_depth.fetch_sub(1);
        return r;
    }

    DWORD WINAPI Worker(LPVOID) {
        ULONGLONG lastRead = 0;
        while (g_run.load()) {
            std::string code;
            {
                std::lock_guard<std::mutex> lk(g_qmx);
                if (!g_queue.empty()) { code = std::move(g_queue.front()); g_queue.pop_front(); }
            }
            if (!code.empty()) {
                Run(code);
                Sleep(3);
                continue;
            }
            ULONGLONG now = GetTickCount64();
            if (g_ready.load() && now - lastRead > 200) { lastRead = now; ReadGlobals(); }
            Sleep(8);
        }
        return 0;
    }
}

bool Lua::Is54() { return g_is54.load(); }
const char* Lua::Status() { return g_status; }
bool Lua::Ready() { return g_ready.load() && g_hooked.load(); }

void Lua::Refresh() {
    if (g_hooked.load()) return;

    p_loadbuffer = nullptr; p_pcall = nullptr; p_pcallk = nullptr;
    p_newthread = nullptr; p_pushthread = nullptr; p_tolstring = nullptr;
    p_settop = nullptr; p_gettop = nullptr; p_checkstack = nullptr;
    p_getglobal = nullptr; p_type = nullptr; p_getfield = nullptr;
    p_setfield = nullptr; p_setupvalue = nullptr; p_getstack = nullptr;
    p_getinfo = nullptr; p_getupvalue = nullptr;

    std::vector<HMODULE> mods(512); DWORD need = 0;
    for (;;) {
        if (!EnumProcessModules(GetCurrentProcess(), mods.data(),
            (DWORD)(mods.size() * sizeof(HMODULE)), &need)) {
            snprintf(g_status, sizeof g_status, "lua: enum failed"); return;
        }
        if (need <= mods.size() * sizeof(HMODULE)) break;
        mods.resize(need / sizeof(HMODULE) + 64);
    }

    HMODULE luaMod = nullptr;
    for (size_t i = 0; i < need / sizeof(HMODULE); ++i) {
        char name[MAX_PATH]{};
        if (!GetModuleBaseNameA(GetCurrentProcess(), mods[i], name, MAX_PATH)) continue;
        if (!strstr(name, "lua")) continue;

        p_loadbuffer = (t_loadbuffer)GetProcAddress(mods[i], "luaL_loadbuffer");
        p_newthread = (t_newthread)GetProcAddress(mods[i], "lua_newthread");
        p_pushthread = (t_pushthread)GetProcAddress(mods[i], "lua_pushthread");
        p_pcall = (t_pcall)GetProcAddress(mods[i], "lua_pcall");
        p_pcallk = (t_pcallk)GetProcAddress(mods[i], "lua_pcallk");
        if (!p_loadbuffer || !p_newthread || !p_pushthread || (!p_pcall && !p_pcallk)) continue;

        p_tolstring = (t_tolstring)GetProcAddress(mods[i], "lua_tolstring");
        p_settop = (t_settop)GetProcAddress(mods[i], "lua_settop");
        p_gettop = (t_gettop)GetProcAddress(mods[i], "lua_gettop");
        p_checkstack = (t_checkstack)GetProcAddress(mods[i], "lua_checkstack");
        p_getglobal = (t_getglobal)GetProcAddress(mods[i], "lua_getglobal");
        p_type = (t_type)GetProcAddress(mods[i], "lua_type");
        p_getfield = (t_getfield)GetProcAddress(mods[i], "lua_getfield");
        p_setfield = (t_setfield)GetProcAddress(mods[i], "lua_setfield");
        p_setupvalue = (t_setupvalue)GetProcAddress(mods[i], "lua_setupvalue");
        p_getstack = (t_getstack)GetProcAddress(mods[i], "lua_getstack");
        p_getinfo = (t_getinfo)GetProcAddress(mods[i], "lua_getinfo");
        p_getupvalue = (t_getupvalue)GetProcAddress(mods[i], "lua_getupvalue");
        if (p_settop && p_gettop && p_getfield && p_getglobal && p_getupvalue) { luaMod = mods[i]; break; }
    }

    if (!luaMod) { snprintf(g_status, sizeof g_status, "lua: NOT FOUND"); AryaLog("lua: no module"); return; }

    MH_STATUS st = MH_Initialize();
    if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) {
        snprintf(g_status, sizeof g_status, "lua: minhook fail"); return;
    }
    if (p_pcallk) {
        g_is54 = true;
        if (MH_CreateHook(p_pcallk, &hk_pcallk, (void**)&o_pcallk) != MH_OK) o_pcallk = nullptr;
    }
    if (!o_pcallk && p_pcall) {
        g_is54 = false;
        if (MH_CreateHook(p_pcall, &hk_pcall, (void**)&o_pcall) != MH_OK) o_pcall = nullptr;
    }
    if (!o_pcallk && !o_pcall) { snprintf(g_status, sizeof g_status, "lua: hook fail"); return; }
    if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK) { snprintf(g_status, sizeof g_status, "lua: enable fail"); return; }

    g_hooked = true;
    g_run = true;
    g_worker = CreateThread(nullptr, 0, Worker, nullptr, 0, nullptr);
    snprintf(g_status, sizeof g_status, "lua: hooked, waiting");
    AryaLog("lua: hooked");
}

bool Lua::Init() { Refresh(); return Ready(); }

void Lua::Shutdown() {
    g_ready = false;
    g_run = false;
    if (g_worker) { WaitForSingleObject(g_worker, 800); CloseHandle(g_worker); g_worker = nullptr; }
    g_main = nullptr;
    if (g_hooked.exchange(false)) MH_DisableHook(MH_ALL_HOOKS);
    std::lock_guard<std::mutex> lk(g_qmx);
    g_queue.clear();
}

bool Lua::Exec(const std::string& code) {
    if (!g_hooked.load()) return false;
    std::lock_guard<std::mutex> lk(g_qmx);
    if (g_queue.size() > 96) g_queue.pop_front();
    g_queue.push_back(code);
    return true;
}

void Lua::Set(const char* flag, bool v) {
    if (!flag) return;
    Exec(std::string(flag) + (v ? " = true" : " = false"));
}

void Lua::Snapshot(std::string& esp, std::string& players, std::string& out) {
    std::lock_guard<std::mutex> lk(g_omx);
    esp = c_esp; players = c_plr; out = c_out; c_out.clear();
    std::lock_guard<std::mutex> lk2(g_nmx);
    for (auto& e : g_errs) { out += "\n"; out += e; }
    g_errs.clear();
}