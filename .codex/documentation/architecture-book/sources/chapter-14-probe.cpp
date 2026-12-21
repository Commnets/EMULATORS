#include <CORE/Memory.hpp>
#include <cassert>
#include <crtdbg.h>
#include <iostream>
using namespace MCHEmul;
#define CHECK(x) if (!(x)) { std::cerr << "Failed line " << __LINE__ << "\n"; return 1; }
int main ()
{
    _CrtSetReportMode (_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile (_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    using Store = PhysicalStorage;
    Store ram (1, Store::Type::_RAM, 16);
    Store rom (2, Store::Type::_ROM, 8);
    rom.set (3, UByte (0xA9));
    Address base (2, 0x4000), a (2, 0x4003), b (2, 0x4013);
    PhysicalStorageSubset top (10, &rom, 0, base, 8);
    PhysicalStorageSubset under (20, &ram, 4, base, 8);
    MirrorPhysicalStorageSubset alias (30, &under, Address (2, 0x4010));
    EmptyPhysicalStorageSubset hole (40, UByte (0xFF), &ram, 0, Address (2, 0x4020), 8);
    MemoryView cpu (1, {{20, &under}, {10, &top}, {30, &alias}, {40, &hole}});
    MemoryView video (2, {{20, &under}});
    int d = -1;
    CHECK (under.isIn (a, d) && d == 3);
    CHECK (under.isIn (Address (2, 0x4007), d) && d == 7);
    CHECK (!under.isIn (Address (2, 0x4008), d));
    CHECK (cpu.value (a) == UByte (0xA9));
    under.setActiveForReading (false);
    cpu.set (a, UByte (0x02));
    CHECK (ram.value (7) == UByte (0x02));
    CHECK (cpu.value (a) == UByte (0xA9));
    CHECK (cpu.value (b) == UByte (0x02));
    under.setActiveForReading (true);
    const auto& live = cpu.value (a);
    auto copy = live;
    CHECK (video.value (a) == UByte (0x02));
    CHECK (live == UByte (0x02) && copy == UByte (0xA9));
    top.setActive (false);
    CHECK (cpu.value (a) == UByte (0x02));
    cpu.set (b, UByte (0x55));
    CHECK (cpu.value (a) == UByte (0x55));
    CHECK (video.value (a) == UByte (0x55));
    under.setActive (false);
    cpu.set (a, UByte (0x77));
    CHECK (ram.value (7) == UByte (0x55));
    cpu.set (Address (2, 0x4027), UByte (0xAA));
    CHECK (cpu.value (Address (2, 0x4027)) == UByte (0xFF));
    CHECK (cpu.value (Address (2, 0x4008)) == UByte (0xFF));
    CHECK (cpu.value (b) == UByte (0x55));
    CHECK (cpu.value (Address (2, 0x4008)) == UByte (0x55));
    std::cout << "PASS: ROM A9, RAM[7] 02 then 55, gap FF then 55\n";
}
