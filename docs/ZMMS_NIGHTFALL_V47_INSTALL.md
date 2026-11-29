# ZM.MS NIGHTFALL V4.7 — Build and staging checklist

Branch: `feat/zmms-nightfall-classic-ui-infection`. Do not deploy on production without a staging smoke test.

## Native C++ changes
- Server-controlled Workshop panels: infection countdown (10..1), team totals, winner and infected notice. The normal CS2 HUD is used as fallback when `zmms_workshop_menu 0`.
- W/S/A/D/E/R input from native player movement buttons; selected row receives `kb-selected` and must be green.
- 1111 reserve rounds on firearm equip (`zmms_reserve_ammo`); ordinary magazine unchanged unless legacy `zm_infinite_ammo 1`.
- Default zombie classes: Rotwalker 7000, NightStalker 5400, Bulwark 9000, Wraith 6000, Plaguebearer 7200, Berserker 8400, NightfallVIP 9500, MotherZombie 10000 HP.
- NightfallVIP uses **native CS2Fixes** class flag `o` (custom1), NOT the separate CounterStrikeSharp AdminVIP SQL role database. Native admins config must assign `o` to the correct SteamID64; do not grant unrelated admin flags.
- Human and zombie item-shop choices are server-authoritative; no new fake purchase buttons. `!itemshop` and the native Workshop menu use the same purchase code.
- Round-end sound events use built-in CS2Fixes assets (`zr.amb.scream` for zombie wins, `zr.amb.zombie_die` for human wins); new custom audio is not included.

## Workshop assets
1. Back up existing CS2 Workshop addon `content/csgo_addons/zm_ms_nightfall`.
2. Run `python tools/patch_nightfall_workshop_v47.py "C:\\SteamLibrary\\steamapps\\common\\Counter-Strike Global Offensive\\content\\csgo_addons\\zm_ms_nightfall"` against your original Workshop files, **or** use the two ready-made V4.7 source files from the accompanying ZIP.
3. Compile `nightfall_menu.css` and `nightfall_menu.xml` using CS2 Workshop Tools resourcecompiler. Confirm **both** report 0 errors.
4. Update the **same existing** NIGHTFALL Workshop item, preserving its ID.
5. Verify clients download the updated content before enabling `zmms_workshop_menu 1`.

## Server installation
1. Back up `game/csgo/addons/cs2fixes/`, any existing player-class config, and user preferences.
2. Install the new **successfully compiled** `cs2fixes.so` from this branch's Linux GitHub Actions build. Do not use an older release .so with the new configs.
3. Merge or review `cfg/cs2fixes.cfg`; especially `zm_enable 1`, `zr_enable 0`, `zm_infect_spawn_time_min 10`, `zm_infect_spawn_time_max 10`, `zmms_reserve_ammo 1111`, `zmms_hud_enabled 0`, `zmms_round_win_sounds 1`, `cs2f_infinite_reserve_ammo 1`.
4. Keep `zmms_workshop_menu 0` until the Workshop update is published and mounted. Then switch to 1 and restart server and CS2 clients.
5. Restore custom model paths/roles if needed. Changing class names invalidates old saved class-name preferences; fallback to default or reselect.

## Required manual staging tests
- Native `meta list`, zombie autojoin, stable 10-second countdown, no 0:0 lock.
- W/S green focus visibly moves; A/D pages; E selects and actually buys; R closes.
- No duplicate engine team-count HUD, team counts shown by Workshop.
- Infection notice, real zombie HP/max/damage with compact width, round winner overlay and sound.
- Rifle and pistol reserve count; switching and reloading; money shown in ordinary CS2 lower-left HUD.
- Zombie class HP range, VIP-only class inaccessible without CS2Fixes `o` flag, no default mother zombie class choice.
- Human/zombie item purchase effects, balance deductions, no unauthorized team purchases.
- On any missing Workshop asset or a broken menu, set `zmms_workshop_menu 0` to restore native text HUD/chat menus.
