#include <CORE/DtMemoryBlock.hpp>
#include <iostream>
using namespace MCHEmul;
int main ()
{
    static_assert (sizeof (void*) == 4);
    UByte control (0x31);
    control.setBit (5, false);
    std::cout << "control " << control << " bits " << (int)control.numberBitsOn () << '\n';
    UBytes code ({0xa9, 0x02, 0x8d, 0x20, 0xd0});
    UBytes operand = code.subset (3, 2);
    Address target (operand, false);
    std::cout << "addresses " << target << " " << Address (operand) << " " << Address (operand.reverse (), false) << '\n';
    UBytes pair ({0xd0, 0x20});
    std::cout << "indices " << pair [0] << " " << pair.bit (5) << " " << pair.bit (15) << '\n';
    for (unsigned char n : {0x7f,0xff,0x80}) {
        UInt left {UByte (n)};
        UInt sum = left.add (UInt (UByte (n==0x80 ? 0x80 : 1)));
        std::cout << "sum " << sum.asUnsignedInt () << " carry " << sum.carry () << " overflow " << sum.overflow () << '\n';
    }
    UInt bcd (UByte (0x42), UInt::_PACKAGEDBCD);
    std::cout << "bcd " << bcd.asUnsignedInt () << '\n';
    Address last (2, 0xffff);
    std::cout << "wrap " << last.next (1) << " " << Address (1, 0xff).next (1) << " " << Address (2, 0xff).next (1) << '\n';
    UByte x (0x81);
    bool out = x.shiftLeftC (true);
    std::cout << "shift " << x << " carry " << out << '\n';
    UByte v (0xd0);
    using F = UByte::OutputFormat;
    for (auto f : {F::_BINARY,F::_DECIMAL,F::_OCTAL,F::_HEXA}) std::cout << v.asString (f) << " ";
    std::cout << UByte (2).asString (F::_HEXA, 2) << '\n';
    DataMemoryBlock block (Address (2, 0xc000), code.bytes ());
    std::cout << "block " << block.startAddress () << " " << block.size () << " " << block.endAddress () << '\n';
}
