#pragma once

class Shape
{
public:
    virtual ~Shape() = default;

    /** Area of the shape in square units. */
    virtual double area() const;
};

double scaleArea (double factor);
