#include <C64/Memory.hpp>
#include <C64/PLA.hpp>
#include <C64/IO6510PortRegisters.hpp>
#include <COMMODORE/VICII/VICIIRegisters.hpp>
#include <iostream>
using namespace MCHEmul;
#define CHECK(x) if (!(x)) { std::cerr << "Failed line " << __LINE__ << "\n"; return 1; }
int main ()
{
    C64::Memory mem ("ENG");
    C64::PLA pla;
    pla.setMemoryRef (&mem);
    pla.observe (mem.subset (C64::IO6510PortRegisters::_IO6510REGISTERS_SUBSET));
    CHECK (pla.initialize ());
    mem.setCPUView ();
    Address port (2, 1), border (2, 0xD020), basic (2, 0xA000);
    Address kernal (2, 0xE000), glyph (2, 0x1020);
    auto* ram = mem.physicalStorage (C64::Memory::_RAM);
    auto* chars = mem.physicalStorage (C64::Memory::_CHARROM);
    auto* video = mem.view (C64::Memory::_VICII_VIEW);
    auto read = [&] (const Address& a) { return unsigned (mem.value (a).value ()); };
    mem.set (Address (2, 0), UByte (0x2F));
    mem.set (port, UByte (0xE0));
    CHECK (pla.simulate (nullptr));
    mem.set (basic, UByte (0x41));
    mem.set (kernal, UByte (0x45));
    mem.set (border, UByte (0x44));
    mem.set (glyph, UByte (0x51));
    mem.set (port, UByte (0xE7));
    CHECK (pla.simulate (nullptr));
    mem.set (border, UByte (2));
    CHECK (read (border) == 0xF2 && ram->value (0xD020) == UByte (0x44));
    mem.set (basic, UByte (0x42));
    CHECK (ram->value (0xA000) == UByte (0x42));
    mem.set (port, UByte (0xE3));
    CHECK (read (border) == 0xF2);
    CHECK (pla.simulate (nullptr));
    CHECK (mem.value (border) == chars->value (0x20));
    mem.set (border, UByte (0x55));
    CHECK (ram->value (0xD020) == UByte (0x55));
    CHECK (mem.vicIIRegisters ()->foregroundColor () == 2);
    std::cout << std::hex << "mode A000 D020 E000 CPU1020 VIC1020\n";
    for (unsigned m = 0; m < 8; ++m)
    {
        mem.set (port, UByte (0xE0 | m));
        CHECK (pla.simulate (nullptr));
        auto a = read (basic), d = read (border), e = read (kernal);
        auto v = unsigned (video->value (glyph).value ());
        std::cout << m << " " << a << " " << d << " " << e << " " << read (glyph) << " " << v << "\n";
        CHECK (a == ((m & 3) == 3 ? mem.physicalStorage (C64::Memory::_BASICROM)->value (0).value () : 0x42));
        CHECK (d == (!(m & 3) ? 0x55 : (m & 4) ? 0xF2 : chars->value (0x20).value ()));
        CHECK (e == ((m & 2) ? mem.physicalStorage (C64::Memory::_KERNELROM)->value (0).value () : 0x45));
        CHECK (read (glyph) == 0x51 && v == chars->value (0x20).value ());
    }
    mem.set (port, UByte (0xE3));
    CHECK (pla.simulate (nullptr));
    CHECK (read (border) == 0x78);
    mem.set (Address (2, 0), UByte (0x2B));
    CHECK (pla.simulate (nullptr));
    CHECK (read (border) == 0xF2);
    mem.set (Address (2, 0), UByte (0x2F));
    CHECK (pla.simulate (nullptr));
    CHECK (read (border) == 0x78);
    std::cout << "DDR 2F 2B 2F: 78 F2 78\n";
    std::cout << "PASS\n";
}
