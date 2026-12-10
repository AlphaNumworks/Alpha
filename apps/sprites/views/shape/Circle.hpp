#pragma once

#include "kandinsky/point.h"

namespace Sprites
{
    // https://dev.to/sjmulder/circle-drawing-algorithm-in-c-4057
    template <typename Plot>
    void plotCircle(KDPoint center, int radius, Plot plot)
    {
        if (radius == 0) {
            plot(center);
            return;
        }

        const int radiusSquared = radius * radius;
        int y = radius;
        for (int x = 0; x < y; ++x) {
            for (; y >= 0; --y) {
                plot(center.translatedBy(KDPoint(x, y)));
                plot(center.translatedBy(KDPoint(x, -y)));
                plot(center.translatedBy(KDPoint(-x, y)));
                plot(center.translatedBy(KDPoint(-x, -y)));
                plot(center.translatedBy(KDPoint(y, x)));
                plot(center.translatedBy(KDPoint(y, -x)));
                plot(center.translatedBy(KDPoint(-y, x)));
                plot(center.translatedBy(KDPoint(-y, -x)));

                if (x * x + (y - 1) * (y - 1) < radiusSquared) {
                    break;
                }
            }
        }
    }

}
