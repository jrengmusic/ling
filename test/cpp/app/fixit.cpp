extern "C" int printf (const char* format, ...);

int fixitValue()
{
    return printf ("%d", 1.0);
}
