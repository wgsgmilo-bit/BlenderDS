#pragma once

#include <3ds.h>

#ifdef __cplusplus
extern "C" {
#endif

// Fills a rectangle. The colour is 0xRRGGBB.
void gx_fill(u8 *fb, int w, int h, int x0, int y0, int x1, int y1, u32 rgb);

// Vertical gradient between two 0xRRGGBB colours.
void gx_gradient(u8 *fb, int w, int h, u32 top, u32 bottom);

// One line of text. A-Z, 0-9 and . - : / ! ? are known, lower case becomes
// upper case. scale 2 is 10x14 pixels.
void gx_text(u8 *fb, int w, int h, int x, int y, const char *text, int scale, u32 rgb);

// Width in pixels that gx_text needs.
int gx_text_w(const char *text, int scale);

// Copies a w x h image (0xRRGGBB, first row first) to a screen framebuffer
// from gfxGetFramebuffer. The 3DS stores its screens rotated: the
// framebuffer is 240 pixels wide and 400 or 320 pixels tall.
void gx_blit(u8 *screen, const u8 *src, int w, int h);

#ifdef __cplusplus
}
#endif
