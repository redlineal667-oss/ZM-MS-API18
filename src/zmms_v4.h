// ZM.MS V4 gameplay extension for the original ZombieMod.
#pragma once
class CCSPlayerController;
class IGameEvent;
void ZMMS_ResetRound();
void ZMMS_ResetClient(int slot);
void ZMMS_RecordInfection(CCSPlayerController*,int earned);
int ZMMS_RewardInfection(CCSPlayerController*,int amount);
void ZMMS_RewardMother(CCSPlayerController*);
void ZMMS_RewardHumanDamage(CCSPlayerController*,float damage,float scale);
void ZMMS_RewardKill(IGameEvent*);
void ZMMS_RewardRound(int winner);
void ZMMS_StartStatusHud();
void ZMMS_UseAbility(CCSPlayerController*);
