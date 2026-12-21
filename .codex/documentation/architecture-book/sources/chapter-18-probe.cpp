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
    mem.put (Address (2, 0xC100), UBytes ({0x20, 0x00, 0xC8, 0x8D, 0x00, 0x04, 0xEA}));
    mem.put (Address (2, 0xC800), UBytes ({0xA9, 0x80, 0x60}));
    CHECK (cpu.initialize ());
    page->setPosition (0xFD);
    auto pc = [&] { return cpu.programCounter ().asAddress ().value (); };
    auto acc = [&] { return cpu.accumulator ().values ()[0].value (); };
    auto trace = [&] {
        std::cout << std::hex << pc () << " " << unsigned (acc ()) << " "
            << page->position () << " " << unsigned (cpu.statusRegister ().values ()[0].value ())
            << " " << unsigned (ram->value (0x400).value ()) << " "
            << unsigned (ram->value (0x1FD).value ()) << " "
            << unsigned (ram->value (0x1FC).value ()) << " "
            << std::dec << cpu.clockCycles () << "\n";
    };
    CHECK (cpu.architecture ().numberBytes () == 2);
    CHECK (cpu.architecture ().instructionLength () == 1 && !cpu.architecture ().bigEndian ());
    std::cout << "PC A S P RAM0400 RAM01FD RAM01FC cycles\n";
    trace ();
    CHECK (cpu.state () == CPU::_EXECUTINGINSTRUCTION);
    for (int i = 0; i < 5; ++i)
    {
        CHECK (cpu.executeNextCycle ());
        trace ();
        const auto* inst = dynamic_cast<const InstructionDefined*> (cpu.lastInstruction ());
        CHECK (inst != nullptr);
        const auto& bus = inst->busCycleData ();
        std::cout << "Bus " << bus._numberCycles << " " << bus._numberReadCycles
            << " " << bus._numberWriteCycles << " indices";
        for (auto k : bus.writeCycles ()) std::cout << " " << k;
        std::cout << "\n";
    }
    CHECK (pc () == 0xC107 && acc () == 0x80 && page->position () == 0xFD);
    CHECK (ram->value (0x400) == UByte (0x80));
    CHECK (cpu.restart ());
    trace ();
    CHECK (pc () == 0xC100);
    CHECK (cpu.initialize ());
    trace ();
    std::cout << "PASS\n";
}
