#pragma once

#include "game/world/WorldDatabase.h"
#include "engine/AssetFileSystem.h"

namespace OpenYAMM::Game
{
struct WorldAtlasPresentation
{
    std::string worldId;
    std::string name;
    // Empty means a native overview assembled from discovered regional maps.
    std::string overviewTexture;
    std::vector<WorldMapPresentation> maps;
};

// The catalog a world ships (engine/world/atlas/<worldId>.yml) is what offers it the Atlas: a world without one has
// no Atlas, never another world's. The gameplay side asks this before showing the journal's Atlas button.
bool hasWorldAtlasCatalog(const Engine::AssetFileSystem &assets, const std::string &worldId);
WorldAtlasPresentation parseWorldAtlasPresentation(const std::string &text, const std::string &worldId);
WorldAtlasPresentation loadWorldAtlasPresentation(const Engine::AssetFileSystem &assets, const std::string &worldId);
}
