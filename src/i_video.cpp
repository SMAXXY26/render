// Platform layer. This is the ONLY file in the project that knows SDL exists.
// It owns the screen buffer and the palette, and converts palette indices to
// ARGB pixels at present time. Everything above it is pure math on a byte array.
#include "i_video.h"   // own header first: catches missing includes in the header
#include <SDL2/SDL.h>
#include <cstdio>      // fprintf, stderr
#include <cstdlib>     // exit

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static uint32_t argb[SCREENWIDTH * SCREENHEIGHT]; // The expansion buffer
static uint32_t palette[256];
byte *screen = nullptr;

// Builds a default 256-colour palette as 8 hue ramps of 32 brightness steps.
//
// INVARIANT (Phase 7 depends on this): each block of 32 entries must be a
// smooth black -> full-hue ramp of ONE hue, and the blocks must be contiguous.
// Colormap lighting darkens a pixel by walking DOWN its ramp -- subtracting a
// light level from the palette index. If the ramps are reordered or broken up,
// that trick stops working and lighting becomes impossible without rewriting it.
static void palette_generator() {
    // Base colour of each ramp at full brightness (level 31).
    static const byte hues[8][3] = {
        { 255, 255, 255 },  // 0: grey / white
        { 255,  32,  32 },  // 1: red
        {  32, 255,  32 },  // 2: green
        {  64,  96, 255 },  // 3: blue
        { 160, 112,  64 },  // 4: brown
        { 255, 224,  64 },  // 5: yellow
        {  64, 224, 255 },  // 6: cyan
        { 224,  64, 224 },  // 7: magenta
    };

    for (int h = 0; h < 8; h++) {
        for (int l = 0; l < 32; l++) {
            // l == 0 gives black, l == 31 gives the full hue.
            float scale = l / 31.0f;

            byte r = (byte)(hues[h][0] * scale);
            byte g = (byte)(hues[h][1] * scale);
            byte b = (byte)(hues[h][2] * scale);

            // 0xFF alpha: SDL_PIXELFORMAT_ARGB8888 is a uint32_t as 0xAARRGGBB.
            palette[h * 32 + l] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
    }
}
void I_InitGraphics() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        exit(1);
    }

    // 1280x960 is 4:3 on purpose. Doom's 320x200 was shown on a 4:3 monitor, so
    // its pixels were stretched 1.2x vertically, and the Phase 4 projection math
    // assumes that. A 16:9 window would silently squash all the geometry.
    window = SDL_CreateWindow("render",
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              1280, 960,
                              SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        exit(1);
    }

    renderer = SDL_CreateRenderer(window, -1,
                                  SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        exit(1);
    }

    // Letterbox to keep 4:3 no matter how the window is resized.
    SDL_RenderSetLogicalSize(renderer, SCREENWIDTH, SCREENHEIGHT);

    // Note the size: the texture is our 320x200 buffer, NOT the window size.
    // SDL scales it up on the GPU for free, so we only ever shade 64000 pixels.
    texture = SDL_CreateTexture(renderer,
                                SDL_PIXELFORMAT_ARGB8888,
                                SDL_TEXTUREACCESS_STREAMING,
                                SCREENWIDTH, SCREENHEIGHT);
    if (!texture) {
        fprintf(stderr, "SDL_CreateTexture: %s\n", SDL_GetError());
        exit(1);
    }

    // The trailing () zero-initialises; without it the first frame is confetti.
    screen = new byte[SCREENWIDTH * SCREENHEIGHT]();

    palette_generator();
}

void I_SetPalette(byte *pal){
    for(int i=0;i<256;i++){
        palette[i]=0xFF000000 | (pal[i*3]<<16) | (pal[i*3+1]<<8) | (pal[i*3+2]);
    }
}

void I_FinishUpdate(){
    for(int i=0;i <SCREENWIDTH * SCREENHEIGHT;i++){
        argb[i]=palette[screen[i]];
    }
    SDL_UpdateTexture(texture, NULL, argb, SCREENWIDTH * sizeof(uint32_t));
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

bool I_PollEvents(){
    SDL_Event event;
    while(SDL_PollEvent(&event)){
        if(event.type == SDL_QUIT){
            return false;
        }
        if(event.type == SDL_KEYDOWN && event.key.keysym.sym== SDLK_ESCAPE){
            return false;
        }
    }
    return true;
}

void I_ShutdownGraphics(){
    delete[] screen;
    screen=nullptr;
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
