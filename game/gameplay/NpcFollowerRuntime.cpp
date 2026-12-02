#include "game/gameplay/NpcFollowerRuntime.h"
#include "engine/Localization.h"

#include "game/mm9/Mm9HirelingTable.h"
#include "game/party/Party.h"
#include "game/rules/SkillRules.h"
#include "game/tables/MergedBaseTables.h"
#include "game/tables/NpcDialogTable.h"

#include <algorithm>
#include <utility>

namespace OpenYAMM::Game
{
namespace
{
constexpr uint32_t SailorProfessionId = 8;
constexpr uint32_t NavigatorProfessionId = 9;
constexpr uint32_t HorsemanProfessionId = 35;
constexpr uint32_t ExplorerProfessionId = 44;
constexpr uint32_t PirateProfessionId = 45;

NpcEntry resolvedNpcEntry(
    const EventRuntimeState &eventRuntimeState,
    const NpcDialogTable &npcDialogTable,
    uint32_t npcId)
{
    NpcEntry npc = {};
    const NpcEntry *pBaseNpc = npcDialogTable.getNpc(npcId);

    if (pBaseNpc != nullptr)
    {
        npc = *pBaseNpc;
    }
    else
    {
        npc.id = npcId;
    }

    const std::unordered_map<uint32_t, std::string>::const_iterator nameIt =
        eventRuntimeState.npcNameOverrides.find(npcId);

    if (nameIt != eventRuntimeState.npcNameOverrides.end())
    {
        npc.name = nameIt->second;
    }

    const std::unordered_map<uint32_t, uint32_t>::const_iterator pictureIt =
        eventRuntimeState.npcPictureOverrides.find(npcId);

    if (pictureIt != eventRuntimeState.npcPictureOverrides.end())
    {
        npc.pictureId = pictureIt->second;
    }

    const std::unordered_map<uint32_t, uint32_t>::const_iterator professionIt =
        eventRuntimeState.npcProfessionOverrides.find(npcId);

    if (professionIt != eventRuntimeState.npcProfessionOverrides.end())
    {
        npc.professionId = professionIt->second;
    }

    return npc;
}

int professionTransportDayReduction(uint32_t professionId, bool stable)
{
    if (stable)
    {
        switch (professionId)
        {
            case HorsemanProfessionId:
                return 2;

            case ExplorerProfessionId:
                return 1;

            default:
                return 0;
        }
    }

    switch (professionId)
    {
        case SailorProfessionId:
        case PirateProfessionId:
            return 2;

        case NavigatorProfessionId:
            return 3;

        case ExplorerProfessionId:
            return 1;

        default:
            return 0;
    }
}

}

namespace
{
// One row per follower: the travelling list from the event runtime (which the party syncs first), then the bench from
// the party. The bench is party state, so it reads the same on every map.
void appendFollowerViews(
    const std::vector<HiredNpcFollower> &followers,
    bool parked,
    const EventRuntimeState &eventRuntimeState,
    const NpcDialogTable &npcDialogTable,
    const MergedNpcProfessionTable &npcProfessionTable,
    std::vector<HiredNpcFollowerView> &views)
{
    const size_t firstAdded = views.size();

    for (const HiredNpcFollower &follower : followers)
    {
        const NpcEntry npc = resolvedNpcEntry(eventRuntimeState, npcDialogTable, follower.npcId);
        const uint32_t professionId = follower.professionId != 0 ? follower.professionId : npc.professionId;
        const MergedNpcProfessionEntry *pProfession = npcProfessionTable.get(professionId);

        HiredNpcFollowerView view = {};
        view.npcId = follower.npcId;
        view.professionId = professionId;
        view.weeklyCost = follower.weeklyCost;
        view.feePercent = follower.weeklyCost / 100u;
        view.portraitPictureId = follower.pictureId != 0 ? follower.pictureId : npc.pictureId;
        view.name = !follower.name.empty() ? follower.name : npc.name;
        view.profession = pProfession != nullptr ? pProfession->profession : std::string();
        view.parked = parked;
        views.push_back(std::move(view));
    }

    // Read by profession, so finding a particular trade is not a scroll-and-hope: a player keeps several followers and
    // the bench has no other order that means anything. The sort is total (profession, then name, then id) so the list
    // is rebuilt identically on every call; the panel resolves a clicked row by index into a list built the same way.
    // A record that names no profession reads "--" in the panel, so it sorts last within its column rather than leading
    // with blanks. The parked flag is the first key: the panel's two columns are the hired list and the bench, and its
    // rows are ranks within each, so a sort that interleaved them would put hired followers on the bench side.
    std::stable_sort(
        views.begin() + firstAdded,
        views.end(),
        [](const HiredNpcFollowerView &left, const HiredNpcFollowerView &right)
        {
            if (left.parked != right.parked)
            {
                return right.parked;
            }

            const bool leftUnnamed = left.profession.empty();
            const bool rightUnnamed = right.profession.empty();

            if (leftUnnamed != rightUnnamed)
            {
                return rightUnnamed;
            }

            if (left.profession != right.profession)
            {
                return left.profession < right.profession;
            }

            if (left.name != right.name)
            {
                return left.name < right.name;
            }

            return left.npcId < right.npcId;
        });
}
}

std::vector<HiredNpcFollowerView> buildHiredNpcFollowerViews(
    const EventRuntimeState &eventRuntimeState,
    const std::vector<HiredNpcFollower> &parkedFollowers,
    const NpcDialogTable &npcDialogTable,
    const MergedNpcProfessionTable &npcProfessionTable)
{
    std::vector<HiredNpcFollowerView> views;
    views.reserve(eventRuntimeState.hiredNpcFollowers.size() + parkedFollowers.size());
    appendFollowerViews(
        eventRuntimeState.hiredNpcFollowers, false, eventRuntimeState, npcDialogTable, npcProfessionTable, views);
    appendFollowerViews(parkedFollowers, true, eventRuntimeState, npcDialogTable, npcProfessionTable, views);
    return views;
}

std::vector<HiredNpcFollowerView> buildHiredNpcFollowerViews(
    const EventRuntimeState &eventRuntimeState,
    const Party *pParty,
    const NpcDialogTable &npcDialogTable,
    const MergedNpcProfessionTable &npcProfessionTable)
{
    if (pParty == nullptr)
    {
        return buildHiredNpcFollowerViews(
            eventRuntimeState, std::vector<HiredNpcFollower>{}, npcDialogTable, npcProfessionTable);
    }

    EventRuntimeState syncedRuntimeState = eventRuntimeState;
    pParty->applyGlobalNpcStateTo(syncedRuntimeState);

    const std::span<const HiredNpcFollower> bench = pParty->parkedNpcFollowers();
    return buildHiredNpcFollowerViews(
        syncedRuntimeState,
        std::vector<HiredNpcFollower>(bench.begin(), bench.end()),
        npcDialogTable,
        npcProfessionTable);
}

size_t followerPanelMaxScrollOffset(std::span<const HiredNpcFollowerView> views, size_t visiblePerColumn)
{
    size_t hiredRows = 0;

    for (const HiredNpcFollowerView &view : views)
    {
        if (!view.parked)
        {
            ++hiredRows;
        }
    }

    const size_t benchRows = views.size() - hiredRows;
    const size_t longestColumn = std::max(hiredRows, benchRows);
    return longestColumn > visiblePerColumn ? longestColumn - visiblePerColumn : 0;
}

std::optional<size_t> followerPanelViewIndex(
    std::span<const HiredNpcFollowerView> views,
    size_t visiblePerColumn,
    size_t scrollOffset,
    size_t panelRow)
{
    // Rows 0..visiblePerColumn-1 are the hired column, the rest are the bench column.
    const bool benchColumn = panelRow >= visiblePerColumn;
    const size_t row = benchColumn ? panelRow - visiblePerColumn : panelRow;

    if (row >= visiblePerColumn)
    {
        return std::nullopt;
    }

    const size_t rank = scrollOffset + row;
    // The hired rows come first in the sorted list, so the bench column skips past them.
    size_t hiredCount = 0;

    for (const HiredNpcFollowerView &view : views)
    {
        if (!view.parked)
        {
            ++hiredCount;
        }
    }

    if (!benchColumn)
    {
        return rank < hiredCount ? std::optional<size_t>(rank) : std::nullopt;
    }

    const size_t benchRank = hiredCount + rank;
    return benchRank < views.size() ? std::optional<size_t>(benchRank) : std::nullopt;
}

bool hiredNpcHasProfession(std::span<const HiredNpcFollower> followers, uint32_t professionId)
{
    return std::find_if(
        followers.begin(),
        followers.end(),
        [professionId](const EventRuntimeState::HiredNpcFollower &follower)
        {
            return follower.npcId != 0 && follower.professionId == professionId;
        }) != followers.end();
}

int hiredNpcTransportDayReduction(const EventRuntimeState &eventRuntimeState, bool stable)
{
    int reduction = 0;

    for (const EventRuntimeState::HiredNpcFollower &follower : eventRuntimeState.hiredNpcFollowers)
    {
        reduction += professionTransportDayReduction(follower.professionId, stable);
    }

    return reduction;
}

int hiredNpcCrossMapDayReduction(const EventRuntimeState &eventRuntimeState)
{
    int reduction = 0;

    for (const EventRuntimeState::HiredNpcFollower &follower : eventRuntimeState.hiredNpcFollowers)
    {
        switch (follower.professionId)
        {
            case 5:
                reduction += 1;
                break;
            case 6:
                reduction += 2;
                break;
            case 7:
                reduction += 3;
                break;
            case ExplorerProfessionId:
                reduction += 1;
                break;
            default:
                break;
        }
    }

    return reduction;
}

int hiredNpcWalkingTravelDays(int baseDays, const EventRuntimeState &eventRuntimeState)
{
    return baseDays <= 0 ? 0 : std::max(1, baseDays - hiredNpcCrossMapDayReduction(eventRuntimeState));
}

int hiredNpcCampingFoodCost(int baseCost, const EventRuntimeState &eventRuntimeState)
{
    return baseCost <= 0 ? 0 : std::max(1, baseCost - hiredNpcRestFoodReduction(eventRuntimeState));
}

int hiredNpcRestFoodReduction(const EventRuntimeState &eventRuntimeState)
{
    int reduction = 0;

    for (const EventRuntimeState::HiredNpcFollower &follower : eventRuntimeState.hiredNpcFollowers)
    {
        if (follower.professionId == 29 || follower.professionId == 48)
        {
            reduction += 1;
        }
        else if (follower.professionId == 30)
        {
            reduction += 2;
        }
    }

    return reduction;
}

int hiredNpcSkillBonus(
    std::span<const HiredNpcFollower> followers,
    const std::string &skillName,
    bool strongestOnly,
    const SkillRules *pRules)
{
    int bonus = 0;
    // The skill these followers' Learning bonus goes to: Learning itself, or what the ruleset made of that slot (MAW:
    // Ascension). Learning is its own skill again beside it, so both names are matched below.
    const std::string learningSkill = pRules != nullptr ? pRules->learningSkillName() : std::string("Learning");

    for (const EventRuntimeState::HiredNpcFollower &follower : followers)
    {
        const uint32_t professionId = follower.professionId;
        // MMerge adds every follower's bonus; a ruleset may count only the strongest (MAW) or change the amount.
        const auto add = [&bonus, strongestOnly, pRules, professionId, &skillName](int amount)
        {
            const int adjusted =
                pRules != nullptr ? pRules->followerSkillBonus(professionId, skillName, amount) : amount;
            bonus = strongestOnly ? std::max(bonus, adjusted) : bonus + adjusted;
        };

        // Scholar, Teacher and Instructor keep their Learning row, so a character sheet still shows it and an MMerge
        // game still gets experience from it; and they raise kill experience through hiredNpcExperienceBonusPercent,
        // the same 5/10/15. Under MAW the Learning slot is Ascension, which grants no experience at all, so without the
        // second half the follower did nothing.
        if (skillName == learningSkill || skillName == "Learning")
        {
            if (professionId == 4) add(5);
            else if (professionId == 13) add(10);
            else if (professionId == 14) add(15);
        }
        else if (skillName == "Merchant")
        {
            if (professionId == 20) add(4);
            else if (professionId == 21) add(6);
            else if (professionId == 48) add(3);
            else if (professionId == 49) add(4);
            else if (professionId == 50) add(8);
        }
        else if (skillName == "DisarmTraps")
        {
            if (professionId == 25) add(4);
            else if (professionId == 26) add(6);
            else if (professionId == 51) add(8);
        }
        else if (skillName == "Perception")
        {
            if (professionId == 22) add(6);
            else if (professionId == 47) add(5);
        }
        else if (skillName == "LeatherArmor" || skillName == "ChainArmor" || skillName == "PlateArmor")
        {
            if (professionId == 46) add(2);
        }
        else if (skillName == "Staff" || skillName == "Sword" || skillName == "Dagger" || skillName == "Axe"
            || skillName == "Spear" || skillName == "Bow" || skillName == "Mace")
        {
            if (professionId == 15) add(2);
            else if (professionId == 16) add(3);
            else if (professionId == 46) add(2);
        }
        else if (skillName == "FireMagic" || skillName == "AirMagic" || skillName == "WaterMagic"
            || skillName == "EarthMagic" || skillName == "SpiritMagic" || skillName == "MindMagic"
            || skillName == "BodyMagic" || skillName == "LightMagic" || skillName == "DarkMagic")
        {
            if (professionId == 17) add(2);
            else if (professionId == 18) add(3);
            else if (professionId == 19) add(4);
        }
    }

    return bonus;
}

int hiredNpcExperienceBonusPercent(std::span<const HiredNpcFollower> followers)
{
    // The scholar followings' learning bonus as the original engine applied it: a share of the experience a kill gives,
    // and nothing else (SP:990-1080). Ascension took over the Learning skill slot and grants no experience, so the
    // followers pay it directly instead.
    // One of each counts and a second of the same does not: a Scholar, a Teacher and an Instructor stack, two
    // Instructors do not.
    constexpr uint32_t ScholarProfessionId = 4;
    constexpr uint32_t TeacherProfessionId = 13;
    constexpr uint32_t InstructorProfessionId = 14;
    bool hasScholar = false;
    bool hasTeacher = false;
    bool hasInstructor = false;

    for (const HiredNpcFollower &follower : followers)
    {
        if (follower.professionId == ScholarProfessionId)
        {
            hasScholar = true;
        }
        else if (follower.professionId == TeacherProfessionId)
        {
            hasTeacher = true;
        }
        else if (follower.professionId == InstructorProfessionId)
        {
            hasInstructor = true;
        }
    }

    return (hasScholar ? 5 : 0) + (hasTeacher ? 10 : 0) + (hasInstructor ? 15 : 0);
}

int hiredNpcPrimaryStatBonus(std::span<const HiredNpcFollower> followers, const std::string &statName)
{
    if (statName != "Luck")
    {
        return 0;
    }

    int bonus = 0;

    for (const EventRuntimeState::HiredNpcFollower &follower : followers)
    {
        if (follower.professionId == 27)
        {
            bonus += 5;
        }
        else if (follower.professionId == 28)
        {
            bonus += 20;
        }
        else if (follower.professionId == 47)
        {
            bonus += 10;
        }
    }

    return bonus;
}

int hiredNpcResistanceBonus(std::span<const HiredNpcFollower> followers, const std::string &resistanceName)
{
    if (resistanceName != "Fire" && resistanceName != "Air" && resistanceName != "Water" && resistanceName != "Earth")
    {
        return 0;
    }

    return 20 * std::count_if(followers.begin(), followers.end(), [](const HiredNpcFollower &follower)
    {
        return follower.professionId == 37;
    });
}

FoundGold resolveFoundGold(uint32_t goldAmount, const EventRuntimeState *pEventRuntimeState, const Party *pParty)
{
    FoundGold foundGold = {};
    foundGold.amount = goldAmount;

    // MM9's Edina A'Mor: gold the party gains times 1.2 (cshell@0x10053de0). Applied to found gold (the world, chests,
    // corpses); the MM9 world has no followers, so nothing below changes it there.
    const int hirelingPercent = pParty != nullptr && goldAmount != 0 ? pParty->mm9HirelingPassives().goldPercent : 0;

    if (hirelingPercent > 0)
    {
        foundGold.amount += uint32_t(uint64_t(foundGold.amount) * uint32_t(hirelingPercent) / 100u);
    }

    if (pEventRuntimeState == nullptr || goldAmount == 0)
    {
        foundGold.partyAmount = foundGold.amount;
        return foundGold;
    }

    const std::vector<HiredNpcFollower> &followers = pEventRuntimeState->hiredNpcFollowers;
    uint32_t totalWeeklyCost = 0;

    for (const HiredNpcFollower &follower : followers)
    {
        totalWeeklyCost += follower.weeklyCost;
    }

    // Factor, Banker and Pirate each raise the find once, in this order.
    constexpr uint32_t FactorProfessionId = 31;
    constexpr uint32_t BankerProfessionId = 32;
    constexpr uint32_t PirateProfessionId = 45;

    if (hiredNpcHasProfession(followers, FactorProfessionId))
    {
        foundGold.amount += foundGold.amount * 10 / 100;
    }

    if (hiredNpcHasProfession(followers, BankerProfessionId))
    {
        foundGold.amount += foundGold.amount * 20 / 100;
    }

    if (hiredNpcHasProfession(followers, PirateProfessionId))
    {
        foundGold.amount += foundGold.amount * 10 / 100;
    }

    // Weekly costs are hundredths of a percent of the find; anyone with a fee takes at least one coin.
    if (totalWeeklyCost != 0)
    {
        const uint64_t share = uint64_t(foundGold.amount) * totalWeeklyCost / 10000;
        foundGold.followerShare = std::min<uint32_t>(std::max<uint64_t>(share, 1), foundGold.amount);
    }

    foundGold.partyAmount = foundGold.amount - foundGold.followerShare;
    return foundGold;
}

void creditFoundGold(Party &finder, int partyAmount, GoldReason reason, const EventRuntimeState *pEventRuntimeState)
{
    finder.addGold(partyAmount, reason);

    if (pEventRuntimeState == nullptr)
    {
        return;
    }

    for (Party *pOtherParty : pEventRuntimeState->coopParties)
    {
        if (pOtherParty != &finder)
        {
            pOtherParty->addGold(partyAmount, reason);
        }
    }
}

std::string foundGoldStatusText(const FoundGold &foundGold)
{
    if (foundGold.followerShare > 0)
    {
        return Engine::tr("You found {gold} gold (followers take {share})!",
            {{"gold", int64_t(foundGold.amount)}, {"share", int64_t(foundGold.followerShare)}});
    }

    return Engine::tr("You found {gold} gold!", {{"gold", int64_t(foundGold.amount)}});
}

bool hiredNpcCanRepairItemKind(std::span<const HiredNpcFollower> followers, const std::string &equipStat)
{
    if (equipStat == "Armor" || equipStat == "Shield" || equipStat == "Helm" || equipStat == "Belt"
        || equipStat == "Cloak" || equipStat == "Gauntlets" || equipStat == "Boots")
    {
        return hiredNpcHasProfession(followers, 2);
    }

    if (equipStat == "Ring" || equipStat == "Amulet" || equipStat == "WeaponW"
        || equipStat == "Bottle" || equipStat == "Reagent" || equipStat == "Sscroll"
        || equipStat == "Book" || equipStat == "Mscroll")
    {
        return hiredNpcHasProfession(followers, 3);
    }

    return (equipStat == "Weapon" || equipStat == "Weapon2" || equipStat == "Weapon1or2"
        || equipStat == "Missile") && hiredNpcHasProfession(followers, 1);
}

}
