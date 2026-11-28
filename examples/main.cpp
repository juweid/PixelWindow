#include "PixelWindow/PixelWindow.h"

int main() {
    pw::PixelWindow w(640, 480, "Hello PixelWindow", false);

    while (w.isActive()) {
        w.makeCurrent();
        w.pollEvents();

        w.beginFrame();
        w.setBackgroundColor(0);

        w.setPixel(100, 100, 0xFFFF0000);

        w.endFrame();
    }

    return 0;
}