#pragma once
#include "../base/Shape.h"

class Square : public Shape
{
public:
    explicit Square (double sideLength);
    double area() const override;

private:
    double side;
};

Square makeSquare (double sideLength);
