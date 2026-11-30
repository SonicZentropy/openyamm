#pragma once

#include <vector>

namespace OpenYAMM::Game
{
// The secret faces of the map the party is on, as world points, for the quiet "something is hidden nearby" line: it says
// a secret is close without naming or marking the face. The pulse the renderers draw is the overt signal and needs the
// party's Perception to reach twice the map's difficulty; while it does not, this is what the player gets.
class SecretFaceSense
{
public:
    // The centre of a face carrying FaceAttribute::IsSecret, once per map load.
    void addFace(float x, float y, float z);
    void clear();
    bool empty() const;

    // True when the party has come near a face it has not reported yet this visit, at most once every
    // ReportIntervalSeconds so walking along a wall with several secrets does not repeat the line.
    bool update(float deltaSeconds, float partyX, float partyY, float partyZ);

    // Horizontal reach of "nearby" (about a room) and how far above or below the face the party may stand.
    static constexpr float NearbyRadius = 512.0f;
    static constexpr float NearbyHeight = 256.0f;
    static constexpr float ReportIntervalSeconds = 20.0f;

private:
    struct Face
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        bool reported = false;
    };

    std::vector<Face> m_faces;
    float m_sinceReportSeconds = ReportIntervalSeconds;
};
}
