#include "Shape.h"

double Shape::area() const
{
    return 0.0;
}

double scaleArea (double factor)
{
    double total = 0.0;

    for (int step = 0; step < 2; ++step)
    {
        total += factor;
    }

    if (total > 0.0)
    {
        return total;
    }

    return factor * 2.0;
}
