#include "game/gameplay/SecretFaceSense.h"

#include <algorithm>
#include <cmath>

namespace OpenYAMM::Game
{
void SecretFaceSense::addFace(float x, float y, float z)
{
    m_faces.push_back({x, y, z, false});
}

void SecretFaceSense::clear()
{
    m_faces.clear();
    m_sinceReportSeconds = ReportIntervalSeconds;
}

bool SecretFaceSense::empty() const
{
    return m_faces.empty();
}

bool SecretFaceSense::update(float deltaSeconds, float partyX, float partyY, float partyZ)
{
    m_sinceReportSeconds += std::max(0.0f, deltaSeconds);

    if (m_sinceReportSeconds < ReportIntervalSeconds)
    {
        return false;
    }

    const Face *pNear = nullptr;
    float nearestSquared = 0.0f;

    for (const Face &face : m_faces)
    {
        if (face.reported || std::fabs(face.z - partyZ) > NearbyHeight)
        {
            continue;
        }

        const float deltaX = face.x - partyX;
        const float deltaY = face.y - partyY;
        const float squared = deltaX * deltaX + deltaY * deltaY;

        if (squared > NearbyRadius * NearbyRadius || (pNear != nullptr && squared >= nearestSquared))
        {
            continue;
        }

        pNear = &face;
        nearestSquared = squared;
    }

    if (pNear == nullptr)
    {
        return false;
    }

    // Only the face actually found is marked, so a second secret close by still says something once this one is known.
    const_cast<Face *>(pNear)->reported = true;
    m_sinceReportSeconds = 0.0f;
    return true;
}
}
