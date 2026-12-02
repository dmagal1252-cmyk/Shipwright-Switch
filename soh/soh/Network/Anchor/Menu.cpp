#include <ship/Context.h>

#include "Anchor.h"
#include "AnchorServer.h"
#include "Coop.h"
#include "soh/SohGui/SohGui.hpp"
#include "soh/SohGui/SohMenu.h"
#include "soh/util.h"
#include "soh/SohGui/UIWidgets.hpp"

namespace SohGui {
extern std::shared_ptr<SohMenu> mSohMenu;
extern std::shared_ptr<AnchorRoomWindow> mAnchorRoomWindow;
} // namespace SohGui

static const char* pvpModes[3] = { "Off", "On", "On + Friendly Fire" };
static std::vector<const char*> teleportModes = { "None", "Team Only", "All" };
static std::vector<const char*> showLocationsModes = { "None", "Team Only", "All" };
static std::vector<const char*> healthModes = { "Independent", "Shared damage & healing",
                                                  "Shared death (team fails when one hits 0)" };
// Order must match HeartsButton in Coop.cpp
static std::vector<const char*> heartsButtons = { "L3 (press the left stick)", "R3 (press the right stick)",
                                                  "Back / Select",             "D-Pad Up",
                                                  "D-Pad Down",                "Keyboard: H",
                                                  "Always shown" };

void AnchorMainMenu(WidgetInfo& info) {
    auto anchor = Anchor::Instance;

    std::string host = CVarGetString(CVAR_REMOTE_ANCHOR("Host"), "anchor.hm64.org");
    uint16_t port = CVarGetInteger(CVAR_REMOTE_ANCHOR("Port"), 43383);
    std::string anchorTeamId = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    std::string anchorRoomId = CVarGetString(CVAR_REMOTE_ANCHOR("RoomId"), "");
    std::string anchorName = CVarGetString(CVAR_REMOTE_ANCHOR("Name"), "");
    bool isFormValid = !SohUtils::IsStringEmpty(host) && port > 1024 && port < 65535 &&
                       !SohUtils::IsStringEmpty(anchorRoomId) && !SohUtils::IsStringEmpty(anchorName);

    // ---- Hospedar neste aparelho (servidor embutido) ----
    auto& hostServer = AnchorServer::Get();
    ImGui::SeparatorText("Host a Room on This Device");
    if (hostServer.IsRunning()) {
        ImGui::Text("%s Hosting on port %u (%d online)", ICON_FA_CHECK, (unsigned)hostServer.GetPort(),
                    hostServer.GetOnlineCount());
        std::vector<std::string> addrs = AnchorServer::GetLocalAddresses();
        if (addrs.empty()) {
            ImGui::TextWrapped("Other devices: set Host to this device's Wi-Fi IP address.");
        } else {
            for (const auto& a : addrs) {
                ImGui::Text("Other devices: Host = %s", a.c_str());
            }
        }
        UIWidgets::PushStyleButton(UIWidgets::ColorValues.at(UIWidgets::Colors::Red));
        if (ImGui::Button("Stop Hosting", ImVec2(-1.0f, 0.0f))) {
            if (anchor->isEnabled && host == "127.0.0.1") {
                CVarClear(CVAR_REMOTE_ANCHOR("Enabled"));
                Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
                anchor->Disable();
            }
            hostServer.Stop();
        }
        UIWidgets::PopStyleButton();
    } else {
        ImGui::BeginDisabled(anchor->isEnabled);
        UIWidgets::PushStyleButton(THEME_COLOR);
        if (ImGui::Button("Start Hosting", ImVec2(-1.0f, 0.0f))) {
            if (hostServer.Start(port)) {
                // Este aparelho tambem joga: conecta no proprio servidor.
                CVarSetString(CVAR_REMOTE_ANCHOR("Host"), "127.0.0.1");
                host = "127.0.0.1";
                if (!SohUtils::IsStringEmpty(anchorRoomId) && !SohUtils::IsStringEmpty(anchorName) && port > 1024 &&
                    port < 65535) {
                    CVarSetInteger(CVAR_REMOTE_ANCHOR("Enabled"), 1);
                    Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
                    anchor->Enable();
                } else {
                    Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
                }
            }
        }
        UIWidgets::PopStyleButton();
        UIWidgets::Tooltip("Runs the Anchor server inside this game, so other devices (PC, Android, Switch) can "
                           "connect to this one. Uses the Port below. Fill in Name and Room ID first.");
        ImGui::EndDisabled();
        std::string hostError = hostServer.GetLastError();
        if (!hostError.empty()) {
            ImGui::TextWrapped("Could not start: %s", hostError.c_str());
        }
    }
    ImGui::Spacing();

    ImGui::SeparatorText("Connection Settings");

    ImGui::BeginDisabled(anchor->isEnabled);
    ImGui::Text("Host & Port");
    if (UIWidgets::InputString("##Host", &host,
                               UIWidgets::InputOptions()
                                   .Size(ImGui::GetContentRegionAvail() -
                                         ImVec2((ImGui::GetFontSize() * 5 + ImGui::GetStyle().ItemSpacing.x), 0))
                                   .Color(THEME_COLOR))) {
        CVarSetString(CVAR_REMOTE_ANCHOR("Host"), host.c_str());
        Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
    }

    ImGui::SameLine();
    UIWidgets::PushStyleInput(THEME_COLOR);
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 5);
    if (ImGui::InputScalar("##Port", ImGuiDataType_U16, &port)) {
        CVarSetInteger(CVAR_REMOTE_ANCHOR("Port"), port);
        Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
    }
    UIWidgets::PopStyleInput();

    ImGui::Text("Name & Color");
    static Color_RGBA8 defaultColor = { 100, 255, 100, 255 };
    UIWidgets::CVarColorPicker("##Color", CVAR_REMOTE_ANCHOR("Color"), defaultColor);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    if (UIWidgets::InputString("##Name", &anchorName, UIWidgets::InputOptions().Color(THEME_COLOR))) {
        CVarSetString(CVAR_REMOTE_ANCHOR("Name"), anchorName.c_str());
        Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
    }
    ImGui::Text("Room ID");
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    if (UIWidgets::InputString("##RoomId", &anchorRoomId,
                               UIWidgets::InputOptions().IsSecret(anchor->isEnabled).Color(THEME_COLOR))) {
        CVarSetString(CVAR_REMOTE_ANCHOR("RoomId"), anchorRoomId.c_str());
        Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
    }
    ImGui::Text("Team ID (Items & Flags Shared)");
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    if (UIWidgets::InputString("##TeamId", &anchorTeamId, UIWidgets::InputOptions().Color(THEME_COLOR))) {
        CVarSetString(CVAR_REMOTE_ANCHOR("TeamId"), anchorTeamId.c_str());
        Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
    }
    ImGui::Spacing();

    if (UIWidgets::Button("Restore Defaults", UIWidgets::ButtonOptions()
                                                  .Size(ImVec2(ImGui::GetContentRegionAvail().x / 2, 0))
                                                  .Color(UIWidgets::Colors::Red))) {
        CVarSetString(CVAR_REMOTE_ANCHOR("Host"), "anchor.hm64.org");
        CVarSetInteger(CVAR_REMOTE_ANCHOR("Port"), 43383);
        CVarSetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
        CVarSetString(CVAR_REMOTE_ANCHOR("RoomId"), "");
        CVarSetString(CVAR_REMOTE_ANCHOR("Name"), "");
        Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
    }

    ImGui::SameLine();

    if (UIWidgets::Button("Global Room", UIWidgets::ButtonOptions()
                                             .Color(UIWidgets::Colors::Blue)
                                             .Tooltip("Always-online public room so you don't have to experience "
                                                      "Hyrule alone. PVP and syncing are disabled."))) {
        CVarSetString(CVAR_REMOTE_ANCHOR("Host"), "anchor.hm64.org");
        CVarSetInteger(CVAR_REMOTE_ANCHOR("Port"), 43383);
        CVarSetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
        CVarSetString(CVAR_REMOTE_ANCHOR("RoomId"), "soh-global");
        Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
    }

    ImGui::EndDisabled();

    ImGui::Spacing();

    ImGui::BeginDisabled(!isFormValid);
    const char* buttonLabel = anchor->isEnabled ? "Disable" : "Enable";
    UIWidgets::PushStyleButton(anchor->isEnabled ? UIWidgets::ColorValues.at(UIWidgets::Colors::Red)
                                                 : UIWidgets::ColorValues.at(UIWidgets::Colors::Green));
    if (ImGui::Button(buttonLabel, ImVec2(-1.0f, 0.0f))) {
        if (anchor->isEnabled) {
            CVarClear(CVAR_REMOTE_ANCHOR("Enabled"));
            Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
            anchor->Disable();
        } else {
            CVarSetInteger(CVAR_REMOTE_ANCHOR("Enabled"), 1);
            Ship::Context::GetRawInstance()->GetWindow()->GetGui()->SaveConsoleVariablesNextFrame();
            anchor->Enable();
        }
    }
    UIWidgets::PopStyleButton();
    ImGui::EndDisabled();
    ImGui::Spacing();

    if (!anchor->isEnabled) {
        return;
    }

    if (!anchor->isConnected) {
        ImGui::Text("Connecting...");
        return;
    }

    ImGui::SeparatorText("Current Room");
    ImGui::Text("%s Connected", ICON_FA_CHECK);

    UIWidgets::PushStyleButton(THEME_COLOR);
    if (ImGui::Button("Request Team State")) {
        anchor->SendPacket_RequestTeamState();
    }
    UIWidgets::Tooltip("Try this if you are missing items or flags that your team members have collected");
    UIWidgets::PopStyleButton();

    ImGui::SameLine();

    UIWidgets::WindowButton("Toggle Anchor Room Window", CVAR_WINDOW("AnchorRoom"), SohGui::mAnchorRoomWindow);

    ImGui::Spacing();

    bool hideLocations = Anchor::Instance->roomState.showLocationsMode == 0;
    ImGui::BeginDisabled(hideLocations);
    UIWidgets::CVarCheckbox(
        "Show Other Players on Minimap", CVAR_REMOTE_ANCHOR("ShowOtherPlayersOnMinimap"),
        UIWidgets::CheckboxOptions()
            .Color(THEME_COLOR)
            .DefaultValue(true)
            .Tooltip(!hideLocations
                         ? "Other players will appear on the minimap in areas where you have the compass. "
                           "Visibility is restricted according to the Show Locations mode for the room."
                         : "Cannot show other players because the room's Show Locations mode is set to None."));
    ImGui::EndDisabled();

    ImGui::Spacing();

    ImGui::SeparatorText("Co-op Combat");

    UIWidgets::CVarCheckbox("Share Enemy Damage & Defeat", CVAR_REMOTE_ANCHOR("Coop.ShareCombat"),
                            UIWidgets::CheckboxOptions()
                                .Color(THEME_COLOR)
                                .DefaultValue(true)
                                .Tooltip("Hits you land on an enemy or boss are replayed on your teammates' copy of "
                                         "that enemy, and enemies you defeat die for them too. Every player in the "
                                         "team needs a co-op build with this option on."));
    UIWidgets::CVarCheckbox("Share Scenery & Bombs", CVAR_REMOTE_ANCHOR("Coop.ShareWorld"),
                            UIWidgets::CheckboxOptions()
                                .Color(THEME_COLOR)
                                .DefaultValue(true)
                                .Tooltip("Grass, pots, rocks and crates you break break for your teammates too, and "
                                         "bombs and bombchus you throw or place appear (and explode, breaking walls "
                                         "and enemies) on their screens. Needs a co-op build on every device."));
    UIWidgets::CVarCheckbox("Keep Mechanisms in Phase", CVAR_REMOTE_ANCHOR("Coop.PhaseLock"),
                            UIWidgets::CheckboxOptions()
                                .Color(THEME_COLOR)
                                .DefaultValue(true)
                                .Tooltip("Platforms, fans, rollers and guillotines that move on their own are kept at the "
                                         "same point of their cycle as the room owner's: yours is sped up when it is "
                                         "behind and held back when it is ahead. Turn it off if a mechanism misbehaves."));
    UIWidgets::CVarCheckbox("Match Boss Phases", CVAR_REMOTE_ANCHOR("Coop.BossPhaseMatch"),
                            UIWidgets::CheckboxOptions()
                                .Color(THEME_COLOR)
                                .DefaultValue(true)
                                .Tooltip("When the room owner's boss is in another phase than yours for a moment (its position "
                                         "already follows the owner), yours is put in the owner's phase with the game's own "
                                         "setup of that phase. Intros and deaths stay local. Turn it off if a boss misbehaves."));
    UIWidgets::CVarCheckbox("Record Animations for Comparison (Developer)", CVAR_REMOTE_ANCHOR("Coop.Probe"),
                            UIWidgets::CheckboxOptions()
                                .Color(THEME_COLOR)
                                .DefaultValue(false)
                                .Tooltip("Writes to the co-op log what every piece of scenery does (moved, disappeared) "
                                         "and whether a partner's event had just arrived. Comparing the logs of two "
                                         "devices shows animations that were not carried over. Leave it off to play."));
    UIWidgets::CVarCheckbox("Adopt the Host's World When Joining", CVAR_REMOTE_ANCHOR("Coop.AdoptHostWorld"),
                            UIWidgets::CheckboxOptions()
                                .Color(THEME_COLOR)
                                .DefaultValue(true)
                                .Tooltip("When someone else hosts the room, your save takes the host's world: walls "
                                         "already broken, chests opened, switches and quests. Flags your save had that "
                                         "the host's does not are replaced (a backup is made first and the number is "
                                         "shown). Off: flags are only added, never removed."));
    UIWidgets::CVarCheckbox("Protect My Save While a Guest", CVAR_REMOTE_ANCHOR("Coop.GuestSaveProtection"),
                            UIWidgets::CheckboxOptions()
                                .Color(THEME_COLOR)
                                .DefaultValue(true)
                                .Tooltip("While you play in the host's world, your save file on disk is NOT written: close "
                                         "the game and open it again and your own save is back. Use the button below if "
                                         "you want to keep the host's world in your save."));
    if (Coop::GuestSessionActive()) {
        ImGui::TextWrapped("Guest session: you are in the host's world. Your save file is untouched (%d save(s) skipped). "
                           "%d flag(s) of your save are not in the host's world.",
                           Coop::GuestSkippedSaves(), Coop::GuestDroppedFlags());
        if (ImGui::Button("Keep This World (in an empty file if there is one)", ImVec2(-1.0f, 0.0f))) {
            Coop::CommitGuestWorld();
        }
    }
    UIWidgets::CVarCheckbox("Share the Water Level", CVAR_REMOTE_ANCHOR("Coop.ShareWaterLevel"),
                            UIWidgets::CheckboxOptions()
                                .Color(THEME_COLOR)
                                .DefaultValue(true)
                                .Tooltip("Water Temple: the water level you pick with Zelda's Lullaby changes for the whole "
                                         "team (the change waits while you are fighting or in a cutscene). Turn it off to "
                                         "keep each player's own level. Needs 'Share Scenery & Bombs'."));
    UIWidgets::CVarCheckbox("Enemies Target Both Players (experimental)", CVAR_REMOTE_ANCHOR("Coop.EnemiesTargetBoth"),
                            UIWidgets::CheckboxOptions()
                                .Color(THEME_COLOR)
                                .DefaultValue(false)
                                .Tooltip("Enemies on your screen also chase your teammate's Link when it is clearly "
                                         "closer than you. It only changes who they walk towards; each player still "
                                         "takes damage from the enemies on their own screen."));

    UIWidgets::CVarCheckbox("Sync Enemy Positions", CVAR_REMOTE_ANCHOR("Coop.SyncEnemyPositions"),
                            UIWidgets::CheckboxOptions()
                                .Color(THEME_COLOR)
                                .DefaultValue(true)
                                .Tooltip("One player's game (the one with the lowest id in the room) simulates each "
                                         "enemy and tells the others where it is, so everybody sees the same enemy "
                                         "in the same place. Also makes enemies chase whichever Link is closer. "
                                         "Needs a co-op build on every device."));
    UIWidgets::CVarCheckbox("Sync Boss Positions", CVAR_REMOTE_ANCHOR("Coop.SyncBossPositions"),
                            UIWidgets::CheckboxOptions()
                                .Color(THEME_COLOR)
                                .DefaultValue(true)
                                .Tooltip("Same as above for bosses. Turn this off if a boss fight behaves strangely."));

    UIWidgets::CVarCombobox("Show Partners' Hearts Button:", CVAR_REMOTE_ANCHOR("Coop.HeartsButton"), heartsButtons,
                            UIWidgets::ComboboxOptions()
                                .DefaultIndex(0)
                                .LabelPosition(UIWidgets::LabelPositions::Above)
                                .Color(THEME_COLOR)
                                .Tooltip("Hold this button to see the other Links' health, as hearts above their "
                                         "heads. The hearts stay for a couple of seconds after you let go. Default: L3 "
                                         "(press the left stick). Pick 'Always shown' if your controller has no L3."));

    if (ImGui::TreeNode("Co-op status")) {
        const CoopCore::Stats& coopStats = Coop::GetStats();
        ImGui::Text("Protocol: %s", Anchor::clientVersion.c_str());
        ImGui::Text("Hits: sent %u, received %u, applied %u, dropped %u (no enemy %u, no collider %u)",
                    coopStats.hitsSent, coopStats.hitsReceived, coopStats.hitsApplied, coopStats.hitsExpired,
                    coopStats.hitsNotFound, coopStats.hitsNoCollider);
        ImGui::Text("Defeats: sent %u, received %u, done %u, forced %u, gave up %u", coopStats.killsSent,
                    coopStats.killsReceived, coopStats.killsDone, coopStats.killsForced, coopStats.killsGaveUp);
        ImGui::Text("Scenery: broken here %u, reported by partners %u, applied %u, removed on spawn %u", coopStats.sceneryOut,
                    coopStats.sceneryIn, coopStats.sceneryBroken, coopStats.sceneryRemoved);
        ImGui::Text("Bombs: thrown here %u, partners' bombs spawned here %u, grabbed by two at once %u", coopStats.bombsOut,
                    coopStats.bombsIn, coopStats.bombDisputes);
        ImGui::Text("Boss phase: sent %u, received %u, our copy out of step %u time(s), put in the owner's phase %u time(s) "
                    "(details in coop-log.txt)",
                    coopStats.bossPhaseSent, coopStats.bossPhaseReceived, coopStats.bossPhaseOutOfStep,
                    coopStats.bossPhaseForced);
        ImGui::Text("Push blocks / torches: announced here %u, reported by partners %u", coopStats.objectsOut,
                    coopStats.objectsIn);
        ImGui::Text("Moving mechanisms: packets sent %u, received %u, pulled into place %u (%u were far off), phase fixed %u",
                    coopStats.motionSent, coopStats.motionReceived, coopStats.motionSnaps, coopStats.motionBigSnaps,
                    coopStats.motionPhaseFixes);
        ImGui::Text("Removed on spawn %u, target swaps %u, bad packets %u", coopStats.presetDead, coopStats.targetSwaps,
                    coopStats.badPackets);
        {
            uint8_t hm = Anchor::Instance->roomState.coopHealthMode;
            ImGui::Text("Room setting - Link's health: %s (host's choice)", hm < healthModes.size() ? healthModes[hm] : "?");
            ImGui::Text("Health: sent %u (+%u healing), received %u, applied %u", coopStats.healthSent,
                        coopStats.healSent, coopStats.healthReceived, coopStats.healthApplied);
        }
        ImGui::Text("Boss/enemy life caught up with the owner's (joining a fight in progress): %u", coopStats.healthCaughtUp);
        ImGui::Text("Packets ignored from players of another age (other time): %u", coopStats.otherAgeIgnored);
        ImGui::Text("Quest flags caught by the safety net: %u (normally 0: the game reports them itself)", coopStats.flagsCaught);
        ImGui::Text("Save backups made this run: %u (Save/backup-coop)", coopStats.savesBackedUp);
        ImGui::Text("Bottles: sent %u, received %u, applied %u, ignored %u, same bottle counted once %u",
                    coopStats.bottleSent, coopStats.bottleReceived, coopStats.bottleApplied, coopStats.bottleIgnored,
                    coopStats.bottleCollapsed);
        ImGui::Text("Positions: states sent %u, received %u, enemy updates that followed the owner %u, rooms owned %u",
                    coopStats.statesSent, coopStats.statesReceived, coopStats.puppetFrames, coopStats.ownerRooms);
        ImGui::TextDisabled("Recent events (full log: coop-log.txt in the SoH folder)");
        for (const std::string& line : Coop::GetLogLines()) {
            ImGui::TextUnformatted(line.c_str());
        }
        ImGui::TreePop();
    }

    ImGui::Spacing();

    if (!SohGui::mAnchorRoomWindow->IsVisible()) {
        SohGui::mAnchorRoomWindow->DrawElement();
    }
}

void AnchorAdminMenu(WidgetInfo& info) {
    auto anchor = Anchor::Instance;
    bool isGlobalRoom = (std::string("soh-global") == CVarGetString(CVAR_REMOTE_ANCHOR("RoomId"), ""));

    if (!anchor->isEnabled || !anchor->isConnected || anchor->roomState.ownerClientId != anchor->ownClientId ||
        isGlobalRoom) {
        return;
    }

    ImGui::SeparatorText("Room Settings (Admin Only)");

    UIWidgets::PushStyleButton(THEME_COLOR);
    if (ImGui::Button("Clear All Team State")) {
        std::set<std::string> teams;
        for (auto& [clientId, client] : Anchor::Instance->clients) {
            teams.insert(client.teamId);
        }
        for (auto& team : teams) {
            anchor->SendPacket_ClearTeamState(team);
        }
    }
    UIWidgets::PopStyleButton();

    if (UIWidgets::CVarCombobox("PvP Mode:", CVAR_REMOTE_ANCHOR("RoomSettings.PvpMode"), pvpModes,
                                UIWidgets::ComboboxOptions()
                                    .DefaultIndex(1)
                                    .LabelPosition(UIWidgets::LabelPositions::Above)
                                    .Color(THEME_COLOR))) {
        anchor->SendPacket_UpdateRoomState();
    }
    if (UIWidgets::CVarCombobox("Show Locations For:", CVAR_REMOTE_ANCHOR("RoomSettings.ShowLocationsMode"),
                                showLocationsModes,
                                UIWidgets::ComboboxOptions()
                                    .DefaultIndex(1)
                                    .LabelPosition(UIWidgets::LabelPositions::Above)
                                    .Color(THEME_COLOR))) {
        anchor->SendPacket_UpdateRoomState();
    }
    if (UIWidgets::CVarCombobox("Allow Teleporting To:", CVAR_REMOTE_ANCHOR("RoomSettings.TeleportMode"), teleportModes,
                                UIWidgets::ComboboxOptions()
                                    .DefaultIndex(2)
                                    .LabelPosition(UIWidgets::LabelPositions::Above)
                                    .Color(THEME_COLOR))) {
        anchor->SendPacket_UpdateRoomState();
    }
    if (UIWidgets::CVarCombobox("Link's Health (co-op):", CVAR_REMOTE_ANCHOR("RoomSettings.CoopHealthMode"),
                                healthModes,
                                UIWidgets::ComboboxOptions()
                                    .DefaultIndex(2)
                                    .LabelPosition(UIWidgets::LabelPositions::Above)
                                    .Color(THEME_COLOR)
                                    .Tooltip("Shared death (default): every Link keeps its own hearts. Damage and "
                                             "healing (potions, fairies, hearts) are NOT shared, but when one Link "
                                             "loses all of its hearts the team has failed and everybody dies. A Link "
                                             "revived by its own fairy does not count as dead.\n"
                                             "Independent: each Link has its own health, nobody else is affected.\n"
                                             "Shared damage & healing: any damage or healing one Link gets is applied "
                                             "to all; if one dies, all die."))) {
        anchor->SendPacket_UpdateRoomState();
    }
    if (UIWidgets::CVarCheckbox("Sync Items & Flags", CVAR_REMOTE_ANCHOR("RoomSettings.SyncItemsAndFlags"),
                                UIWidgets::CheckboxOptions().DefaultValue(true).Color(THEME_COLOR))) {
        anchor->SendPacket_UpdateRoomState();
    }
}

void AnchorInstructionsMenu(WidgetInfo& info) {
    auto anchor = Anchor::Instance;

    ImGui::SeparatorText("Usage Instructions");

    ImGui::TextWrapped("1. All players involved should start at the file select screen");

    ImGui::TextWrapped("2. Come up with a unique Room ID (this is basically your password) and enter it, along with "
                       "your desired player name and team ID and click Enable");

    ImGui::TextWrapped("3. The host should configure the randomizer settings and generate a seed, then share the newly "
                       "generated JSON spoiler file with other players.");

    ImGui::TextWrapped("4. All players should load the same JSON spoiler file (drag it into SoH window), make sure "
                       "seed icons match, then create a new file.");

    ImGui::TextWrapped("5. All players should now load into their game. IMPORTANT! If using an existing save/seed "
                       "ensure the player with the most progress loads the file first.");

    ImGui::TextWrapped("6. After everyone has loaded in, verify on the network tab that it doesn't warn about anyone "
                       "being on a wrong version or seed.");

    ImGui::Spacing();

    ImGui::TextWrapped(
        "Note: Team ID is used to group players together in the same team, sharing items and flags. Make sure all "
        "players who want to share progress use the same Team ID. All players with the same Team ID should be using "
        "the same randomizer seed, while players on different teams can use different seeds.");
}

void RegisterAnchorMenu() {
    WidgetPath path = { "Network", "Anchor", SECTION_COLUMN_1 };
    SohGui::mSohMenu->AddWidget(path, "AnchorMainMenu", WIDGET_CUSTOM)
        .CustomFunction(AnchorMainMenu)
        .HideInSearch(true);
    path.column = SECTION_COLUMN_2;
    SohGui::mSohMenu->AddWidget(path, "AnchorAdminMenu", WIDGET_CUSTOM)
        .CustomFunction(AnchorAdminMenu)
        .HideInSearch(true);
    SohGui::mSohMenu->AddWidget(path, "AnchorInstructionsMenu", WIDGET_CUSTOM)
        .CustomFunction(AnchorInstructionsMenu)
        .HideInSearch(true);
}

static RegisterMenuInitFunc menuInitFunc(RegisterAnchorMenu);
