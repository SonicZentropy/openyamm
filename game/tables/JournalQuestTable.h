#pragma once

#include <cstdint>
#include <functional>
#include <vector>
#include <string>

namespace OpenYAMM::Game
{
class Party;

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
    const std::vector<JournalQuestEntry> &entries() const;
    using QBitReader = std::function<bool(uint32_t)>;
    // Whether a quest location's own gate is open. The atlas asks this without a Party in hand, so the
    // campaign's bits are read through a callback; the journal's own isVisible reads them off the party.
    bool locationAvailable(const JournalQuestLocation &location, const QBitReader &hasQBit) const;
    static std::string discoveryKey(uint32_t qbitId);
    static std::string locationDiscoveryKey(uint32_t qbitId, const JournalQuestLocation &location);
    bool hasQuestText(uint32_t qbitId) const;
    bool isVisible(const JournalQuestEntry &entry, const Party &party) const;
    bool qbitChangeRevealsQuest(uint32_t qbitId, bool wasSet, bool isSet, const Party &party) const;

private:
    std::vector<JournalQuestEntry> m_entries;
};
}
