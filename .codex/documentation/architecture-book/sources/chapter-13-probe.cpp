#include <CORE/Memory.hpp>
#include <fstream>
#include <iostream>
#include <cassert>
using namespace MCHEmul;
int main ()
{
    using Store = PhysicalStorage;
    Store ram (1, Store::Type::_RAM, 8);
    Store rom (2, Store::Type::_ROM, 8);
    for (const auto& b : rom.data ()) assert (b == UByte (0));
    assert (ram.canBeWriten () && !rom.canBeWriten () && rom.canBeWriten (true));
    std::ofstream file ("sample.bin", std::ios::binary);
    file.write ("\xA9\x02\x8D\x20\xD0", 5);
    file.close ();
    assert (rom.loadInto ("sample.bin", 3));
    assert (rom.value (2) == UByte (0) && rom.value (3) == UByte (0xA9));
    assert (rom.value (7) == UByte (0xD0));
    auto before = rom.data ();
    assert (!rom.loadInto ("sample.bin", 4));
    assert (rom.data () == before);
    assert (rom.saveFrom ("output.bin", 5, 3));
    std::ifstream saved ("output.bin", std::ios::binary);
    char c;
    while (saved.get (c)) std::cout << std::hex << (int) (unsigned char) c << " ";
    std::cout << "\n";
    const auto& live = rom.value (3);
    auto copy = rom.bytes (3, 5);
    rom.set (3, UByte (0xEA));
    assert (live == UByte (0xEA) && copy [0] == UByte (0xA9));
    assert (ram.value (3) == UByte (0));
    std::cout << "ROM at 3: live EA, copy A9, RAM 00. PASS\n";
}
