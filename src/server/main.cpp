#define SDL_MAIN_USE_CALLBACKS

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <filesystem>

#include "utils/logger.hpp"

#include "settings/locations.hpp"

SDL_AppResult SDL_AppInit(void** /*appState*/, int /*argc*/, char** /*argv*/) {
    // LOGGER //
    LOGGER.set_logfile(LOCATIONS["log_dir"].get<std::filesystem::path>() / "server.log"); // Logger function has its own error handling

    LOG(LogLevel::Info, "Hello World from TDServer!");
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void* /*appState*/) {
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void* /*appState*/, SDL_Event* event) {
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* /*appstate*/, SDL_AppResult /*result*/) {
    LOG(LogLevel::Info, "Cleaning up");
}