# ZM.MS NIGHTFALL - native ZombieMod integration (staging)

This is the actual `ZM-MS-API18` C++ ZombieMod fork. The original infection controller is `zm_enable`, and `zr_enable` must remain **0**. Never install an additional independent ZombieMod controller.

## Changes on this branch

- Initial infection is at the current player position (`zm_infect_spawn_type 0`) instead of teleporting to team base.
- A 10-to-1-second HUD countdown replaces five-second chat spam.
- The initial zombie count scales with live population: 2-9 players -> 1; 10-17 -> 2; 18+ -> 3. One of these is the high-HP MotherZombie, others ordinary zombies; a living human is retained.
- The victim gets `YOU ARE INFECTED`; the shooter has server-authoritative current/max zombie HP, damage and green/yellow/red health thresholds.
- Opt-in original Workshop Panorama source support through `zmms_workshop_menu 1` with W/S highlight, A/D page, E select and R close. With option 0, existing chat menu is retained.
- Menus take priority over native survival notifications in the HUD manager.

## Required setup

Use **only** the Linux plugin built by GitHub Actions from this branch. Under `game/csgo/addons/cs2fixes/cfg/cs2fixes.cfg` set:

```cfg
zm_enable 1
zr_enable 0
zm_infect_spawn_type 0
zm_infect_spawn_warning 0
zm_infect_spawn_time_min 10
zm_infect_spawn_time_max 10
zm_infect_countdown 1
zm_infect_min_count_req 2
zmms_workshop_menu 0
```

Only set `zmms_workshop_menu 1` **after** the existing NIGHTFALL Workshop item **3847385796** has been rebuilt with `NightfallScreen` as its top-level Panel ID, `MenuRoot.opened` CSS and selected-row `kb-selected` CSS. Uncompiled/unmounted Workshop resources will not provide the UI. Do not create a new Workshop item.

## Smoke tests

1. Launch a staging server: no crashes on connect, restart or map change.
2. Verify `zm_enable 1` and `zr_enable 0`, then 10 to 1 HUD and in-place infection with 2, 10 and 18 live players.
3. Verify one extra-strong mother; no duplicate mother candidates; survivors remain.
4. Install the updated Panorama Workshop and set `zmms_workshop_menu 1`. Verify W/S/A/D/E/R and that menu suppresses other HUD panels.
5. With a human gun, shoot a zombie and verify the actual HP/MAX and damage value and green->yellow->red color.
6. Test both teams' weapon menus, zombie classes and end-of-round handling.
7. Install SQL AdminVIP source separately; test rank grants, moderation, staff chat and VIP only after DB is ready.

### Important limitations

This commit does **not** implement the complete requested Zombie Plague 4.3/5.0 mode set, advanced collision/crouch stacking, armor-hit redemption, complete native SQL AdminVIP/VIP item integration, new fog systems or cross-map sound packs. Those need independent server testing and additional code. Existing old SQL rank values must be migrated before changing Guardian/ADMIN numerical priority; never silently change permission levels on a live database.

Do not ship to production until Actions successfully compiles and live tests pass. Source remains GPL-3.0.
