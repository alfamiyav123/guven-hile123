# Web Radar Roadmap (Deferred)

This work is intentionally deferred until the current in-game crash and
feature-stability issues are complete.

## Architecture

`CS2 DLL -> 10 Hz telemetry snapshot -> named shared memory -> radar-host.exe -> localhost WebSocket -> browser -> optional Cloudflare Tunnel`

Networking, JSON serialization, map extraction, and browser delivery must stay
outside the injected DLL so they cannot stall the game thread or crash CS2.

## Implementation Order

1. Add a central immutable telemetry snapshot layer.
2. Publish the latest fixed-size snapshot through named shared memory.
3. Add a separate low-priority `radar-host.exe` companion process.
4. Read overview metadata and radar textures from the installed CS2 VPK.
5. Add the Turkish/English browser radar interface.
6. Handle vertical map layers, spectator state, disconnects, and stale data.
7. Run FPS, crash, and map-transition tests in local-only mode.
8. Add an authenticated Cloudflare Tunnel only after local mode is stable.

## Confirmed Project Inputs

- Player controller, pawn, team, health, weapon, and world coordinates already
  exist in the entity and ESP systems.
- The current map name is captured by the level-initialization hook.
- The installed VPK contains `resource/overviews/*.txt` metadata and
  `panorama/images/overheadmaps/*_radar_*.vtex_c` textures.
- Overview metadata provides `pos_x`, `pos_y`, `scale`, and optional
  `verticalsections` altitude ranges.
- Quick Tunnel is for temporary testing; localhost mode remains the default.
