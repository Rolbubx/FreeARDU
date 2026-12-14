#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include <stdint.h>
#include "../displaydetector/displaydetector.h"
#include "../thirdparty/ugui/ugui.h"
#include "../drivers/driver.h"

// Pixel buffer + uGUI backend. Drawing goes into the buffer (and through the
// draw hooks); flush() streams the buffer to the display controller driver.
class DisplayDriver {
public:
    DisplayDriver();

    // Starts the display driver through the driver system (pins, hooks).
    int init();

    // Streams the pixel buffer to the active display controller
    int flush();

    // Accessors
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    bool isInitialized() const { return initialized; }

    // uGUI pixel callback
    static void drawPixelCallback(UG_S16 x, UG_S16 y, UG_COLOR c);

    // Called by the display driver's startup / shutdown
    int startHardware();
    void stopHardware();

private:
    void detectSize();

    ScreenDetectionResult screenInfo;
    bool initialized;
    unsigned int width;
    unsigned int height;

    UG_GUI gui;
};

extern DisplayDriver display;

#endif // FRAMEBUFFER_H
