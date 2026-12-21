#include <F6500/C6510.hpp>
#include <CORE/StackTypes.hpp>
#include <iostream>
using namespace MCHEmul;
#define CHECK(x) if (!(x)) { std::cerr << "Failed line " << __LINE__ << "\n"; return 1; }
class TestMemory final : public Memory
{
public:
    TestMemory (const Content& c) : Memory (1, c) {}
    Stack* lookForStack () override
        { return dynamic_cast<Stack*> (subset (2)); }
    MemoryView* lookForCPUView () override { return view (1); }
};
int main ()
{
    Memory::Content c;
    auto* ram = new PhysicalStorage (1, PhysicalStorage::Type::_RAM, 65536);
    auto* page = new PhysicalStorageStackSubset (2, ram, 256, Address (2, 256),
        256, Stack::Behaviour (true, true, false, -1));
    c.physicalStorages () [1] = ram;
    c.subsets () [2] = page;
    c.subsets () [3] = new PhysicalStorageSubset (3, ram, 0, Address (2, 0), 65536);
    c.views () [1] = new MemoryView (1, c.subsets ());
    TestMemory mem (c);
    F6500::C6510 cpu (1);
    cpu.setMemoryRef (&mem);
    CHECK (mem.initialize ());
    mem.put (Address (2, 0xFFFC), UBytes ({0x00, 0xC1}));
    mem.put (Address (2, 0xC100), UBytes ({0xA9, 0x02, 0x8D, 0x20, 0xD0,
        0xA9, 0x80, 0xA5, 0x02, 0xAD, 0x02, 0x00, 0xA7, 0x02}));
    mem.put (Address (2, 2), UBytes ({0x35}));
    mem.put (Address (2, 0xD020), UBytes ({0x06}));
    CHECK (cpu.initialize ());
    auto pc = [&] { return cpu.programCounter ().asAddress ().value (); };
    const Instruction* first = cpu.nextInstruction ();
    CHECK (first && first->code () == 0xA9);
    const UBytes saved = first->parameters ();
    for (unsigned i = 0; i < 6; ++i)
    {
        const auto start = pc ();
        const auto* def = cpu.nextInstruction ();
        CHECK (def && cpu.existsInstruction (def->code ()));
        CHECK (def == cpu.instruction (def->code ()) && pc () == start);
        const auto bytes = def->parameters ();
        if (i == 2)
        {
            CHECK (first == def);
            CHECK (saved[1].value () == 2 && first->parameters ()[1].value () == 0x80);
        }
        std::cout << std::hex << start << " " << def->asString () << " |";
        for (size_t j = 0; j < bytes.size (); ++j)
            std::cout << " " << unsigned (bytes[j].value ());
        CHECK (cpu.executeNextCycle ());
        CHECK (pc () == start + bytes.size ());
        std::cout << " | " << pc () << " " << unsigned (cpu.accumulator ().values ()[0].value ())
            << " " << unsigned (cpu.xRegister ().values ()[0].value ())
            << " " << unsigned (ram->value (0xD020).value ()) << " "
            << std::dec << cpu.clockCycles () << "\n";
    }
    CHECK (pc () == 0xC10E && cpu.xRegister ().values ()[0].value () == 0x35);
    CHECK (ram->value (0xD020).value () == 2);
    std::cout << "PASS\n";
}
