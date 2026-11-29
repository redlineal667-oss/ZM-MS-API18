# ZM.MS NIGHTFALL V5.0 – user update
This is a separate development branch based on the working V4.9 mouse-only menu.
## Changes
- Default Valve CS2 round victory banner remains; all custom 'Zombies Won / Humans Won' Panorama and chat win text removed. Custom win audio unchanged.
- Infection countdown stays centered, hides on outbreak, and 'INFECTION HAS STARTED' appears **after a one-second gap** for 3 seconds.
- Compact, always-visible Workshop wallet on bottom-left, backed by the server's real CS2 money account.
- Same-team pass-through/head boosting uses `mp_solid_teammates 2`; enemy collision uses `mp_solid_enemies 1`. Never use global no-block/debris.
- Removes ZombieMod extra bullet/HE knockback, infection camera shake, reduces tagging and resets bullet-hit AimPunch (without removing bullet damage or gun recoil).
- Zombie health: Rotwalker 4500; NightStalker 4000; Bulwark 6200; Wraith 4500; Plaguebearer 5000; Berserker 5600; NightfallVIP 7100; MotherZombie 7100.
- Human shop: $22/$38/$45/$20/$50/$18/$40/$35. Zombie shop: $26/$45/$55/$20/$36, healing items scaled down.
- Small money rewards: 250 zombie damage = $1, kill $14, infection $16, survivor victory $12, mother $8; wallet max $150. Damage fractions carry within a round.
- Updated red/black mouse-menu buttons, centered page selector on left underneath items, and no keyboard key labels.
## Installation
1. Back up original `game/csgo/addons/cs2fixes`, `game/csgo/cfg`, and your WORKSHOP content addon.
2. Replace the Linux `cs2fixes.so` ONLY with the completed GitHub **V5.0** artifact, not an older binary.
3. Copy `game/csgo/cfg/zmms_nightfall_v50.cfg` and add `exec zmms_nightfall_v50` to the *end* of `server.cfg`.
4. On Windows compile the matching XML/CSS with `INSTALL_WORKSHOP_WINDOWS.ps1`. Publish the UPDATED **existing** Workshop ID **3847385796** only if both compile with 0 errors.
5. Enable `zmms_workshop_menu 1` in the V5.0 cfg AFTER publishing and mounting, then restart.
6. Test mouse control and round-start guns, 10→1 countdown and 1-sec gap, default win banner, prices, collision, camera stability, and wallet. Do not install the unrelated Workshop model packs that previously caused join crashes.
## Rollback
- Restore V4.9.1 server binary and matching Workshop source.
- Set `exec zmms_nightfall_v49` in server.cfg or restore previous config, and restart.
- If only the damage aim-punch schema has an issue: change `zmms_no_bullet_aimpunch 0` while leaving the rest of V5.0 intact.
## Notes
Server-side GitHub compilation and Workshop XML parse checking do NOT substitute for in-game verification. Mouse UI, CS2 teammate boost behavior, aim punch and money persistence depend on current game engine behavior.
