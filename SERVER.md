# TADC dedicated server

This runs one shared two-player Sandbox world. The first player gets Pomni and the second gets Jax. Both players can place and remove props, throw balls, and use the rides. Pomni can recruit followers with F. The server runs the cast and rides even when nobody is connected. Progress stays in memory until the server stops or restarts. Solo saves stay on your PC.

## Windows quick start

1. Install [Node.js 24](https://nodejs.org/) on the server computer. The game PCs only need the updated game executable.
2. Extract the entire server ZIP. Double-click **Start-Server.bat** and select **1** for this PC or **2** for a trusted LAN. Leave the console open.
3. In the updated game, choose **Multiplayer → Direct Connect**. On the server PC, enter `127.0.0.1`. From another PC, enter the server's private IPv4 address, for example `192.168.1.25`.
4. Press Enter. Public servers connect immediately. For private servers, type or paste the private 16-digit hexadecimal code shown in the console, then press Enter again. A friend can join with the same address and code. Use Esc then T to leave. Close the server with Ctrl+C.

The LAN option listens on all IPv4 interfaces. Use it on trusted networks only. Local IPv4 connections use HTTP. Keep the default TCP port 10000 off the public internet. For an internet-facing machine, put an HTTPS reverse proxy in front of the loopback service and enter its DNS name in the game. DNS names use HTTPS on port 443 by default. Both forms accept a custom port such as `127.0.0.1:10001`.

## Render

Use the **server source ZIP** as the root of your own Git repository, including the Dockerfile and render.yaml. Create a Render Blueprint using that repository. Set **TADC_CODE** to `public` or a private 16-digit hexadecimal code. To generate a fresh code locally, run this command and keep the result private.

```sh
node -e "console.log(require('node:crypto').randomBytes(8).toString('hex'))"
```

Use a single instance. When the service is ready, open its `/health` endpoint and check for `ok`. Paste the service hostname into Direct Connect, for example `my-game.onrender.com`. Enter the private code only if prompted. A sleeping service may need time to wake up. The world resets when the process restarts. See [Render web services](https://render.com/docs/web-services) and [Blueprint configuration](https://render.com/docs/blueprint-spec).

## Server admin

Set **TADC_AP** in your service environment to a strong admin password separate from **TADC_CODE**. Restart the server and open the service's base HTTPS URL or `http://127.0.0.1:10000/` on the host PC. Without TADC_AP, admin access is disabled. Sign in to view players, pause or resume new joins and disconnect players. Use HTTPS for remote access.

## Manual operation

Build on Windows with **build-server.bat** using MinGW-w64, or on Linux x86-64 with a C++17 toolchain.

```sh
g++ -std=c++17 -O2 -ffunction-sections -Wl,--gc-sections -DTADC_SERVER TADC.cpp -o tadc-world
node server.cjs
```

The Node process starts the C++ simulation beside it. No npm install is needed. The default bind address is 127.0.0.1. Set **TADC_BIND**, **PORT**, or **TADC_CODE** in the process environment to override defaults. The Windows launcher selects the bind address for you. Use `TADC_CODE=public` to allow anyone who can reach the service to join. A code is generated at startup if none is supplied locally. A configured code is never printed. Keep the code out of Git.

A disconnected slot is released after ten seconds of inactivity. If a session is full, wait for a slot or ask a player to leave. Use matching versions on the server and both clients. This is a private sandbox for people you trust. Players report their own movement and can modify each other's builds.

To run the integration test on Windows after building both targets, run `node test-server.cjs`. It starts a temporary loopback server on port 17346 and launches two hidden game clients.

Unofficial fan project. Unaffiliated with GLITCH Productions or Gooseworx.
