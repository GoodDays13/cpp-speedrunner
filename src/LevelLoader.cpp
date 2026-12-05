#include "LevelLoader.h"
#include "LevelData.h"
#include <SDL3/SDL_stdinc.h>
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
        if (stream) {
            result = loadBinaryLevel(stream);
        }
    } else {
        SDL_SetError("Unknown level format");
    }

    if (stream) SDL_CloseIO(stream);

    if (result == std::nullopt)
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Error trying to load %s: %s", levelName.c_str(), SDL_GetError());

    return result;
}

std::optional<LevelData> LevelLoader::loadBinaryLevel(SDL_IOStream* stream) {
    char magic[4];
    Uint32 version;
    LevelData level_data;
    ObjectData obj;
    if (SDL_ReadIO(stream, magic, 4) != 4 || SDL_memcmp(magic, "SRLV", 4)) {
        SDL_SetError("Not a level file");
        return std::nullopt;
    }
    if (!SDL_ReadU32LE(stream, &version) || version != 1) {
        SDL_SetError("Unsupported level version");
        return std::nullopt;
    }

    size_t fixed_size = sizeof(level_data) - sizeof(level_data.objects);
    if (SDL_ReadIO(stream, &level_data, fixed_size) != fixed_size) {
        SDL_SetError("Level file is truncated");
        return std::nullopt;
    }
    while (SDL_ReadIO(stream, &obj, sizeof(struct ObjectData)) == sizeof(struct ObjectData)) {
        level_data.objects.push_back(obj);
    }
    return level_data;
}
