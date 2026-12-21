# TADC : Sandbox

Explore the circus, visit the cast's rooms and ride the attractions in a PS1-style fan game for Windows. Play solo in Sandbox or Story Mode, or invite a friend over your local network.

**[Download the Windows game](https://github.com/kradenlabs/tadc/releases/latest)** · [Read the game guide](TADC-Guide.md)

Download the `.exe` under **Assets** and run it from a writable folder so the game can save your progress. Use the arrow keys and Enter to choose a mode.

## Getting around

| Key | Action |
| --- | --- |
| WASD / Shift | Move / run |
| Space twice | Double jump |
| E | Interact, board or leave a ride |
| F | Ask a nearby character to follow or leave |
| G / H | Visit the grounds or hallway in Sandbox |
| Tab | Switch characters in solo play |
| Esc | Help and session options |

## Multiplayer

On a trusted private network, choose **Multiplayer → Host Local Game** as Pomni. The second player chooses **Join Local Game** and enters the host's IPv4 address to play as Jax. Use the same build on both PCs. Sessions accept one guest without a password on TCP port 42842.

**Multiplayer → Quick Join** tries the [public server list](https://github.com/kradenlabs/tadc-ss/blob/main/public-servers.txt). Press Right on Quick Join to choose a server or R in the list to refresh. **Direct Connect** accepts an address and requests a code only for private servers. Public players can modify shared builds. See [server software and downloads](https://github.com/kradenlabs/tadc-ss) for hosting.

## Build on Windows

Install MinGW-w64 with a C++17 compiler and windres. Run `build-TADC.bat` in the project directory. The script checks the default MSYS2 mingw64 path and otherwise uses the tools on your PATH.

This unofficial fan project is unaffiliated with GLITCH Productions or Gooseworx.
