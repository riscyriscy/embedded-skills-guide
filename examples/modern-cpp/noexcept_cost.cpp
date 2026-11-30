// A function that calls code that may throw, with and without noexcept. Compile it with and
// without -fno-exceptions and compare the sections.
int may_throw(int value); // defined elsewhere, not known to the compiler

int plain(int value)
{
    return may_throw(value) + 1;
}

int marked(int value) noexcept
{
    return may_throw(value) + 1;
}

#ifdef THROWS
int thrower(int value)
{
    if (value < 0) {
        throw value;
    }
    return value;
}
#endif
