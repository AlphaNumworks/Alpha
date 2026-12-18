#pragma once

#include "kandinsky/point.h"

namespace Sprites
{
    // https://github.com/AlphaNumworks/Alpha/blob/alpha-master/kandinsky/src/context_circle.cpp
    template <typename Plot>
    void plotCircle(KDPoint center, int radius, Plot plot)
    {
        if (radius == 0) {
            plot(center);
            return;
        }

        int x = 0;
        int y = radius;
        int midpointError = 1 - radius;
        while (x <= y) {
            plot(center.translatedBy(KDPoint(x, y)));
            plot(center.translatedBy(KDPoint(x, -y)));
            plot(center.translatedBy(KDPoint(-x, y)));
            plot(center.translatedBy(KDPoint(-x, -y)));
            plot(center.translatedBy(KDPoint(y, x)));
            plot(center.translatedBy(KDPoint(y, -x)));
            plot(center.translatedBy(KDPoint(-y, x)));
            plot(center.translatedBy(KDPoint(-y, -x)));

            // not too big ahh
            if (midpointError >= 0) {
                --y;
                midpointError -= 2 * y;
            }
            ++x;
            midpointError += 2 * x + 1;
        }
    }

}
