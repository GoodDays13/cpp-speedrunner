#include "LevelLoader.h"
#include "LevelData.h"
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_log.h>
#include <optional>
#include <string>

std::optional<LevelData> LevelLoader::loadLevel(const std::string& levelName) {
    SDL_IOStream* stream = nullptr;
    std::optional<LevelData> result = std::nullopt;
    std::string levelPath = SDL_GetBasePath();
    levelPath += "assets/levels/" + levelName;

    if (levelName.ends_with(".bin") || levelName.ends_with(".lvl")) {
        stream = SDL_IOFromFile(levelPath.c_str(), "rb");
        if (!stream) {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", SDL_GetError());
        } else {
            result = loadBinaryLevel(stream);
        }
    } else {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Unknown level format: %s", levelName.c_str());
    }

    if (stream) SDL_CloseIO(stream);

    return result;
}

std::optional<LevelData> LevelLoader::loadBinaryLevel(SDL_IOStream* stream) {
    LevelData level_data;
    SDL_ReadIO(stream, &level_data, sizeof(LevelData) - sizeof(std::vector<struct ObjectData>));
    ObjectData obj;
    while (SDL_ReadIO(stream, &obj, sizeof(struct ObjectData)) == sizeof(struct ObjectData)) {
        level_data.objects.push_back(obj);
    }
    return level_data;
}
