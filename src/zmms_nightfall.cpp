// ZM.MS V5 NIGHTFALL WORKSHOP UI
// Based on CS2Fixes API18 custom_hud_layout. All purchases/class choices
// are routed back into the existing ZombieMod handlers (server-authoritative).
#include "zmms_nightfall.h"
#include "zombiemod.h"
#include "zombiereborn.h"
#include "ctimer.h"
#include "playermanager.h"
#include "entity/customhudlayout.h"
#include "entity/services.h"
#include "utils/weapon.h"
#include "entities.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// The class manager is owned by ZombieMod and persists between map changes.
extern CZRPlayerClassManager* g_pZRPlayerClassManager;

CConVar<bool> g_cvarZMNightfallEnabled(
    "zmms_nightfall_enabled", FCVAR_NONE,
    "Enable the native ZM.MS Nightfall Workshop menu and HUD (requires Workshop addon)", true);

CConVar<bool> g_cvarZMNightfallKeyboard(
    "zmms_nightfall_keyboard", FCVAR_NONE,
    "Use W/S/E/A/D/R to control the Nightfall menu", true);

namespace {
constexpr int Rows = 4;
constexpr int Slots = MAX_PLAYERS;
constexpr float InputInterval = 0.10f;
CHandle<CCSCustomHudLayout> s_layout;
struct PlayerUi {
    bool open = false;
    int page = 0;
    int selected = 0;
    uint64 lastButtons = 0;
    float infectedUntil = 0.0f;
    float takenUntil = 0.0f;
    float dealtUntil = 0.0f;
    int taken = 0;
    int dealt = 0;
};
std::array<PlayerUi, Slots> s_state{};
int s_countdown = -1;
int s_roundWinner = 0;
float s_winnerUntil = 0.0f;
bool s_timerInstalled = false;
float s_nextStatusUpdate = 0.0f;

bool Valid(CCSPlayerController* p) {
    return g_cvarZMEnable.Get() && p && p->IsConnected();
}
int Slot(CCSPlayerController* p) {
    if (!Valid(p)) return -1;
    int n = p->GetPlayerSlot();
    return (n >= 0 && n < Slots) ? n : -1;
}
void RefreshOverlay(CCSPlayerController* p);
void DrawNightfallMenu(CCSPlayerController* p);
void Poll();

CCSCustomHudLayout* Layout() {
    if (!g_cvarZMNightfallEnabled.Get() || !g_pEntitySystem) return nullptr;
    auto* hud = s_layout.Get();
    if (!hud) {
        hud = CCSCustomHudLayout::Create("zm_ms/nightfall_menu", "ZM_MS_NIGHTFALL");
        if (!hud) return nullptr;
        s_layout = hud->GetHandle();
        // Keyboard is primary, but the existing button IDs remain compatible.
        hud->SetClickCallback([](CCSPlayerController* p, CCSCustomHudLayout*,
                                 const std::string& button) {
            int slot = Slot(p);
            if (slot < 0 || !s_state[slot].open) return;
            if (button == "BtnClose" || button == "BtnBackdrop") {
                ZMNF_Close(p);
                return;
            }
            if (button == "BtnMain") {
                ZMNF_ShowPage(p, p->m_iTeamNum() == CS_TEAM_T ? 2 : 1);
                return;
            }
            if (button == "BtnBack") {
                ZMNF_ShowPage(p, p->m_iTeamNum() == CS_TEAM_T ? 2 : 1);
                return;
            }
            if (button == "BtnPageNext" || button == "BtnPagePrev") {
                int dir = button == "BtnPageNext" ? Rows : -Rows;
                s_state[slot].selected = std::max(0, s_state[slot].selected + dir);
                DrawNightfallMenu(p);
                return;
            }
            const std::string prefix = "OptionButton";
            if (button.rfind(prefix, 0) == 0) {
                int n = 0;
                try { n = std::stoi(button.substr(prefix.size())); } catch (...) { return; }
                if (n < 1 || n > Rows) return;
                int selection = (s_state[slot].selected / Rows) * Rows + n - 1;
                ZM_MenuSelectNative(p, selection + 1);
                DrawNightfallMenu(p);
            }
        });
    }
    if (!s_timerInstalled) {
        s_timerInstalled = true;
        CTimer::Create(InputInterval, TIMERFLAG_NONE, []() {
            Poll();
            return InputInterval;
        });
    }
    return hud;
}

std::string PageName(int page) {
    switch (page) {
        case 1: case 2: return "ZM.MS MENU";
        case 3: return "RIFLE MENU";
        case 4: return "PISTOL MENU";
        case 5: return "HUMAN ITEMS";
        case 6: return "ZOMBIE ITEMS";
        case 7: return "ZOMBIE CLASSES";
        default: return "ZM.MS MENU";
    }
}
std::vector<std::string> Entries(CCSPlayerController* p, int page) {
    switch (page) {
        case 1: return {"GUNS MENU", "PISTOLS", "HUMAN ITEMS", "ZOMBIE CLASS"};
        case 2: return {"ZOMBIE ITEMS", "ZOMBIE CLASSES", "CLASS ABILITY"};
        case 5: return {"HE GRENADE  |  $300", "FIRE GRENADE  |  $400",
                        "MEDKIT  +50 HP  |  $1200", "ARMOR  |  $650"};
        case 6: return {"+2500 HP  |  $1200", "+5000 HP  |  $2200",
                        "RAGE  +15% SPEED  |  $2500"};
        case 3: case 4: {
            const char* guns[] = {
                "weapon_ak47", "weapon_m4a1", "weapon_m4a1_silencer", "weapon_awp",
                "weapon_p90", "weapon_xm1014", "weapon_mp9", "weapon_negev"
            };
            const char* pistols[] = {
                "weapon_deagle", "weapon_usp_silencer", "weapon_glock",
                "weapon_p250", "weapon_fiveseven", "weapon_tec9"
            };
            std::vector<std::string> out;
            const int count = page == 3 ? 8 : 6;
            for (int i = 0; i < count; ++i) {
                const char* classname = page == 3 ? guns[i] : pistols[i];
                const WeaponInfo_t* w = FindWeaponInfoByClass(classname);
                out.emplace_back(std::string(w && w->m_pName ? w->m_pName : classname) +
                                  "  |  $" + std::to_string(w ? w->m_nPrice : 0));
            }
            return out;
        }
        case 7: {
            std::vector<std::string> out;
            if (!g_pZRPlayerClassManager) return out;
            std::vector<std::shared_ptr<ZRClass>> classes;
            g_pZRPlayerClassManager->GetZRClassList(CS_TEAM_T, classes, p);
            for (auto& cls : classes) {
                if (!cls || !cls->bEnabled ||
                    !V_stricmp(cls->szClassName.c_str(), "MotherZombie")) continue;
                if (out.size() >= 8) break;
                out.push_back(cls->szClassName + "  |  " +
                              std::to_string(cls->iHealth) + " HP");
            }
            return out;
        }
        default: return {};
    }
}
void Set(CCSCustomHudLayout* hud, CCSPlayerController* p,
         const std::string& panel, const std::string& var, const std::string& val) {
    hud->SetDialogVariableString(panel, var, val, p);
}
void DrawNightfallMenu(CCSPlayerController* p) {
    const int slot = Slot(p);
    CCSCustomHudLayout* hud = Layout();
    if (slot < 0 || !hud || !s_state[slot].open) return;
    auto& st = s_state[slot];
    const auto items = Entries(p, st.page);
    int pages = std::max(1, static_cast<int>((items.size() + Rows - 1) / Rows));
    st.selected = std::clamp(st.selected, 0, std::max(0, static_cast<int>(items.size()) - 1));
    int pageIndex = st.selected / Rows;
    Set(hud, p, "PageTitle", "pageTitle",
        PageName(st.page) + "  -  " + std::to_string(pageIndex + 1) +
        "/" + std::to_string(pages));
    for (int i = 0; i < Rows; ++i) {
        int n = i + 1;
        int index = pageIndex * Rows + i;
        const bool shown = index < static_cast<int>(items.size());
        std::string label = shown ? items[index] : "";
        auto at = label.find("  |  ");
        std::string price = "";
        if (at != std::string::npos) {
            price = label.substr(at + 5);
            label.resize(at);
        }
        std::string id = "OptionButton" + std::to_string(n);
        std::string suffix = std::to_string(n);
        Set(hud, p, "OptionText" + suffix, "optionText" + suffix, label);
        Set(hud, p, "OptionPrice" + suffix, "optionPrice" + suffix, price);
        hud->SetHasClass(id, "hidden", !shown, p);
        hud->SetHasClass(id, "selected", shown && index == st.selected, p);
    }
    hud->SetHasClass("MenuRoot", "opened", true, p);
    hud->SetHasClass("NightfallScreen", "menu-open", true, p);
    hud->SetInputCaptureEnabled(false, p); // W/S/A/D/E/R are game-button edges.
    RefreshOverlay(p);
}
void RefreshOverlay(CCSPlayerController* p) {
    int slot = Slot(p);
    auto* hud = s_layout.Get();
    if (slot < 0 || !hud) return;
    const auto& st = s_state[slot];
    const bool hide = st.open;
    float now = g_flUniversalTime;
    const bool isWinner = s_roundWinner != 0 && now < s_winnerUntil;
    const bool showCountdown = !hide && !isWinner &&
        g_ZMRoundState == EZMRoundState::ROUND_START && s_countdown > 0;
    hud->SetHasClass("CompactCountdownRoot", "visible", showCountdown, p);
    if (showCountdown)
        Set(hud, p, "CompactCountdownText", "compactCountdown",
            "INFECTION IN " + std::to_string(s_countdown) + "s");
    const bool notice = !hide && !isWinner && st.infectedUntil > now;
    hud->SetHasClass("InfectionNoticeRoot", "visible", notice, p);
    if (notice)
        Set(hud, p, "InfectionNoticeText", "infectionNotice", "YOU ARE INFECTED");
    hud->SetHasClass("RoundResultRoot", "visible", !hide && isWinner, p);
    if (!hide && isWinner)
        Set(hud, p, "RoundResultText", "roundResult",
            s_roundWinner == CS_TEAM_T ? "ZOMBIES WON!" :
            s_roundWinner == CS_TEAM_CT ? "HUMANS WON!" : "ROUND ENDED");
    auto* pawn = p->GetPlayerPawn();
    const bool zombie = pawn && pawn->IsAlive() && p->m_iTeamNum() == CS_TEAM_T;
    hud->SetHasClass("ZombieHealthRoot", "visible", !hide && zombie, p);
    if (zombie && !hide) {
        int maximum = std::max(1, static_cast<int>(pawn->m_iMaxHealth()));
        int current = std::clamp(static_cast<int>(pawn->m_iHealth()), 0, maximum);
        int pct = current * 100 / maximum;
        Set(hud, p, "ZombieHealthValue", "healthValue",
            std::to_string(current) + " / " + std::to_string(maximum));
        Set(hud, p, "ZombieHealthDamage", "healthDamage",
            st.takenUntil > now ? "-" + std::to_string(st.taken) : "");
        hud->SetHasClass("ZombieHealthFill", "hp-green", pct > 65, p);
        hud->SetHasClass("ZombieHealthFill", "hp-yellow", pct <= 65 && pct > 30, p);
        hud->SetHasClass("ZombieHealthFill", "hp-red", pct <= 30, p);
        int tenth = std::clamp((pct + 9) / 10, 0, 10);
        for (int i = 0; i <= 10; i++)
            hud->SetHasClass("ZombieHealthFill",
                "fill-" + std::to_string(i * 10), tenth == i, p);
    }
    bool damagePopup = !hide && !isWinner && st.dealtUntil > now;
    hud->SetHasClass("ZombieDamagePopup", "visible", damagePopup, p);
    if (damagePopup)
        Set(hud, p, "ZombieDamagePopupText", "damagePopup",
            "-" + std::to_string(st.dealt));
}
void Poll() {
    if (!g_cvarZMNightfallEnabled.Get() || !g_cvarZMEnable.Get() ||
        !GetGlobals() || !s_layout.Get()) return;
    const float now = g_flUniversalTime;
    for (int i = 0; i < std::min(GetGlobals()->maxClients, Slots); ++i) {
        auto* p = CCSPlayerController::FromSlot(i);
        if (!Valid(p)) {
            s_state[i] = {};
            continue;
        }
        auto& st = s_state[i];
        auto* pawn = p->GetPlayerPawn();
        if (st.open && g_cvarZMNightfallKeyboard.Get() && pawn) {
            auto* movement = pawn->m_pMovementServices();
            if (movement) {
                const auto* states = movement->m_nButtons().m_pButtonStates();
                if (states) {
                    const uint64 held = states[0];
                    const uint64 edges = held & ~st.lastButtons;
                    st.lastButtons = held;
                    if (edges & IN_RELOAD) {
                        ZMNF_Close(p);
                    } else if (edges & IN_USE) {
                        int selected = st.selected + 1;
                        ZM_MenuSelectNative(p, selected);
                        if (st.open) DrawNightfallMenu(p);
                    } else {
                        auto items = Entries(p, st.page);
                        int count = static_cast<int>(items.size());
                        if (count > 0) {
                            const int first = (st.selected / Rows) * Rows;
                            const int last = std::min(count - 1, first + Rows - 1);
                            int old = st.selected;
                            if (edges & IN_FORWARD) st.selected = st.selected <= first ? last : st.selected - 1;
                            else if (edges & IN_BACK) st.selected = st.selected >= last ? first : st.selected + 1;
                            else if (edges & IN_MOVELEFT) st.selected = std::max(0, first - Rows);
                            else if (edges & IN_MOVERIGHT) st.selected = std::min(count - 1, first + Rows);
                            if (old != st.selected) DrawNightfallMenu(p);
                        }
                    }
                }
            }
        }
        if (now >= s_nextStatusUpdate) RefreshOverlay(p);
    }
    if (now >= s_nextStatusUpdate) s_nextStatusUpdate = now + 0.25f;
}
} // namespace

bool ZMNF_IsEnabled() { return g_cvarZMNightfallEnabled.Get(); }
bool ZMNF_IsOpen(CCSPlayerController* p) {
    int slot = Slot(p);
    return slot >= 0 && s_state[slot].open;
}
bool ZMNF_ShowPage(CCSPlayerController* p, int page) {
    int slot = Slot(p);
    if (slot < 0 || page < 1 || page > 7 || !Layout()) return false;
    auto& st = s_state[slot];
    if (!st.open || st.page != page) st.selected = 0;
    st.page = page;
    st.open = true;
    st.lastButtons = 0;
    if (auto* pawn = p->GetPlayerPawn()) {
        if (auto* movement = pawn->m_pMovementServices()) {
            const auto* buttons = movement->m_nButtons().m_pButtonStates();
            if (buttons) st.lastButtons = buttons[0];
        }
    }
    DrawNightfallMenu(p);
    return true;
}
void ZMNF_Close(CCSPlayerController* p) {
    int slot = Slot(p);
    if (slot < 0) return;
    s_state[slot].open = false;
    s_state[slot].page = 0;
    s_state[slot].selected = 0;
    if (auto* hud = s_layout.Get()) {
        hud->SetHasClass("MenuRoot", "opened", false, p);
        hud->SetHasClass("NightfallScreen", "menu-open", false, p);
        hud->SetInputCaptureEnabled(false, p);
        RefreshOverlay(p);
    }
}
bool ZMNF_ToggleMenu(CCSPlayerController* p) {
    if (!ZMNF_IsEnabled() || Slot(p) < 0) return false;
    if (ZMNF_IsOpen(p)) ZMNF_Close(p);
    else ZM_NightfallOpenMain(p);
    return true;
}
void ZMNF_Countdown(int seconds) {
    s_countdown = seconds;
    if (!g_cvarZMNightfallEnabled.Get() || !GetGlobals()) return;
    if (!Layout()) return;
    for (int i = 0; i < std::min(GetGlobals()->maxClients, Slots); ++i)
        if (auto* p = CCSPlayerController::FromSlot(i); Valid(p)) RefreshOverlay(p);
}
void ZMNF_Infected(CCSPlayerController* p) {
    int slot = Slot(p);
    if (slot < 0) return;
    s_state[slot].infectedUntil = g_flUniversalTime + 3.0f;
    s_countdown = -1;
    if (s_state[slot].open) {
        ZM_NightfallOpenMain(p);
    } else {
        RefreshOverlay(p);
    }
}
void ZMNF_Hit(CCSPlayerController* zombie, CCSPlayerController* attacker, int damage) {
    if (damage <= 0 || damage > 100000) return;
    const float now = g_flUniversalTime;
    int zSlot = Slot(zombie);
    if (zSlot >= 0 && zombie->m_iTeamNum() == CS_TEAM_T) {
        s_state[zSlot].taken = damage;
        s_state[zSlot].takenUntil = now + 1.2f;
    }
    int aSlot = Slot(attacker);
    if (aSlot >= 0 && attacker->m_iTeamNum() == CS_TEAM_CT &&
        zombie && zombie->m_iTeamNum() == CS_TEAM_T) {
        s_state[aSlot].dealt = damage;
        s_state[aSlot].dealtUntil = now + 0.8f;
    }
}
void ZMNF_RoundWinner(int team) {
    s_roundWinner = team;
    s_winnerUntil = g_flUniversalTime + 5.0f;
    s_countdown = -1;
}
void ZMNF_ResetRound() {
    s_roundWinner = 0;
    s_winnerUntil = 0;
    s_countdown = -1;
    for (auto& st : s_state) {
        st.infectedUntil = st.takenUntil = st.dealtUntil = 0;
        st.open = false;
        st.selected = 0;
    }
    if (auto* hud = s_layout.Get()) {
        if (GetGlobals()) for (int i = 0; i < std::min(GetGlobals()->maxClients, Slots); ++i) {
            auto* p = CCSPlayerController::FromSlot(i);
            if (!Valid(p)) continue;
            hud->SetHasClass("MenuRoot", "opened", false, p);
            hud->SetHasClass("NightfallScreen", "menu-open", false, p);
            hud->SetInputCaptureEnabled(false, p);
            RefreshOverlay(p);
        }
    }
}
