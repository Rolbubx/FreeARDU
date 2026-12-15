#ifndef FREEARDU_CLOCKUI_H
#define FREEARDU_CLOCKUI_H

#ifdef __cplusplus
extern "C" {
#endif

// Full-screen setup UI: pick the timezone and the local time, then confirm
// with OK. Mouse (click the buttons) or keyboard:
//   Up/Down  move between fields      Left/Right  change the value
//   Enter    confirm                   (UART: w/s, a/d, Enter)
// Sets the clock (clock_set) before returning. Needs a display.
void clockui_run(void);

#ifdef __cplusplus
}
#endif

#endif
