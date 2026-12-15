#ifndef FREEARDU_CURSOR_H
#define FREEARDU_CURSOR_H

#ifdef __cplusplus
extern "C" {
#endif

// Software mouse cursor drawn on top of the screen.
// The pixels under the cursor are saved before it is drawn and put back when
// it moves, so the background is not erased. The sprite is bitmaps/cursor.bmp,
// and its magenta (0xFF00FF) pixels are transparent.

// Places the cursor in the middle of the screen (hidden until cursor_show).
void cursor_init(void);

// Saves the background and draws the cursor at its position. Does not flush.
void cursor_show(void);

// Restores the background under the cursor. Does not flush.
void cursor_hide(void);

// Current tip position, in screen pixels.
void cursor_get_position(int *x, int *y);

// Moves the cursor by (dx, dy) pixels, clamped to the screen, and flushes.
void cursor_move_by(int dx, int dy);

// Reads all pending mouse events from the mouse driver, moves the cursor and
// flushes the display if it moved. Safe to call when no mouse is connected.
// Called from the UART wait loop (see uart_set_idle_hook).
void cursor_poll(void);

#ifdef __cplusplus
}
#endif

#endif // FREEARDU_CURSOR_H
