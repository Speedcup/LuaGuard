/**
 * GarrysMod Lua Interface Header
 * 
 * This header defines the interface between binary modules and GMod's Lua state.
 * Based on the official GMod module interface.
 */

#ifndef GARRYSMOD_LUA_INTERFACE_H
#define GARRYSMOD_LUA_INTERFACE_H

#include <cstddef>

// Lua types
#define LUA_TNONE          (-1)
#define LUA_TNIL           0
#define LUA_TBOOLEAN       1
#define LUA_TLIGHTUSERDATA 2
#define LUA_TNUMBER        3
#define LUA_TSTRING        4
#define LUA_TTABLE         5
#define LUA_TFUNCTION      6
#define LUA_TUSERDATA      7
#define LUA_TTHREAD        8

// Lua status codes
#define LUA_OK             0
#define LUA_YIELD          1
#define LUA_ERRRUN         2
#define LUA_ERRSYNTAX      3
#define LUA_ERRMEM         4
#define LUA_ERRERR         5

// Pseudo-indices
#define LUA_REGISTRYINDEX  (-10000)
#define LUA_ENVIRONINDEX   (-10001)
#define LUA_GLOBALSINDEX   (-10002)

// Lua state (opaque pointer)
struct lua_State;

// C function type for Lua
typedef int (*lua_CFunction)(lua_State* L);

namespace GarrysMod {
namespace Lua {

    /**
     * Interface class for interacting with Lua
     * This wraps the lua_State and provides helper methods
     */
    class ILuaBase {
    public:
        // Stack manipulation
        virtual int         Top() = 0;
        virtual void        Push(int iStackPos) = 0;
        virtual void        Pop(int iAmt = 1) = 0;
        virtual void        GetTable(int iStackPos) = 0;
        virtual void        GetField(int iStackPos, const char* strName) = 0;
        virtual void        SetField(int iStackPos, const char* strName) = 0;
        virtual void        CreateTable() = 0;
        virtual void        SetTable(int iStackPos) = 0;
        virtual void        SetMetaTable(int iStackPos) = 0;
        virtual bool        GetMetaTable(int iStackPos) = 0;
        virtual void        Call(int iArgs, int iResults) = 0;
        virtual int         PCall(int iArgs, int iResults, int iErrorFunc) = 0;
        virtual int         Equal(int iA, int iB) = 0;
        virtual int         RawEqual(int iA, int iB) = 0;
        virtual void        Insert(int iStackPos) = 0;
        virtual void        Remove(int iStackPos) = 0;
        virtual int         Next(int iStackPos) = 0;
        virtual void*       NewUserdata(unsigned int iSize) = 0;
        virtual void        ThrowError(const char* strError) = 0;
        virtual void        CheckType(int iStackPos, int iType) = 0;
        virtual void        ArgError(int iArgNum, const char* strMessage) = 0;
        virtual void        RawGet(int iStackPos) = 0;
        virtual void        RawSet(int iStackPos) = 0;

        // Type getters
        virtual const char* GetString(int iStackPos = -1, unsigned int* iOutLen = nullptr) = 0;
        virtual double      GetNumber(int iStackPos = -1) = 0;
        virtual bool        GetBool(int iStackPos = -1) = 0;
        virtual lua_CFunction GetCFunction(int iStackPos = -1) = 0;
        virtual void*       GetUserdata(int iStackPos = -1) = 0;

        // Push functions
        virtual void        PushNil() = 0;
        virtual void        PushString(const char* val, unsigned int iLen = 0) = 0;
        virtual void        PushNumber(double val) = 0;
        virtual void        PushBool(bool val) = 0;
        virtual void        PushCFunction(lua_CFunction val) = 0;
        virtual void        PushCClosure(lua_CFunction val, int iVars) = 0;
        virtual void        PushUserdata(void* data) = 0;

        // Reference system
        virtual int         ReferenceCreate() = 0;
        virtual void        ReferenceFree(int i) = 0;
        virtual void        ReferencePush(int i) = 0;

        // Special push functions
        virtual void        PushSpecial(int iType) = 0;

        // Type checking
        virtual bool        IsType(int iStackPos, int iType) = 0;
        virtual int         GetType(int iStackPos) = 0;
        virtual const char* GetTypeName(int iType) = 0;

        // Other
        virtual void        CreateMetaTableType(const char* strName, int iType) = 0;
        virtual const char* CheckString(int iStackPos = -1) = 0;
        virtual double      CheckNumber(int iStackPos = -1) = 0;
        
        // Get the raw lua_State pointer
        virtual lua_State*  GetState() = 0;
    };

    // Special table types for PushSpecial
    enum {
        SPECIAL_GLOB,   // Global table (_G)
        SPECIAL_ENV,    // Environment table
        SPECIAL_REG     // Registry table
    };

} // namespace Lua
} // namespace GarrysMod

// Module entry/exit points - these are called by GMod
#ifdef _WIN32
    #define GMOD_MODULE_OPEN()  extern "C" __declspec(dllexport) int gmod13_open(GarrysMod::Lua::ILuaBase* LUA)
    #define GMOD_MODULE_CLOSE() extern "C" __declspec(dllexport) int gmod13_close(GarrysMod::Lua::ILuaBase* LUA)
#else
    #define GMOD_MODULE_OPEN()  extern "C" __attribute__((visibility("default"))) int gmod13_open(GarrysMod::Lua::ILuaBase* LUA)
    #define GMOD_MODULE_CLOSE() extern "C" __attribute__((visibility("default"))) int gmod13_close(GarrysMod::Lua::ILuaBase* LUA)
#endif

#endif // GARRYSMOD_LUA_INTERFACE_H
