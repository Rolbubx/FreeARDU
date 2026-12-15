#ifndef FREEARDU_TOPBAR_H
#define FREEARDU_TOPBAR_H

#ifdef __cplusplus
extern "C" {
#endif

#define TOPBAR_HEIGHT 14

// Draws the grey bar at the top of the screen: "FreeARDU" on the left,
// the local time in the centre. Call after the wallpaper is drawn.
void topbar_draw(void);

// Redraws the bar when the displayed minute changed. Cheap to call often.
void topbar_update(void);

#ifdef __cplusplus
}
#endif

#endif
