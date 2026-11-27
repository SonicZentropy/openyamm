#pragma once

#include <cstdint>
#include <functional>
#include <vector>
#include <string>

namespace OpenYAMM::Game
{
class Party;
class MapStats;
class NpcDialogTable;
class HouseTable;
class ItemTable;

struct JournalQuestLocation
{
    enum class Role
    {
        Giver,
        Objective,
        Return
    };
    enum class Kind
    {
        Map,
        Npc,
        House,
        Item
    };
    Role role = Role::Objective;
    Kind kind = Kind::Map;
    std::string target;
    // A journal-disclosed fact, distinct from the secret sources only Guide Mode shows.
    bool disclosed = false;
    std::vector<uint32_t> requiredQBitIds;
    std::vector<uint32_t> forbiddenQBitIds;
};

// What a quest-bit change made the journal learn: the quests that became visible (or stopped being) and the
// disclosed locations that did. The guide uses it to report what a step revealed without re-diffing the whole
// table.
struct JournalQuestKnowledgeChange
{
    std::vector<uint32_t> quests;
    std::vector<std::string> locations;
};

struct JournalQuestEntry
{
    uint32_t qbitId = 0;
    std::string text;
    std::string notes;
    std::string owner;
    std::vector<uint32_t> requiredQBitIds;
    std::vector<uint32_t> forbiddenQBitIds;
    bool usesExplicitConditions = false;
    // The world the quest belongs to, and the places it is given, pursued and handed in. The atlas guide reads both;
    // the journal itself shows only what `disclosed` permits.
    std::string worldId;
    std::vector<JournalQuestLocation> locations;
};

class JournalQuestTable
{
public:
    bool loadFromRows(const std::vector<std::vector<std::string>> &rows);
    // Cross-checks every location's target against the tables it points into, so a mod that names a missing
    // house or item fails to load rather than producing an unreachable journal entry at runtime.
    bool validateLocations(const MapStats &maps, const NpcDialogTable &npcs,
        const HouseTable &houses, const ItemTable &items) const;
    const std::vector<JournalQuestEntry> &entries() const;
    using QBitReader = std::function<bool(uint32_t)>;
    // quest_locations.txt: the location rows a quest's guide entries point at. Kept separate from
    // loadFromRows because the two files are authored apart.
    bool loadLocationRows(const std::vector<std::vector<std::string>> &rows);
    // Whether a quest location's own gate is open. The atlas asks this without a Party in hand, so the
    // campaign's bits are read through a callback.
    bool locationAvailable(const JournalQuestLocation &location, const QBitReader &hasQBit) const;
    static std::string discoveryKey(uint32_t qbitId);
    // What the journal learns when `qbitId` goes from wasSet to isSet, given the rest of the bits in hasQBit.
    JournalQuestKnowledgeChange knowledgeAroundChange(uint32_t qbitId, bool wasSet, bool isSet,
        const QBitReader &hasQBit) const;
    static std::string locationDiscoveryKey(uint32_t qbitId, const JournalQuestLocation &location);
    bool hasQuestText(uint32_t qbitId) const;
    bool isVisible(const JournalQuestEntry &entry, const Party &party) const;
    // The same question with the bits supplied by a reader, for callers that have no Party (the atlas, and
    // knowledgeAroundChange, which asks about a hypothetical bit state). The Party form delegates here.
    bool isVisible(const JournalQuestEntry &entry, const QBitReader &hasQBit) const;
    bool qbitChangeRevealsQuest(uint32_t qbitId, bool wasSet, bool isSet, const Party &party) const;

private:
    std::vector<JournalQuestEntry> m_entries;
};
}
