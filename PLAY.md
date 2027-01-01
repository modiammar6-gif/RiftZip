# RiftZip

A seven-player 3D social deduction game built in Godot 4.7.2. Choose Tidal Array or Cinder Vault, then choose a solo role or host a trusted LAN match. Unfilled seats use bots.

## Play

- Walk with WASD, arrows, or a drag on the left half of a touchscreen. The white dot marks your position. Colored dots mark damaged relays.
- Menders win by restoring six relays or expelling the Ripper. Stand on a glowing pad, press E or Restore and tap the numbers in ascending order.
- As Ripper, approach a lone Mender and press E to split them. Q jams a repaired relay. Win by reducing the surviving team to one opponent.
- Press E near a broken shell to report it. Report takes priority over other interactions. Discuss in person or on a separate call. Vote for a suspect or skip. A tie spares everyone. Eliminated players spectate.

## Local multiplayer

Host LAN opens UDP 34210. Other players on the same network enter the host IPv4 address and choose Join LAN. The host launches after everyone connects. Match state is shared with clients, so use trusted devices only. There is no public matchmaking, anti-cheat or built-in voice chat.

## Build

Open project.godot in Godot 4.7.2 with matching official export templates. Use the Windows and Android presets. Android requires the Android SDK and Java. The Android preset outputs an unsigned package for separate signing with apksigner. Keep signing keys outside the repository. See the Godot license at https://godotengine.org/license/ and third-party notices at https://github.com/godotengine/godot/blob/4.7.2-stable/COPYRIGHT.txt.

Run the simulation checks from this folder with `godot --headless -s smoke.gd`.
