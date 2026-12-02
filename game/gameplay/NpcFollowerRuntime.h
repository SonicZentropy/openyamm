#pragma once

#include "game/events/EventRuntime.h"

#include <cstdint>
#include <string>
#include <span>
#include <optional>
#include <vector>

namespace OpenYAMM::Game
{
class MergedNpcProfessionTable;
class NpcDialogTable;
class Party;
class SkillRules;

struct HiredNpcFollowerView
{
    uint32_t npcId = 0;
    uint32_t professionId = 0;
    uint32_t weeklyCost = 0;
    uint32_t feePercent = 0;
    uint32_t portraitPictureId = 0;
    std::string name;
    std::string profession;
    // On the bench: parked, not travelling with the party. The panel lists these after the hired followers and draws
    // them dimmed; clicking one rehires it (the bench is global, so this works on any map).
    bool parked = false;
};

// Gold the party finds in the world, chests or corpses: follower find bonuses apply, then hired followers
// take their share.
struct FoundGold
{
    uint32_t amount = 0;
    uint32_t followerShare = 0;
    uint32_t partyAmount = 0;
};

std::vector<HiredNpcFollowerView> buildHiredNpcFollowerViews(
    const EventRuntimeState &eventRuntimeState,
    const std::vector<HiredNpcFollower> &parkedFollowers,
    const NpcDialogTable &npcDialogTable,
    const MergedNpcProfessionTable &npcProfessionTable
);

std::vector<HiredNpcFollowerView> buildHiredNpcFollowerViews(
    const EventRuntimeState &eventRuntimeState,
    const Party *pParty,
    const NpcDialogTable &npcDialogTable,
    const MergedNpcProfessionTable &npcProfessionTable
);

// Rows the follower panel shows in each of its two columns: the hired followers on the left, the parked bench on
// the right.
constexpr size_t VisibleFollowerPanelSlots = 8;
constexpr size_t FollowerPanelSlotCount = VisibleFollowerPanelSlots * 2;

// The furthest the follower panel may scroll: each column scrolls by its own rank, so the stop is the longer
// column's last row at the bottom of the panel. The renderer and the scroll buttons share it, so they cannot
// disagree about where the end is.
size_t followerPanelMaxScrollOffset(std::span<const HiredNpcFollowerView> views, size_t visiblePerColumn);

// The follower a panel row shows. The panel is two columns of `visiblePerColumn` rows: the hired followers on the left
// and the parked bench on the right, both scrolling together by `scrollOffset`. Both columns are sorted by profession
// name (the hired block first, then the bench), so a left row is the hired follower at that rank and a right row the
// parked one. Nothing when the row holds no follower.
std::optional<size_t> followerPanelViewIndex(
    std::span<const HiredNpcFollowerView> views,
    size_t visiblePerColumn,
    size_t scrollOffset,
    size_t panelRow);

bool hiredNpcHasProfession(std::span<const HiredNpcFollower> followers, uint32_t professionId);
int hiredNpcTransportDayReduction(const EventRuntimeState &eventRuntimeState, bool stable);
int hiredNpcCrossMapDayReduction(const EventRuntimeState &eventRuntimeState);
int hiredNpcWalkingTravelDays(int baseDays, const EventRuntimeState &eventRuntimeState);
int hiredNpcRestFoodReduction(const EventRuntimeState &eventRuntimeState);
int hiredNpcCampingFoodCost(int baseCost, const EventRuntimeState &eventRuntimeState);
// The followers' bonus to a skill: every follower's added up, or the strongest only; a ruleset may change a
// profession's amount (SkillRules::followerSkillBonus).
int hiredNpcSkillBonus(
    std::span<const HiredNpcFollower> followers,
    const std::string &skillName,
    bool strongestOnly = false,
    const SkillRules *pRules = nullptr);
// The followers' bonus to monster-kill experience, in percent: Scholar 5, Teacher 10, Instructor 15, added up. Like
// the original engine's, it reaches kills only: quest, event and map-completion experience is untouched.
int hiredNpcExperienceBonusPercent(std::span<const HiredNpcFollower> followers);
int hiredNpcPrimaryStatBonus(std::span<const HiredNpcFollower> followers, const std::string &statName);
int hiredNpcResistanceBonus(std::span<const HiredNpcFollower> followers, const std::string &resistanceName);
// pParty: MM9's Edina A'Mor adds 20 % to found gold (Party::mm9HirelingPassives); nullptr without a party.
FoundGold resolveFoundGold(uint32_t goldAmount, const EventRuntimeState *pEventRuntimeState, const Party *pParty);
std::string foundGoldStatusText(const FoundGold &foundGold);
// Gives a party the gold it found. In a co-op session found gold is everyone's: every other player's party gets the
// same amount (EventRuntimeState::coopParties, empty in a game of one party).
void creditFoundGold(Party &finder, int partyAmount, GoldReason reason, const EventRuntimeState *pEventRuntimeState);
bool hiredNpcCanRepairItemKind(std::span<const HiredNpcFollower> followers, const std::string &equipStat);
}
