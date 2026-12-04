// ZM.MS ZombieMod V4: original gameplay expansion, no Workshop required.
#include "zmms_v4.h"
#include "zombiemod.h"
#include "commands.h"
#include "playermanager.h"
#include "hud_manager.h"
#include <algorithm>
#include <cmath>
#include <string>

CConVar<float> zmms_damage_reward_scale("zmms_damage_reward_scale", FCVAR_NONE, "Default human cash reward per zombie damage point; legacy zm_damage_cash_scale overrides if positive.", 0.001f, true, 0.0f, true, 10.0f);
CConVar<int> zmms_kill_reward("zmms_kill_reward", FCVAR_NONE, "Human reward for killing a zombie.", 15, true, 0, true, 16000);
CConVar<int> zmms_win_reward("zmms_win_reward", FCVAR_NONE, "Living winner round bonus.", 2, true, 0, true, 16000);
CConVar<int> zmms_mother_reward("zmms_mother_reward", FCVAR_NONE, "First infected reward.", 1, true, 0, true, 16000);
CConVar<int> zmms_money_cap("zmms_money_cap", FCVAR_NONE, "ZM.MS reward wallet cap.", 500, true, 100, true, 16000);
CConVar<float> zmms_ability_cooldown("zmms_ability_cooldown", FCVAR_NONE, "Class ability cooldown in seconds.", 35.f, true, 10.f, true, 120.f);
CConVar<bool> zmms_hud_enabled("zmms_hud_enabled", FCVAR_NONE, "Legacy engine count HUD (NIGHTFALL Workshop owns counts when enabled).", false);
CConVar<float> zmms_hud_interval("zmms_hud_interval", FCVAR_NONE, "Seconds between HUD updates.", 9.f, true, 6.f, true, 30.f);

struct ZMMSRoundInfo { float nextAbility=0.f; float damageMoneyRemainder=0.f; int infections=0, kills=0, earnings=0; };
static ZMMSRoundInfo g_round[MAX_PLAYERS]{};
static int Slot(CCSPlayerController* p)
{
    if (!p || !p->IsConnected()) return -1;
    int slot=p->GetPlayerSlot();
    return slot>=0 && slot<MAX_PLAYERS ? slot : -1;
}
static int Reward(CCSPlayerController* p,int amount)
{
    const int slot=Slot(p);
    if (slot<0 || amount<=0 || !p->m_pInGameMoneyServices) return 0;
    int before=p->m_pInGameMoneyServices->m_iAccount;
    int after=std::clamp(before+amount,0,zmms_money_cap.Get());
    int earned=std::max(0,after-before);
    p->m_pInGameMoneyServices->m_iAccount=after;
    g_round[slot].earnings+=earned;
    return earned;
}
void ZMMS_ResetRound() { for(auto& state:g_round) state={}; }
void ZMMS_ResetClient(int slot) { if(slot>=0 && slot<MAX_PLAYERS) g_round[slot]={}; }
void ZMMS_RecordInfection(CCSPlayerController* attacker,int reward)
{
    int slot=Slot(attacker);
    if(slot>=0) {g_round[slot].infections++;g_round[slot].earnings+=std::max(0,reward);}
}
int ZMMS_RewardInfection(CCSPlayerController* attacker,int amount)
{
    if(Slot(attacker)<0 || !attacker->m_pInGameMoneyServices) return 0;
    const int earned=Reward(attacker,amount);
    ZMMS_RecordInfection(attacker,earned);
    return earned;
}
void ZMMS_RewardMother(CCSPlayerController* p)
{
    int earned=Reward(p,zmms_mother_reward.Get());
    if(earned>0) ClientPrint(p,HUD_PRINTTALK,ZM_PREFIX "First infected bonus: \x04$%d\x01.",earned);
}
void ZMMS_RewardHumanDamage(CCSPlayerController* p,float damage,float scale)
{
    if(Slot(p)<0 || p->m_iTeamNum()!=CS_TEAM_CT || damage<=0) return;
    const float appliedScale = scale > 0.0f ? scale : zmms_damage_reward_scale.Get();
    // Accumulate fractional credits across hits: at 0.001 dollars/damage,
    // a 40-damage bullet is worth $0.04, paid after 1,000 total damage.
    const int slot=Slot(p);
    if(slot<0)return;
    auto& account=g_round[slot];
    account.damageMoneyRemainder+=damage*appliedScale;
    const int whole=std::clamp(static_cast<int>(account.damageMoneyRemainder),0,60);
    if(whole>0)
    {
        Reward(p,whole);
        account.damageMoneyRemainder-=whole;
    }
}
void ZMMS_RewardKill(IGameEvent* event)
{
    if(!event || event->GetBool("infected")) return;
    auto* victim=static_cast<CCSPlayerController*>(event->GetPlayerController("userid"));
    auto* killer=static_cast<CCSPlayerController*>(event->GetPlayerController("attacker"));
    if(Slot(killer)<0 || !victim || victim==killer || killer->m_iTeamNum()!=CS_TEAM_CT || victim->m_iTeamNum()!=CS_TEAM_T) return;
    g_round[killer->GetPlayerSlot()].kills++;
    int earned=Reward(killer,zmms_kill_reward.Get());
    if(earned>0) ClientPrint(killer,HUD_PRINTTALK,ZM_PREFIX "Zombie eliminated! Reward: \x04$%d\x01.",earned);
}
void ZMMS_RewardRound(int winner)
{
    if((winner!=CS_TEAM_CT && winner!=CS_TEAM_T)||!GetGlobals()) return;
    for(int i=0;i<GetGlobals()->maxClients;i++)
    {
        auto* p=CCSPlayerController::FromSlot(i);
        if(Slot(p)<0 || p->m_iTeamNum()!=winner) continue;
        auto* pawn=p->GetPlayerPawn();
        if(!pawn || !pawn->IsAlive()) continue;
        int cash=Reward(p,zmms_win_reward.Get());
        if(cash>0) ClientPrint(p,HUD_PRINTTALK,ZM_PREFIX "Victory bonus: \x04$%d\x01.",cash);
    }
}
static void AliveCounts(int& humans,int& zombies)
{
    humans=zombies=0;
    if(!GetGlobals()) return;
    for(int i=0;i<GetGlobals()->maxClients;i++)
    {
        auto* p=CCSPlayerController::FromSlot(i);
        if(Slot(p)<0 || !p->GetPlayerPawn() || !p->GetPlayerPawn()->IsAlive()) continue;
        if(p->m_iTeamNum()==CS_TEAM_CT) humans++;
        else if(p->m_iTeamNum()==CS_TEAM_T) zombies++;
    }
}
void ZMMS_StartStatusHud()
{
    // Uses the same engine HUD channel as the V3 infection/winner announcements.
    // Sending one short message every 9s avoids excessive survival panel overlays.
    CTimer::Create(6.f,TIMERFLAG_MAP|TIMERFLAG_ROUND,[](){
        if(!g_cvarZMEnable.Get() || g_ZMRoundState!=EZMRoundState::POST_INFECTION) return -1.f;
        if(zmms_hud_enabled.Get() && !g_cvarZMNightfallWorkshop.Get())
        {
            int humans=0,zombies=0;AliveCounts(humans,zombies);
            if(humans+zombies>=2)
                SendHudMessageAll(3,EHudPriority::InfectionCountdown,
                    "<span color='#BFFBFF'>Humans: %d</span>  <span color='#FF5555'>Zombies: %d</span>",humans,zombies);
        }
        return zmms_hud_interval.Get();
    });
}
static void AbilitySpeed(CCSPlayerController* p,CCSPlayerPawn* pawn,ZEPlayer* ze,float multiplier,float seconds)
{
    const float before=ze->GetMaxSpeed();
    const float boosted=before*multiplier;
    ze->SetMaxSpeed(boosted);
    CHandle<CCSPlayerController> controller=p->GetHandle();
    CHandle<CCSPlayerPawn> body=pawn->GetHandle();
    CTimer::Create(seconds,TIMERFLAG_MAP|TIMERFLAG_ROUND,[controller,body,before,boosted](){
        auto* p=controller.Get();
        auto* pawn=body.Get();
        if(p && pawn && p->GetPlayerPawn()==pawn && pawn->IsAlive() && p->m_iTeamNum()==CS_TEAM_T)
        {
            ZEPlayer* ze=p->GetZEPlayer();
            if(ze && ze->IsInfected() && std::fabs(ze->GetMaxSpeed()-boosted)<0.01f) ze->SetMaxSpeed(before);
        }
        return -1.f;
    });
}
void ZMMS_UseAbility(CCSPlayerController* p)
{
    int slot=Slot(p);
    if(slot<0) return;
    if(!g_cvarZMEnable.Get() || g_ZMRoundState!=EZMRoundState::POST_INFECTION || p->m_iTeamNum()!=CS_TEAM_T)
    {
        ClientPrint(p,HUD_PRINTTALK,ZM_PREFIX "Only infected zombies can use class abilities.");
        return;
    }
    auto* pawn=p->GetPlayerPawn();
    auto* ze=p->GetZEPlayer();
    if(!pawn || !pawn->IsAlive() || !ze || !ze->IsInfected()) return;
    auto cls=ze->GetActiveZRClass();
    if(!cls || cls->iTeam!=CS_TEAM_T) return;
    float now=g_flUniversalTime;
    if(g_round[slot].nextAbility>now)
    {
        ClientPrint(p,HUD_PRINTTALK,ZM_PREFIX "Ability cooldown: %d seconds.",
            static_cast<int>(std::ceil(g_round[slot].nextAbility-now)));
        return;
    }
    const char* name=cls->szClassName.c_str();
    if((!V_stricmp(name,"Runner") || !V_stricmp(name,"NightStalker")))
    {
        AbilitySpeed(p,pawn,ze,1.30f,6.f);
        ClientPrint(p,HUD_PRINTTALK,ZM_PREFIX "Runner: \x04Sprint\x01 for 6 seconds.");
    }
    else if((!V_stricmp(name,"Tank") || !V_stricmp(name,"Bulwark")))
    {
        pawn->m_iMaxHealth=std::min(7100,pawn->m_iMaxHealth()+450);
        pawn->m_iHealth=std::min(pawn->m_iMaxHealth(),pawn->m_iHealth()+450);
        ClientPrint(p,HUD_PRINTTALK,ZM_PREFIX "Bulwark: \x04""Fortify\x01 (+450 HP).");
    }
    else if((!V_stricmp(name,"Leaper") || !V_stricmp(name,"Wraith")))
    {
        pawn->SetGravityScale(0.45f);
        CHandle<CCSPlayerPawn> body=pawn->GetHandle();
        CHandle<CCSPlayerController> controller=p->GetHandle();
        const float originalGravity=cls->flGravity;
        CTimer::Create(7.f,TIMERFLAG_MAP|TIMERFLAG_ROUND,[body,controller,originalGravity](){
            auto* p=controller.Get();auto* pawn=body.Get();
            if(p && pawn && p->GetPlayerPawn()==pawn && pawn->IsAlive() && p->m_iTeamNum()==CS_TEAM_T)
            {
                ZEPlayer* ze=p->GetZEPlayer();
                if(ze && ze->IsInfected()) pawn->SetGravityScale(originalGravity);
            }
            return -1.f;
        });
        ClientPrint(p,HUD_PRINTTALK,ZM_PREFIX "Leaper: \x04Super Jump\x01 for 7 seconds.");
    }
    else if((!V_stricmp(name,"Regenerator") || !V_stricmp(name,"Plaguebearer")))
    {
        if(pawn->m_iHealth()>=pawn->m_iMaxHealth())
        {
            ClientPrint(p,HUD_PRINTTALK,ZM_PREFIX "Health already full.");return;
        }
        CHandle<CCSPlayerPawn> body=pawn->GetHandle();
        CHandle<CCSPlayerController> controller=p->GetHandle();
        CTimer::Create(1.f,TIMERFLAG_MAP|TIMERFLAG_ROUND,[body,controller,seconds=7]() mutable {
            auto* p=controller.Get();auto* pawn=body.Get();
            if(!p || !pawn || p->GetPlayerPawn()!=pawn || !pawn->IsAlive() || pawn->m_iTeamNum()!=CS_TEAM_T || seconds--<=0) return -1.f;
            pawn->m_iHealth=std::min(pawn->m_iMaxHealth(),pawn->m_iHealth()+350);
            return seconds>0 ? 1.f : -1.f;
        });
        ClientPrint(p,HUD_PRINTTALK,ZM_PREFIX "Regenerator: \x04Healing\x01 for 7 seconds.");
    }
    else if((!V_stricmp(name,"Brute") || !V_stricmp(name,"Berserker")))
    {
        AbilitySpeed(p,pawn,ze,1.22f,6.f);
        ClientPrint(p,HUD_PRINTTALK,ZM_PREFIX "Brute: \x04Rampage\x01 for 6 seconds.");
    }
    else
    {
        AbilitySpeed(p,pawn,ze,1.15f,5.f);
        ClientPrint(p,HUD_PRINTTALK,ZM_PREFIX "Zombie: \x04Rage\x01 for 5 seconds.");
    }
    g_round[slot].nextAbility=now+zmms_ability_cooldown.Get();
}
static void Stats(CCSPlayerController* p)
{
    int slot=Slot(p);if(slot<0) return;
    int h=0,z=0;AliveCounts(h,z);
    int cash=p->m_pInGameMoneyServices?static_cast<int>(p->m_pInGameMoneyServices->m_iAccount):0;
    ClientPrint(p,HUD_PRINTTALK,ZM_PREFIX "Money: \x04$%d\x01 | Infection: %d | Zombie kills: %d | Earned: $%d.",
        cash,g_round[slot].infections,g_round[slot].kills,g_round[slot].earnings);
    ClientPrint(p,HUD_PRINTTALK,ZM_PREFIX "Alive: %d humans / %d zombies.",h,z);
}
CON_COMMAND_CHAT(ability,"- Use your class ability") {ZMMS_UseAbility(player);}
CON_COMMAND_CHAT(zability,"- Use your zombie class ability") {ZMMS_UseAbility(player);}
CON_COMMAND_CHAT(zmstats,"- ZombieMod player stats") {Stats(player);}
CON_COMMAND_CHAT(zmstatus,"- ZombieMod alive team counts") {Stats(player);}
CON_COMMAND_CHAT(zmeconomy,"- How to earn ZombieMod money")
{
    if(Slot(player)<0 || !g_cvarZMEnable.Get()) return;
    ClientPrint(player,HUD_PRINTTALK,ZM_PREFIX "Damage and eliminate zombies, infect humans or survive a winning round to earn money.");
    ClientPrint(player,HUD_PRINTTALK,ZM_PREFIX "Mother bonus: $%d | Kill: $%d | Victory: $%d.",
        zmms_mother_reward.Get(),zmms_kill_reward.Get(),zmms_win_reward.Get());
}
CON_COMMAND_CHAT(zhelp,"- ZM.MS player commands")
{
    if(Slot(player)<0 || !g_cvarZMEnable.Get()) return;
    ClientPrint(player,HUD_PRINTTALK,ZM_PREFIX "!zmenu !itemshop !guns !pistols !zombieclass !ability !zmstats !zmeconomy");
}
