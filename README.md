# LuaGuard

A Lua code monitoring tool for Garry's Mod servers. LuaGuard logs all dynamically loaded Lua code, providing visibility into what scripts are being executed on your server.

> **Disclaimer**: This project is provided for educational and research purposes only. Use responsibly and in accordance with applicable laws and terms of service.

## Features

- **Comprehensive Monitoring** - Logs all Lua code loaded through the engine
- **Bytecode Detection** - Identifies compiled Lua bytecode
- **Organized Logging** - Saves logs to separate files by source/chunk name
- **Minimal Overhead** - Lightweight console output with detailed file logs
- **Linux 64-bit Support** - Built for modern GMod server deployments

## Building

### Docker (Recommended)

```bash
docker build -t luaguard .
docker create --name temp luaguard
docker cp temp:/output/gmsv_luaguard_linux64.dll .
docker rm temp
```

### Native Build

Requirements: CMake 3.16+, GCC/G++ with C++17, Make

```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
```

## Installation

1. Place `gmsv_luaguard_linux64.dll` in a known location on your server

2. Start your server with LD_PRELOAD:

```bash
LD_PRELOAD=/path/to/gmsv_luaguard_linux64.dll ./srcds_run -game garrysmod ...
```

## Output

### Console
```
[LuaGuard] #1 | LUA | 1234 bytes | @lua/autorun/server/example.lua
[LuaGuard] #2 | BYTECODE | 5678 bytes | @some_chunk
```

### Log Files

Logs are saved to `garrysmod/data/luaguard_logs/` with one file per unique chunk name:
- `lua_autorun_server_example.lua`
- `some_chunk.lua`

Each file contains timestamped entries with the full source code.

## Technical Details

LuaGuard uses function interposition via `LD_PRELOAD` to monitor the `luaL_loadbufferx` function, which is the core entry point for all Lua code loading in the engine.

## License

MIT License

Copyright (c) 2024

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
