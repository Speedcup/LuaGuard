--[[
    LuaGuard Loader (Optional)
    
    NOTE: LuaGuard is designed to be loaded via LD_PRELOAD for full functionality.
    This Lua loader is provided for convenience but may not catch all code loading.
    
    For full monitoring, start your server with:
    LD_PRELOAD=/path/to/gmsv_luaguard_linux64.dll ./srcds_run -game garrysmod ...
]]

if SERVER then
    print("[LuaGuard] Attempting to load via require()...")
    print("[LuaGuard] Note: For full monitoring, use LD_PRELOAD instead.")
    
    local success, err = pcall(require, "luaguard")
    
    if success then
        print("[LuaGuard] Module loaded.")
    else
        print("[LuaGuard] Could not load module: " .. tostring(err))
    end
end
