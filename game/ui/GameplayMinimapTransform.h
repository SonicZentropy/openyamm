#pragma once

#include "game/maps/MapPresentation.h"
#include "game/ui/GameplayOverlayTypes.h"

#include <algorithm>
#include <cmath>

namespace OpenYAMM::Game
{
struct GameplayMinimapPoint
{
    float x = 0.0f;
    float y = 0.0f;
};

inline bool applyMapPresentationToMinimapState(
    const MapPresentation &presentation,
    float partyZ,
    GameplayMinimapState &state)
{
    const MapPresentationVariant *pVariant = resolveMapPresentationVariant(presentation, partyZ);

    if (pVariant == nullptr)
    {
        return false;
    }

    state.textureName = pVariant->textureName;
    state.vectorBackground = false;
    state.zoomWidth = static_cast<float>(pVariant->pixelWidth);
    state.zoomHeight = static_cast<float>(pVariant->pixelHeight);
    state.worldMinX = presentation.worldMinX;
    state.worldMaxX = presentation.worldMaxX;
    state.worldMinY = presentation.worldMinY;
    state.worldMaxY = presentation.worldMaxY;
    state.flipU = presentation.flipU;
    state.flipV = presentation.flipV;
    state.revealEntireMap = presentation.revealEntireMap;
    return true;
}

// clamp false returns the raw uv, so a caller can tell a point that lies outside the map instead of seeing it
// pinned to the edge.
inline GameplayMinimapPoint gameplayMinimapWorldToUv(
    const GameplayMinimapState &state,
    float worldX,
    float worldY,
    bool clamp = true)
{
    const float worldWidth = std::max(state.worldMaxX - state.worldMinX, 0.000001f);
    const float worldHeight = std::max(state.worldMaxY - state.worldMinY, 0.000001f);
    float u = (worldX - state.worldMinX) / worldWidth;
    float v = (worldY - state.worldMinY) / worldHeight;

    if (state.flipU)
    {
        u = 1.0f - u;
    }

    if (state.flipV)
    {
        v = 1.0f - v;
    }

    return clamp ? GameplayMinimapPoint{std::clamp(u, 0.0f, 1.0f), std::clamp(v, 0.0f, 1.0f)}
        : GameplayMinimapPoint{u, v};
}

// The party heading as it appears on the map image, in the convention of the MAPDIR arrows (+X right, +Y up).
// Mirrors the image flips the position goes through, so a flipped map (MM9 exteriors are drawn rotated 180 degrees)
// shows the arrow pointing where the party walks.
inline float gameplayMinimapDisplayYaw(const GameplayMinimapState &state, float worldYawRadians)
{
    const float screenRight = std::cos(worldYawRadians) * (state.flipU ? -1.0f : 1.0f);
    const float screenUp = std::sin(worldYawRadians) * (state.flipV ? 1.0f : -1.0f);
    return std::atan2(screenUp, screenRight);
}

// Which of the eight MAPDIR arrows a yaw points along (0-7, counter-clockwise from +X with +Y up).
inline int gameplayMinimapArrowIndex(float yawRadians)
{
    constexpr float Pi = 3.14159265358979323846f;
    float normalizedYaw = std::fmod(yawRadians, Pi * 2.0f);

    if (normalizedYaw < 0.0f)
    {
        normalizedYaw += Pi * 2.0f;
    }

    return static_cast<int>(std::lround(normalizedYaw / (Pi / 4.0f))) % 8;
}

inline GameplayMinimapPoint gameplayMinimapUvToWorld(
    const GameplayMinimapState &state,
    float u,
    float v)
{
    if (state.flipU)
    {
        u = 1.0f - u;
    }

    if (state.flipV)
    {
        v = 1.0f - v;
    }

    return {
        state.worldMinX + u * (state.worldMaxX - state.worldMinX),
        state.worldMinY + v * (state.worldMaxY - state.worldMinY)
    };
}

inline GameplayMinimapPoint gameplayMinimapUvToOutdoorRevealUv(
    const GameplayMinimapState &state,
    float u,
    float v)
{
    // Saved outdoor exploration always uses the terrain frame (the native +/-32768 world extent on a classic map),
    // independently of the presentation image's crop, aspect ratio or flips.
    const GameplayMinimapPoint world = gameplayMinimapUvToWorld(state, u, v);
    const float halfExtent = state.revealHalfExtent;
    return {
        std::clamp((world.x + halfExtent) / (halfExtent * 2.0f), 0.0f, 0.999999f),
        std::clamp((halfExtent - world.y) / (halfExtent * 2.0f), 0.0f, 0.999999f)
    };
}
}
