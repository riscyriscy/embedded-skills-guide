// Placement new in storage that the program owns, and the three things that the language
// leaves to the programmer: the size of the storage, its alignment, and the destructor call.
// A Pump holds a 64 bit counter, so it wants 8 byte alignment.
//   -DSLOT=1  puts the object one byte off an aligned address, as a buffer carved out of a
//             larger byte array can be.
//   -DSMALL=1 gives the object 8 bytes of storage for an object of 16 bytes.
#include <cstdint>
#include <new>

extern "C" {
#include "platform.h"
}

#ifndef SLOT
#define SLOT 0
#endif

struct Pump {
    std::uint64_t total;
    std::uint32_t id;
    explicit Pump(std::uint32_t number) : total(0), id(number) {}
    ~Pump() { plat_puts("pump destroyed"); }
    void add(std::uint32_t amount) { total += amount; }
};

#ifdef SMALL
static unsigned char tiny[8];
#else
alignas(Pump) static unsigned char arena[sizeof(Pump) + 8];
#endif

int main()
{
#ifdef SMALL
    Pump *pump = new (tiny) Pump(7);
#else
    static_assert(alignof(Pump) == 8, "the arena below is aligned for 8");
    Pump *pump = new (arena + SLOT) Pump(7);
#endif
    pump->add(5);
    plat_puts(pump->total == 5u ? "pump works" : "pump broken");
    pump->~Pump(); /* for storage that new did not allocate, nothing else calls this */
    plat_exit(0);
}
