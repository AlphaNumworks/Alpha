#pragma once

#include "kandinsky/point.h"

namespace Sprites
{

    class Shape
    {
        public:
            Shape(KDCoordinate x, KDCoordinate y) : m_x(x), m_y(y) {}

            KDPoint getPosition(void) const
            {
                return KDPoint(m_x, m_y);
            }

        private:
            KDCoordinate m_x, m_y;
    };

}
