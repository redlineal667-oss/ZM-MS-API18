// ZM.MS Nightfall - native C++ / Workshop bridge.
// This module never owns infection, HP, money, or selected class state.
// All game actions remain in ZombieMod's existing validated handlers.
#pragma once
class CCSPlayerController;
bool ZMNF_ShowPage(CCSPlayerController* player, int page);
bool ZMNF_ToggleMenu(CCSPlayerController* player);
void ZMNF_Close(CCSPlayerController* player);
void ZMNF_Countdown(int seconds);
bool ZMNF_IsEnabled();
bool ZMNF_IsOpen(CCSPlayerController* player);
void ZM_NightfallOpenMain(CCSPlayerController* player);
void ZMNF_Infected(CCSPlayerController* player);
void ZMNF_Hit(CCSPlayerController* zombie, CCSPlayerController* attacker, int damage);
void ZMNF_RoundWinner(int team);
void ZMNF_ResetRound();
void ZM_MenuSelectNative(CCSPlayerController* player, int option);
