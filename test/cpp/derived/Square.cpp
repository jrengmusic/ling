#include "Square.h"

Square::Square (double sideLength) : side (sideLength)
{
}

double Square::area() const
{
    return side * side;
}

Square makeSquare (double sideLength)
{
    return Square (sideLength);
}
