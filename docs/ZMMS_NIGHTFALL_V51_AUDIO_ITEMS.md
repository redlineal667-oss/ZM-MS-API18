# ZM.METROSTRIKE NIGHTFALL V5.1 — Audio and special items
**Draft staging update. Do not install without successful native CI and Workshop compilation.**
- User-submitted audio: all 10 numbered countdown clips play once per actual native timer second.
- Intro `round_start.mp3` plays at round start (processed 3.3s fade).
- `normal_fight.mp3` supplies low-volume 8.2-second segments while post-infection rounds are active.
- `HumansWon.mp3` and `ZombiesWon.mp3` provide separate 5.6-second edited/faded victory audio.
- `No.mp3` plays a 1.5s edited cue for rejected/unavailable purchases.
- Original recordings retained as provided in Workshop source ZIP; compiled PCM16/44.1kHz in `sounds/zmms/user/`.
- All new sound events defined in `soundevents/soundevents_addon.vsndevts` and must be compiled alongside 15 user .wav assets.
- Human item shop: Unlimited Clip $45 (one/round), No Recoil $45 (one/round), Adrenaline Shot $15 (five/round, +35HP, 12% speed for 6s), Frost Decoy $30, Molotov Napalm $35, Kevlar $20. Perks end with round, no repeat purchasing.
- Dropped weapons cleared via delayed entity cleanup from DropWeapon_Post; user drop console command disabled in ZM. Supports native choice of new rifle/pistol without leaving a gun pile.
- Existing V5.0: standard CS2 winner banner, centered infection bar, persistent money HUD, 4000–7100 HP, low cash economy.
- Modern MetroStrike mouse menu retained with page controls under left category buttons; yellow Zombies counter in supplied CSS.

## Install
1. Back up working V5.0 plugin and original Workshop.
2. Upload **exact V5.1 GitHub-compiled** `cs2fixes.so` plus configs from complete package to test server `game/csgo/`.
3. Set `exec zmms_nightfall_v51` at end of `game/csgo/cfg/server.cfg` (remove old v50 exec).
4. Windows PC: extract complete ZIP. Open PowerShell *inside the extracted folder*, run:
   `powershell -NoProfile -ExecutionPolicy Bypass -File ".\\INSTALL_WORKSHOP_WINDOWS.ps1"`
5. Confirm 15 new PCM WAVs, zombie sounds, soundevents, CSS and XML all report **0 failed** before publishing. If any error, DO NOT PUBLISH.
6. Publish to the existing Workshop item **3847385796**, not a new item. Do not mount older model packs that caused crashes.
7. After update mounts, change `zmms_workshop_menu 0` to `1` in `zmms_nightfall_v51.cfg`; restart server and CS2 client.
8. Test with 2+ connected real players: 10..1 sound timing, no overlaps, intro, fight, winning cues, no other sound spillover, six shop items, clip/recoil per-user and purchase limits, no ground guns and old mouse UI still works.

## Rollback
Restore the V5.0 .so, V5.0 config and matching Workshop; do not use V5.1 Workshop with V5.0 native plugin.
To silence custom audio only while keeping V5.1 gameplay: `zmms_user_audio 0`.
To silence background only: `zmms_user_fight_music 0`.
To disable weapon perks while debugging: `zmms_weapon_perks 0`.
To disable ground-gun cleanup: `zmms_no_ground_guns 0`.
Note: GitHub native compilation and XML parsing do **not** guarantee in-game sound playback until Workshop resource compilation and testing.
