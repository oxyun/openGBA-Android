#include "gba/Gba.hpp"

#include <SDL3/SDL.h>

#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>

namespace {
constexpr int WindowWidth = 1280;
constexpr int WindowHeight = 760;

struct UiState {
    Gba* gba = nullptr;
    bool paused = false;
    std::string romPath;
    std::string romName = "NO ROM LOADED";
    std::string message;
};

struct Button {
    SDL_FRect rect;
    const char* label;
};

u16 keyboardToKeyMask(const bool* keys, int keyCount) {
    auto pressed = [&](SDL_Scancode code) {
        return code >= 0 && code < keyCount && keys[code];
    };

    u16 mask = 0xffff;
    if (pressed(SDL_SCANCODE_Z)) mask &= ~(1u << 0);
    if (pressed(SDL_SCANCODE_X)) mask &= ~(1u << 1);
    if (pressed(SDL_SCANCODE_BACKSPACE)) mask &= ~(1u << 2);
    if (pressed(SDL_SCANCODE_RETURN)) mask &= ~(1u << 3);
    if (pressed(SDL_SCANCODE_RIGHT)) mask &= ~(1u << 4);
    if (pressed(SDL_SCANCODE_LEFT)) mask &= ~(1u << 5);
    if (pressed(SDL_SCANCODE_UP)) mask &= ~(1u << 6);
    if (pressed(SDL_SCANCODE_DOWN)) mask &= ~(1u << 7);
    if (pressed(SDL_SCANCODE_S)) mask &= ~(1u << 8);
    if (pressed(SDL_SCANCODE_A)) mask &= ~(1u << 9);
    return mask;
}

bool pointInRect(float x, float y, const SDL_FRect& rect) {
    return x >= rect.x && x < rect.x + rect.w &&
           y >= rect.y && y < rect.y + rect.h;
}

void loadRom(UiState& ui, const char* path) {
    if (!path) return;
    if (ui.gba->loadRom(path)) {
        ui.romPath = path;
        ui.romName = std::filesystem::path(path).filename().string();
        ui.paused = false;
        ui.message = "GBA ROM LOADED";
    } else {
        ui.romPath.clear();
        ui.romName = "UNSUPPORTED ROM";
        ui.message = "SELECT A .GBA FILE";
        ui.paused = true;
        std::cerr << "Unsupported or invalid GBA ROM: " << path << '\n';
    }
}

void openCallback(void* userdata, const char* const* filelist, int) {
    if (!filelist || !filelist[0]) return;
    loadRom(*static_cast<UiState*>(userdata), filelist[0]);
}

void openRomDialog(SDL_Window* window, UiState& ui) {
    const SDL_DialogFileFilter filters[] = {
        {"GBA ROM", "gba"},
        {"All files", "*"},
    };
    SDL_ShowOpenFileDialog(openCallback, &ui, window, filters, 2, nullptr, false);
}

void reset(UiState& ui) {
    ui.gba->reset();
    if (!ui.romPath.empty()) {
        ui.gba->loadRom(ui.romPath);
    }
    ui.paused = false;
}

void drawRect(SDL_Renderer* renderer, const SDL_FRect& rect,
              Uint8 r, Uint8 g, Uint8 b, Uint8 a = 255) {
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
    SDL_RenderFillRect(renderer, &rect);
}

void drawButton(SDL_Renderer* renderer, const Button& button, bool hover, bool active = false) {
    Uint8 r = active ? 58 : (hover ? 61 : 45);
    Uint8 g = active ? 130 : (hover ? 68 : 52);
    Uint8 b = active ? 246 : (hover ? 88 : 70);
    drawRect(renderer, button.rect, r, g, b);

    const float textScale = 2.0f;
    const float textWidth = std::strlen(button.label) * 8.0f * textScale;
    float textX = button.rect.x + (button.rect.w - textWidth) * 0.5f;
    float textY = button.rect.y + (button.rect.h - 8.0f * textScale) * 0.5f;
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDebugText(renderer, textX, textY, button.label);
}

void drawPanel(SDL_Renderer* renderer, const SDL_FRect& rect) {
    drawRect(renderer, rect, 21, 27, 38);
    SDL_SetRenderDrawColor(renderer, 52, 61, 78, 255);
    SDL_RenderRect(renderer, &rect);
}

void drawKey(SDL_Renderer* renderer, float x, float y, float w,
             const char* label, const char* action) {
    drawRect(renderer, {x, y, w, 34}, 38, 44, 58);
    SDL_SetRenderDrawColor(renderer, 82, 91, 112, 255);
    SDL_FRect border{x, y, w, 34};
    SDL_RenderRect(renderer, &border);
    SDL_RenderDebugText(renderer, x + 10, y + 13, label);
    SDL_RenderDebugText(renderer, x + 58, y + 13, action);
}
}

int main(int argc, char** argv) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL init failed: " << SDL_GetError() << '\n';
        return EXIT_FAILURE;
    }

    SDL_Window* window = SDL_CreateWindow(
        "GBAemu",
        WindowWidth,
        WindowHeight,
        SDL_WINDOW_RESIZABLE);
    if (!window) {
        SDL_Quit();
        return EXIT_FAILURE;
    }
    SDL_SetWindowMinimumSize(window, 960, 620);

    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return EXIT_FAILURE;
    }

    SDL_Texture* texture = SDL_CreateTexture(
        renderer, SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_STREAMING, 240, 160);
    if (!texture) {
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return EXIT_FAILURE;
    }

    Gba gba;
    gba.reset();
    UiState ui;
    ui.gba = &gba;
    if (argc > 1) loadRom(ui, argv[1]);

    const Button openButton{{16, 16, 150, 48}, "OPEN ROM"};
    const Button pauseButton{{178, 16, 150, 48}, "PAUSE"};
    const Button resetButton{{340, 16, 150, 48}, "RESET"};
    const Button exitButton{{502, 16, 150, 48}, "EXIT"};

    float mouseX = 0;
    float mouseY = 0;
    u16 touchMask = 0xffff;
    bool running = true;
    Uint64 lastFrame = SDL_GetTicks();

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (event.type == SDL_EVENT_MOUSE_MOTION) {
                mouseX = event.motion.x;
                mouseY = event.motion.y;
            } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                       event.button.button == SDL_BUTTON_LEFT) {
                mouseX = event.button.x;
                mouseY = event.button.y;
                if (pointInRect(mouseX, mouseY, openButton.rect)) {
                    openRomDialog(window, ui);
                } else if (pointInRect(mouseX, mouseY, pauseButton.rect)) {
                    ui.paused = !ui.paused;
                } else if (pointInRect(mouseX, mouseY, resetButton.rect)) {
                    reset(ui);
                } else if (pointInRect(mouseX, mouseY, exitButton.rect)) {
                    running = false;
                }
            } else if (event.type == SDL_EVENT_DROP_FILE) {
                loadRom(ui, event.drop.data);
            } else if (event.type == SDL_EVENT_FINGER_DOWN ||
                       event.type == SDL_EVENT_FINGER_MOTION ||
                       event.type == SDL_EVENT_FINGER_UP) {
                int windowWidth = 0;
                int windowHeight = 0;
                SDL_GetWindowSize(window, &windowWidth, &windowHeight);
                float x = event.tfinger.x * windowWidth;
                float y = event.tfinger.y * windowHeight;
                touchMask = 0xffff;

                if (event.type != SDL_EVENT_FINGER_UP) {
                    const float dpadSize = windowWidth * 0.22f;
                    const float dpadX = windowWidth * 0.05f;
                    const float dpadY = windowHeight - dpadSize - windowHeight * 0.05f;
                    if (x >= dpadX && x < dpadX + dpadSize &&
                        y >= dpadY && y < dpadY + dpadSize) {
                        float px = (x - dpadX) / dpadSize;
                        float py = (y - dpadY) / dpadSize;
                        if (px < 0.33f) touchMask &= ~(1u << 5);
                        if (px > 0.67f) touchMask &= ~(1u << 4);
                        if (py < 0.33f) touchMask &= ~(1u << 6);
                        if (py > 0.67f) touchMask &= ~(1u << 7);
                    }

                    const float actionSize = windowWidth * 0.10f;
                    const float actionY = windowHeight - actionSize * 2.2f;
                    const float bX = windowWidth - actionSize * 2.7f;
                    const float aX = windowWidth - actionSize * 1.25f;
                    if (y >= actionY && y < actionY + actionSize) {
                        if (x >= bX && x < bX + actionSize) touchMask &= ~(1u << 1);
                        if (x >= aX && x < aX + actionSize) touchMask &= ~(1u << 0);
                    }
                }
            } else if (event.type == SDL_EVENT_KEY_DOWN) {
                if (event.key.key == SDLK_F5) reset(ui);
                if (event.key.key == SDLK_F6) ui.paused = !ui.paused;
                if (event.key.key == SDLK_O &&
                    (event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI))) {
                    openRomDialog(window, ui);
                }
                if (event.key.key == SDLK_ESCAPE) running = false;
            }
        }

        Uint64 now = SDL_GetTicks();
        if (!ui.paused && now - lastFrame >= 16) {
            gba.runFrame();
            gba.clearFrameReady();
            lastFrame = now;
        }

        int keyCount = 0;
        const bool* keys = SDL_GetKeyboardState(&keyCount);
        if (!ui.paused) {
            u16 keyMask = keyboardToKeyMask(keys, keyCount) & touchMask;
            gba.setKeyMask(keyMask);
        }

        void* pixels = nullptr;
        int pitch = 0;
        if (SDL_LockTexture(texture, nullptr, &pixels, &pitch)) {
            const u32* source = gba.frameRgb();
            auto* destination = static_cast<u32*>(pixels);
            if (pitch == 240 * static_cast<int>(sizeof(u32))) {
                std::memcpy(destination, source, 240 * 160 * sizeof(u32));
            } else {
                for (int y = 0; y < 160; ++y) {
                    std::memcpy(static_cast<u8*>(pixels) + y * pitch,
                                source + y * 240, 240 * sizeof(u32));
                }
            }
            SDL_UnlockTexture(texture);
        }

        int windowWidth = 0;
        int windowHeight = 0;
        SDL_GetWindowSize(window, &windowWidth, &windowHeight);
        SDL_SetRenderDrawColor(renderer, 13, 17, 24, 255);
        SDL_RenderClear(renderer);

        drawRect(renderer, {0, 0, static_cast<float>(windowWidth), 80}, 24, 30, 43);
        drawButton(renderer, openButton, pointInRect(mouseX, mouseY, openButton.rect));
        drawButton(renderer, pauseButton, pointInRect(mouseX, mouseY, pauseButton.rect), ui.paused);
        drawButton(renderer, resetButton, pointInRect(mouseX, mouseY, resetButton.rect));
        drawButton(renderer, exitButton, pointInRect(mouseX, mouseY, exitButton.rect));

        const float sideWidth = 280.0f;
        const float canvasX = 16.0f;
        const float canvasY = 96.0f;
        const float canvasWidth = static_cast<float>(windowWidth) - sideWidth - 32.0f;
        const float canvasHeight = static_cast<float>(windowHeight) - canvasY - 16.0f;

        SDL_FRect canvasRect{canvasX, canvasY,
                             canvasWidth > 0 ? canvasWidth : 240,
                             canvasHeight > 0 ? canvasHeight : 160};
        drawRect(renderer, canvasRect, 5, 8, 12);
        SDL_RenderTexture(renderer, texture, nullptr, &canvasRect);

        const float sideX = canvasX + canvasRect.w + 16.0f;
        const float sideHeight = canvasRect.h;

        drawPanel(renderer, {sideX, canvasY, sideWidth - 16.0f, 154});
        SDL_RenderDebugText(renderer, sideX + 16, canvasY + 18, "EMU STATUS");
        drawRect(renderer, {sideX + 16, canvasY + 48, 12, 12},
                 ui.romPath.empty() ? 235 : 74,
                 ui.romPath.empty() ? 179 : 222,
                 82);
        SDL_RenderDebugText(renderer, sideX + 36, canvasY + 48,
                            ui.paused ? "PAUSED" : (ui.romPath.empty() ? "WAITING" : "RUNNING"));
        SDL_RenderDebugText(renderer, sideX + 16, canvasY + 82,
                            ui.romName.substr(0, 25).c_str());
        SDL_RenderDebugText(renderer, sideX + 16, canvasY + 112, "F6 PAUSE  F5 RESET");
        if (!ui.message.empty()) {
            SDL_RenderDebugText(renderer, sideX + 16, canvasY + 136,
                                ui.message.substr(0, 25).c_str());
        }

        drawPanel(renderer, {sideX, canvasY + 166, sideWidth - 16.0f, 318});
        SDL_RenderDebugText(renderer, sideX + 16, canvasY + 184, "CONTROLS");
        drawKey(renderer, sideX + 16, canvasY + 214, 232, "Z", "A");
        drawKey(renderer, sideX + 16, canvasY + 252, 232, "X", "B");
        drawKey(renderer, sideX + 16, canvasY + 290, 232, "ENTER", "START");
        drawKey(renderer, sideX + 16, canvasY + 328, 232, "BKSP", "SELECT");
        drawKey(renderer, sideX + 16, canvasY + 366, 232, "ARROWS", "DPAD");
        drawKey(renderer, sideX + 16, canvasY + 404, 232, "A / S", "L / R");

        drawPanel(renderer, {sideX, canvasY + 496, sideWidth - 16.0f,
                             sideHeight - 496});
        SDL_RenderDebugText(renderer, sideX + 16, canvasY + 514, "DRAG AND DROP");
        SDL_RenderDebugText(renderer, sideX + 16, canvasY + 542, ".GBA ROM FILES");
        SDL_RenderDebugText(renderer, sideX + 16, canvasY + 588, "OPEN SOURCE ALPHA");

#ifdef __ANDROID__
        const float dpadSize = static_cast<float>(windowWidth) * 0.22f;
        const float dpadX = static_cast<float>(windowWidth) * 0.05f;
        const float dpadY = static_cast<float>(windowHeight) - dpadSize - static_cast<float>(windowHeight) * 0.05f;
        drawRect(renderer, {dpadX + dpadSize * 0.34f, dpadY,
                            dpadSize * 0.32f, dpadSize}, 55, 65, 82, 180);
        drawRect(renderer, {dpadX, dpadY + dpadSize * 0.34f,
                            dpadSize, dpadSize * 0.32f}, 55, 65, 82, 180);

        const float actionSize = static_cast<float>(windowWidth) * 0.10f;
        const float actionY = static_cast<float>(windowHeight) - actionSize * 2.2f;
        drawRect(renderer, {static_cast<float>(windowWidth) - actionSize * 2.7f,
                            actionY, actionSize, actionSize}, 210, 70, 90, 190);
        drawRect(renderer, {static_cast<float>(windowWidth) - actionSize * 1.25f,
                            actionY - actionSize * 0.55f, actionSize, actionSize},
                 58, 130, 246, 190);
        SDL_RenderDebugText(renderer,
                            static_cast<float>(windowWidth) - actionSize * 2.7f + actionSize * 0.38f,
                            actionY + actionSize * 0.38f, "B");
        SDL_RenderDebugText(renderer,
                            static_cast<float>(windowWidth) - actionSize * 1.25f + actionSize * 0.38f,
                            actionY - actionSize * 0.55f + actionSize * 0.38f, "A");
#endif

        SDL_RenderPresent(renderer);
        SDL_Delay(1);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return EXIT_SUCCESS;
}
