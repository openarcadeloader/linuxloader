#pragma once

#include <time.h>
#include <stdbool.h>
#include <SDL3/SDL_surface.h>

typedef struct
{
    float x, y;
    int width, height;

    unsigned int texture;
    unsigned int vao;
    unsigned int vbo;
    SDL_Surface *surface;
    time_t lastMovementTime;
    bool visible;
    // No picture configured: the loader's own, sized with the frame.
    bool drawn;
    // Its gun has aimed: hidden before (a player without a gun).
    bool aimed;
} Crosshair;

extern bool p1CrossHairInitialized;
extern bool p2CrossHairInitialized;

void initCrossHairs();
int loadCrosshairImage(int player, const char *filepath);
void updateCrosshairPosition(int player, float normX, float normY);
void renderCrosshairs(void);
void destroyCrosshairs(void);

void startPollingThread();
void stopPollingThread();

#ifdef __cplusplus
extern "C" void bridgeglDrawArrays(GLenum mode, GLint first, GLsizei count);
#endif
