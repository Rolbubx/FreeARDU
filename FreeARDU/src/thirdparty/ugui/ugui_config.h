#ifndef __UGUI_CONFIG_H
#define __UGUI_CONFIG_H

/* -------------------------------------------------------------------------------- */
/* -- µGUI - Configuration --                                                    -- */
/* -------------------------------------------------------------------------------- */

/* Color schema */
/* Choose the color schema for your display */
#define USE_COLOR_RGB888   /* 24-bit RGB */
/* #define USE_COLOR_RGB565 */

/* Feature settings */
#define USE_PRERENDER_EVENT
#define USE_POSTRENDER_EVENT

/* Screen size */
/* These will be overridden by the driver initialization in FreeARDU */
#define USE_CONTROLS

/* Fonts: FONT_5X8 is used for text on screen (about 2 KB of flash) */
#define USE_FONT_5X8
/* Labels and buttons of the clock setup screen */
#define USE_FONT_8X12
/* Large title on the start screen (about 13 KB of flash) */
#define USE_FONT_16X26

/* Font tables live in flash (read-only data) */
#ifndef __UG_FONT_DATA
#define __UG_FONT_DATA const
#endif

#endif
