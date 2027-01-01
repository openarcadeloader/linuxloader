#pragma once
#include <stdbool.h>

typedef struct
{
    int W;
    int H;
    int X;
    int Y;
} Dest;

extern Dest dest;
extern int drawableW;
extern int drawableH;
extern int blitWidth;
extern int blitHeight;
extern int renderWidth;
extern int renderHeight;
extern int fboInitialized;
extern unsigned int fboId;
extern int gameIsOutrunChihiroMode;
// The light gun border goes around the picture, not the window.
extern int blitBorderOnPicture;
// The picture stretched over the whole window, its shape not kept.
extern int blitFillWindow;

void initBlitting();
int blitRedirectDefaultFramebuffer(unsigned int target, unsigned int framebuffer);
void blitSetWidthandHeightSize();
int blitInitializeFbo();
void blitStretch();
void blitWindowToRender(float windowX, float windowY, float *renderX, float *renderY);
float blitGunToPicture(int vertical, float v);
void blitRenderToWindow(float renderX, float renderY, float *windowX, float *windowY);
