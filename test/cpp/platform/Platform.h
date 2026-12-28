#pragma once

int appleTag();
int otherTag();

inline int platformTag()
{
#if defined (_WIN32)
    return otherTag();
#else
    return appleTag();
#endif
}
