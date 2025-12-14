/**
 * LuaGuard - Lua Code Monitor for Garry's Mod
 * 
 * A binary module that monitors and logs dynamically loaded Lua code.
 * Useful for debugging, auditing, and understanding addon behavior.
 * 
 * https://github.com/your-username/luaguard
 */

#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <fstream>
#include <mutex>
#include <atomic>

#ifndef _WIN32
    #define _GNU_SOURCE
    #include <dlfcn.h>
    #include <sys/stat.h>
    #include <sys/mman.h>
    #include <unistd.h>
#endif

#include "GarrysMod/Lua/Interface.h"

// =============================================================================
// TYPE DEFINITIONS
// =============================================================================

struct lua_State;

typedef int (*luaL_loadbufferx_fn)(lua_State* L, const char* buff, size_t sz,
                                    const char* name, const char* mode);

// =============================================================================
// GLOBAL STATE
// =============================================================================

static luaL_loadbufferx_fn g_original_loadbufferx = nullptr;
static std::ofstream g_logFile;
static std::mutex g_logMutex;
static std::atomic<uint64_t> g_interceptCount{0};
static bool g_initialized = false;

// =============================================================================
// UTILITY FUNCTIONS
// =============================================================================

static std::string GetTimestamp() {
    time_t now = time(nullptr);
    struct tm* t = localtime(&now);
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", t);
    return std::string(buf);
}

static std::string GetFilenameTimestamp() {
    time_t now = time(nullptr);
    struct tm* t = localtime(&now);
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d_%H-%M-%S", t);
    return std::string(buf);
}

static void CreateDirs() {
#ifndef _WIN32
    mkdir("garrysmod", 0755);
    mkdir("garrysmod/data", 0755);
    mkdir("garrysmod/data/luaguard_logs", 0755);
#endif
}

static std::string SanitizeFilename(const std::string& name) {
    std::string result;
    result.reserve(name.size());
    
    for (char c : name) {
        if (c == '/' || c == '\\') {
            result += '_';
        } else if (c == ':' || c == '*' || c == '?' || c == '"' || 
                   c == '<' || c == '>' || c == '|' || c == ' ') {
            result += '_';
        } else if (c == '@') {
            // Skip leading @ in chunk names
            continue;
        } else {
            result += c;
        }
    }
    
    // Limit filename length
    if (result.size() > 100) {
        result = result.substr(0, 100);
    }
    
    return result;
}

static bool InitLogging() {
    CreateDirs();
    fprintf(stderr, "[LuaGuard] Log directory: garrysmod/data/luaguard_logs/\n");
    return true;
}

static void LogCode(const char* buff, size_t sz, const char* name) {
    std::lock_guard<std::mutex> lock(g_logMutex);
    
    uint64_t count = ++g_interceptCount;
    std::string timestamp = GetTimestamp();
    
    std::string code(buff ? buff : "", buff ? sz : 0);
    std::string chunkName(name ? name : "(null)");
    
    // Check if bytecode
    bool isBytecode = (sz >= 4 && buff &&
                       buff[0] == '\x1b' && buff[1] == 'L' && 
                       buff[2] == 'u' && buff[3] == 'a');
    
    // One-liner console output
    const char* type = isBytecode ? "BYTECODE" : "LUA";
    fprintf(stderr, "[LuaGuard] #%lu | %s | %zu bytes | %s\n", 
            (unsigned long)count, type, sz, chunkName.c_str());
    fflush(stderr);
    
    // Write to chunk-specific file
    std::string safeFilename = SanitizeFilename(chunkName);
    if (safeFilename.empty()) {
        safeFilename = "unknown";
    }
    
    std::string filepath = "garrysmod/data/luaguard_logs/" + safeFilename + ".lua";
    
    std::ofstream outFile(filepath, std::ios::out | std::ios::app);
    if (outFile.is_open()) {
        outFile << "-- Intercepted: " << timestamp << " (call #" << count << ")\n";
        outFile << "-- Chunk: " << chunkName << "\n";
        outFile << "-- Size: " << sz << " bytes\n";
        if (isBytecode) {
            outFile << "-- [BYTECODE - cannot display]\n";
        } else {
            outFile << code << "\n";
        }
        outFile << "\n";
        outFile.close();
    }
}

// =============================================================================
// FIND ORIGINAL FUNCTION
// =============================================================================

#ifndef _WIN32
static luaL_loadbufferx_fn FindOriginalFunction() {
    // Use RTLD_NEXT to find the next occurrence of this symbol
    // This works when we're loaded via LD_PRELOAD
    void* func = dlsym(RTLD_NEXT, "luaL_loadbufferx");
    if (func) {
        fprintf(stderr, "[LuaGuard] Found luaL_loadbufferx via RTLD_NEXT at %p\n", func);
        return (luaL_loadbufferx_fn)func;
    }
    
    // Fallback: try to find it in lua_shared directly
    const char* paths[] = {
        "lua_shared_srv.so",
        "lua_shared.so",
        "bin/linux64/lua_shared_srv.so",
        "bin/linux64/lua_shared.so",
        "garrysmod/bin/lua_shared_srv.so",
        "garrysmod/bin/lua_shared.so",
        nullptr
    };
    
    for (int i = 0; paths[i] != nullptr; i++) {
        void* handle = dlopen(paths[i], RTLD_NOW | RTLD_NOLOAD);
        if (handle) {
            func = dlsym(handle, "luaL_loadbufferx");
            if (func) {
                fprintf(stderr, "[LuaGuard] Found luaL_loadbufferx in %s at %p\n", paths[i], func);
                return (luaL_loadbufferx_fn)func;
            }
        }
    }
    
    fprintf(stderr, "[LuaGuard] ERROR: Could not find original luaL_loadbufferx!\n");
    return nullptr;
}
#endif

// =============================================================================
// INTERPOSED FUNCTION (LD_PRELOAD style)
// =============================================================================

#ifndef _WIN32
extern "C" __attribute__((visibility("default")))
int luaL_loadbufferx(lua_State* L, const char* buff, size_t sz,
                     const char* name, const char* mode) {
    // Initialize on first call
    if (!g_initialized) {
        g_initialized = true;
        InitLogging();
        g_original_loadbufferx = FindOriginalFunction();
    }
    
    // Log the intercepted code
    LogCode(buff, sz, name);
    
    // Call original
    if (g_original_loadbufferx) {
        return g_original_loadbufferx(L, buff, sz, name, mode);
    }
    
    fprintf(stderr, "[LuaGuard] FATAL: No original function to call!\n");
    return -1;
}

// Also intercept luaL_loadbuffer (non-x version) which might be used
extern "C" __attribute__((visibility("default")))
int luaL_loadbuffer(lua_State* L, const char* buff, size_t sz, const char* name) {
    return luaL_loadbufferx(L, buff, sz, name, nullptr);
}
#endif

// =============================================================================
// GMOD MODULE ENTRY POINTS (for require() loading)
// =============================================================================

GMOD_MODULE_OPEN() {
    LUA->PushSpecial(GarrysMod::Lua::SPECIAL_GLOB);
    LUA->GetField(-1, "print");
    LUA->PushString("[LuaGuard] ========================================");
    LUA->Call(1, 0);
    LUA->Pop();
    
    LUA->PushSpecial(GarrysMod::Lua::SPECIAL_GLOB);
    LUA->GetField(-1, "print");
    LUA->PushString("[LuaGuard] Lua Code Monitor v1.0.0");
    LUA->Call(1, 0);
    LUA->Pop();
    
    LUA->PushSpecial(GarrysMod::Lua::SPECIAL_GLOB);
    LUA->GetField(-1, "print");
    LUA->PushString("[LuaGuard] Monitoring all Lua code loading...");
    LUA->Call(1, 0);
    LUA->Pop();
    
    LUA->PushSpecial(GarrysMod::Lua::SPECIAL_GLOB);
    LUA->GetField(-1, "print");
    LUA->PushString("[LuaGuard] Logs: garrysmod/data/luaguard_logs/");
    LUA->Call(1, 0);
    LUA->Pop();
    
#ifndef _WIN32
    if (!g_initialized) {
        g_initialized = true;
        InitLogging();
        g_original_loadbufferx = FindOriginalFunction();
    }
    
    if (g_original_loadbufferx) {
        LUA->PushSpecial(GarrysMod::Lua::SPECIAL_GLOB);
        LUA->GetField(-1, "print");
        LUA->PushString("[LuaGuard] Monitor active");
        LUA->Call(1, 0);
        LUA->Pop();
    } else {
        LUA->PushSpecial(GarrysMod::Lua::SPECIAL_GLOB);
        LUA->GetField(-1, "print");
        LUA->PushString("[LuaGuard] WARNING: Could not initialize!");
        LUA->Call(1, 0);
        LUA->Pop();
    }
#endif
    
    LUA->PushSpecial(GarrysMod::Lua::SPECIAL_GLOB);
    LUA->GetField(-1, "print");
    LUA->PushString("[LuaGuard] ========================================");
    LUA->Call(1, 0);
    LUA->Pop();
    
    return 0;
}

GMOD_MODULE_CLOSE() {
    LUA->PushSpecial(GarrysMod::Lua::SPECIAL_GLOB);
    LUA->GetField(-1, "print");
    LUA->PushString("[LuaGuard] Shutting down...");
    LUA->Call(1, 0);
    LUA->Pop();
    
    if (g_logFile.is_open()) {
        g_logFile.close();
    }
    
    char msg[128];
    snprintf(msg, sizeof(msg), "[LuaGuard] Total monitored: %lu", 
             (unsigned long)g_interceptCount.load());
    
    LUA->PushSpecial(GarrysMod::Lua::SPECIAL_GLOB);
    LUA->GetField(-1, "print");
    LUA->PushString(msg);
    LUA->Call(1, 0);
    LUA->Pop();
    
    return 0;
}