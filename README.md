# RiftZip · Native edition

Seven zipper spheres share a station. Six are trying to restore it. One is hungry.

[Download the latest build](https://github.com/modiammar6-gif/RiftZip/releases/latest)

This branch builds the game from **native/** using C++17, OpenGL on Windows and OpenGL ES on Android. SDL2 supplies platform services and GLM supplies vector math. The C++ code generates the character geometry, levels, materials and animation. Files for the legacy 0.1 Godot version remain outside this directory and are unused by the native build.

## Play

Choose Pelagic Lab or Sunbloom. In solo play, pick Mender, Ripper or a random role. LAN play assigns roles randomly. Match size is seven, including bots.

| Control | Windows | Android |
| --- | --- | --- |
| Walk | WASD | Drag on the left |
| Look | Mouse | Drag on the right |
| Interact | E or left click | Action button |
| Jam | Q | Jam button |
| Menu | Escape | Pause button |
| Full screen | F11 | Automatic |

Menders win by completing all six cores or expelling the Ripper. The minimap shows your position in white, active cores in green and unfinished ones in gold. Walk up to a gold core to start its challenge. Report a loose zipper to call a vote. Bots can identify an attacker they saw. A tied vote spares everyone.

The Ripper wins when one Mender remains. Get close after the bite cooldown and use Eat. Jam disables a restored core. A nearby loose zipper takes priority over an attack.

## LAN

Use the same version on a trusted local network. Host LAN opens UDP 34210. Joiners enter the host device's local IPv4 address, available in Wi-Fi settings. Start after everyone arrives. Use a separate voice call or talk in person. The host shares match state with clients. No public matchmaking, anti-cheat, secure transport or host migration is provided.

## Update behavior

Each launch checks the latest public GitHub release over HTTPS in the background. A higher stable numeric version blocks play and offers the release page. Equal versions, older versions, malformed responses and failed connections stay silent. Downloads and installation remain manual. The original 0.1 build has no update checker.

## Builds

The exact steps are in [.github/workflows/native.yml](.github/workflows/native.yml). Run the build scripts from native/. The Android target includes arm64-v8a and x86_64 on Android 7 or later. Each clean preview build generates a new debug key, so replacing an earlier preview may require uninstalling it. Use a persistent private signing key before distributing production updates.

For Linux tests compile with -DTESTING as shown in the workflow. The test argument runs version checks, repair and voting tests, and simulated matches. Run host and guest on the same machine within a second of each other for a loopback test. The menu, match, garden, eat and update arguments capture individual RGBA frames under /tmp.

See [third-party notices](native/NOTICES.txt).
