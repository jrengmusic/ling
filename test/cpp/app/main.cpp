#include "../base/Shape.h"
#include "../derived/Square.h"
#include "../platform/Platform.h"

double totalArea()
{
    Square square = makeSquare (3.0);
    return square.area() + scaleArea (2.0) + platformTag();
}

int main()
{
    return totalArea() > 0.0 ? 0 : 1;
}
