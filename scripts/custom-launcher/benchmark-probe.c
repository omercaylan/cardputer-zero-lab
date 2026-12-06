/* Simulator-only instrumentation. This library is never linked into APPLaunch. */
#define _GNU_SOURCE
#include <SDL.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

static FILE *frames;
static const char *control_path;
static int navigation_keys;
static Uint64 next_key;

static void save_preview(SDL_Renderer *renderer)
{
    const char *path = getenv("ZERO_SCREENSHOT");
    if (!path) return;
    int width, height;
    if (SDL_GetRendererOutputSize(renderer, &width, &height) != 0) return;
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(
        0, width, height, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surface) return;
    if (!SDL_RenderReadPixels(renderer, NULL, surface->format->format,
                              surface->pixels, surface->pitch))
        SDL_SaveBMP(surface, path);
    SDL_FreeSurface(surface);
}

void SDL_RenderPresent(SDL_Renderer *renderer)
{
    static void (*present)(SDL_Renderer *);
    if (!present) {
        present = dlsym(RTLD_NEXT, "SDL_RenderPresent");
        frames = fopen(getenv("ZERO_FRAMES"), "w");
        control_path = getenv("ZERO_NAVIGATE");
        if (!frames) abort();
        setvbuf(frames, NULL, _IOLBF, 0);
    }
    static int captured;
    if (!captured && navigation_keys >= 2 && getenv("ZERO_SCREENSHOT")) {
        save_preview(renderer);
        captured = 1;
    }
    present(renderer);
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    fprintf(frames, "%lld\n", (long long)now.tv_sec * 1000000000 + now.tv_nsec);
}

int SDL_PollEvent(SDL_Event *event)
{
    static int (*poll)(SDL_Event *);
    if (!poll) poll = dlsym(RTLD_NEXT, "SDL_PollEvent");
    if (control_path && event && navigation_keys < 16 &&
        SDL_GetTicks64() >= next_key && access(control_path, F_OK) == 0) {
        /* Hold each key over multiple LVGL timer ticks. */
        const int right = (navigation_keys / 2) % 2 == 0;
        const int down = navigation_keys % 2 == 0;
        SDL_Event key = {0};
        key.type = down ? SDL_KEYDOWN : SDL_KEYUP;
        key.key.state = down ? SDL_PRESSED : SDL_RELEASED;
        key.key.keysym.sym = right ? SDLK_RIGHT : SDLK_LEFT;
        key.key.keysym.scancode = right ? SDL_SCANCODE_RIGHT : SDL_SCANCODE_LEFT;
        SDL_PushEvent(&key);
        navigation_keys++;
        next_key = SDL_GetTicks64() + (down ? 70 : 430);
    }
    return poll(event);
}
