#pragma once

#include "Shape.hpp"

namespace Sprites
{

    class RectShape : public Shape
    {
        public:
            RectShape(KDCoordinate x, KDCoordinate y, KDCoordinate w, KDCoordinate h);
    };

}
