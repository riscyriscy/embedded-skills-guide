// An index outside a four byte array, read three ways, with exceptions off. ACCESS=0 is
// operator[] of std::array, ACCESS=1 is operator[] of std::span, ACCESS=2 is at().
// Build it also with -D_GLIBCXX_ASSERTIONS, which makes the library check operator[].
#include <array>
#include <cstdint>
#include <span>

extern "C" {
#include "platform.h"
}

#ifndef ACCESS
#define ACCESS 0
#endif

/* The C library calls abort() when a check fails, and the library of the toolchain has no
   _exit, _kill or _getpid. A project that uses at() or asserts needs its own abort. */
extern "C" [[noreturn]] void abort(void)
{
    plat_puts("abort called");
    plat_exit(134);
}

/* The array and the four bytes after it, which the program does not own. */
struct Box {
    std::array<std::uint8_t, 4> data;
    std::uint8_t neighbour[4];
};
static Box box = {{1, 2, 3, 4}, {0xEE, 0xEE, 0xEE, 0xEE}};
static volatile unsigned index_in = 4; /* one past the end */

int main()
{
    std::uint8_t value = 0;
#if ACCESS == 0
    value = box.data[index_in];
#elif ACCESS == 1
    std::span<std::uint8_t> view(box.data);
    value = view[index_in];
#else
    value = box.data.at(index_in);
#endif
    plat_puts(value == 0xEEu ? "read the byte after the array: 0xEE"
                             : "read another value");
    plat_exit(0);
}
