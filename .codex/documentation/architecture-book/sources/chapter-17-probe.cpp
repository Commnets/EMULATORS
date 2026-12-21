#include <CORE/StackTypes.hpp>
#include <iostream>
using namespace MCHEmul;
#define CHECK(x) if (!(x)) { std::cerr << "Failed line " << __LINE__ << "\n"; return 1; }
class Flat final : public MemoryStack
{
public:
    Flat (const Content& c) : MemoryStack (1, c, {}, Behaviour (true, false, false, -1)) {}
    MemoryView* lookForCPUView () override { return view (1); }
};
int main ()
{
    using Store = PhysicalStorage;
    Store ram (1, Store::Type::_RAM, 0x10000);
    PhysicalStorageStackSubset page (1, &ram, 0x100, Address (2, 0x100),
        256, Stack::Behaviour (true, true, false, -1));
    page.reset ();
    page.setPosition (0xFD);
    CHECK (page.currentAddress ().value () == 0x1FD);
    page.setPosition (0x01FD, false);
    CHECK (page.position () == 0xFD);
    Address resume (2, 0xC103);
    page.push (resume.previous (1).values ());
    CHECK (page.position () == 0xFB);
    CHECK (ram.value (0x1FD) == UByte (0xC1) && ram.value (0x1FC) == UByte (2));
    page.push (Address (2, 0xC840).values ());
    page.push (UBytes ({ UByte (0x24) }));
    CHECK (page.position () == 0xF8);
    CHECK (ram.value (0x1FB) == UByte (0xC8));
    CHECK (ram.value (0x1FA) == UByte (0x40));
    CHECK (ram.value (0x1F9) == UByte (0x24));
    CHECK (page.pull (1).bytes () [0] == UByte (0x24));
    CHECK (Address (page.pull (2), false).value () == 0xC840);
    CHECK (page.position () == 0xFB);
    CHECK (Address (page.pull (2), false).next (1) == resume);
    CHECK (page.position () == 0xFD);
    std::cout << "Page: FD FB F8 FB FD; IRQ C840; RTS C103\n";
    page.setPosition (0);
    page.push (resume.previous (1).values ());
    CHECK (ram.value (0x100) == UByte (0xC1) && ram.value (0x1FF) == UByte (2));
    CHECK (page.position () == 0xFE && !page.overflow ());
    CHECK (Address (page.pull (2), false).next (1) == resume);
    PhysicalStorageStackSubset guard (2, &ram, 0x200, Address (2, 0x200), 2);
    guard.reset ();
    guard.push (resume.values ());
    CHECK (guard.overflow () && guard.position () == -1);
    CHECK (ram.value (0x201) == UByte (0xC1) && ram.value (0x200) == UByte (3));
    CHECK (Address (guard.pull (2), false).value () == 0);
    std::cout << "Wrap 0100 01FF FE; guard 0201 C1 0200 03 overflow -1 pull 0000\n";
    Memory::Content c;
    auto* bank = new Store (2, Store::Type::_RAM, 0x10000);
    auto* window = new PhysicalStorageSubset (3, bank, 0, Address (2, 0), 0x10000);
    c.physicalStorages () [2] = bank;
    c.subsets () [3] = window;
    c.views () [1] = new MemoryView (1, c.subsets ());
    Flat flat (c);
    flat.reset ();
    flat.setPosition (0x9000, false);
    flat.push (resume.values ());
    CHECK (flat.position () == 0x8FFE);
    CHECK (flat.value (Address (2, 0x8FFF)) == UByte (0xC1));
    CHECK (flat.value (Address (2, 0x8FFE)) == UByte (3));
    CHECK (Address (flat.pull (2), false) == resume);
    CHECK (flat.position () == 0x9000);
    flat.reset ();
    flat.setPosition (0x8FFE, false);
    CHECK (Address (flat.pull (2), false).value () == 0);
    CHECK (flat.position () == 0x8FFE);
    CHECK (flat.value (Address (2, 0x8FFE)) == UByte (3));
    flat.setNotUsed (false);
    CHECK (Address (flat.pull (2), false) == resume);
    page.reset ();
    page.setPosition (0xFD);
    page.push (resume.previous (1).values ());
    ram.set (0x1FC, UByte (0xFF));
    CHECK (Address (page.pull (2), false).next (1).value () == 0xC200);
    std::cout << "Restored C103; patched low FF returns C200\n";
    std::cout << "Flat 9000 8FFE 9000; RET C103; after reset 8FFE pull 0000 RAM 03 PASS\n";
}
