#include <COMMODORE/VICII/VICIIRegisters.hpp>
#include <iostream>
#include <chrono>
#include <algorithm>
using namespace MCHEmul;
#define CHECK(x) if (!(x)) { std::cerr << "Failed line " << __LINE__ << "\n"; return 1; }
class TestMemory final : public Memory
{
public:
    TestMemory (const Content& c) : Memory (1, c, {}, 3) {}
    Stack* lookForStack () override { return nullptr; }
    MemoryView* lookForCPUView () override { return activeView (); }
};
int main ()
{
    Memory::Content c;
    auto* io = new PhysicalStorage (1, PhysicalStorage::Type::_RAM, 0x400);
    auto* vic = new COMMODORE::VICIIRegisters (io, 0, Address (2, 0xD000), 0x400);
    c.physicalStorages () [1] = io;
    c.subsets () [vic->id ()] = vic;
    c.views () [1] = new MemoryView (1, c.subsets ());
    TestMemory mem (c);
    Address border (2, 0xD020), collision (2, 0xD01E);
    vic->setSpriteCollision (1);
    vic->setSpriteCollision (4);
    CHECK (vic->peekRegister (0x1E) == UByte (0x12));
    CHECK (vic->peekRegister (0x1E) == UByte (0x12));
    CHECK (mem.value (collision) == UByte (0x12));
    CHECK (mem.value (collision) == UByte (0));
    vic->setSpriteCollision (1);
    CHECK (vic->valueDirect (collision) == UByte (2));
    CHECK (vic->peekRegister (0x1E) == UByte (0));
    std::cout << "D01E peek peek read read: 12 12 12 00; direct peek: 02 00\n";
    auto& cfg = Memory::configuration ();
    mem.put (border, UByte (6));
    vic->setBufferMemorySetCommands (true);
    cfg.setBufferMemorySetCommands (true);
    mem.set (border, UByte (2));
    CHECK (vic->foregroundColor () == 6);
    CHECK (mem.value (border) == UByte (0xF6));
    auto batch = cfg.extractMemorySetCommandsBuffered (vic);
    CHECK (batch.size () == 1 && batch [0].position () == 0x20);
    CHECK (batch [0].value () == UByte (2));
    mem.put (border, UByte (5));
    CHECK (vic->foregroundColor () == 5);
    batch [0].execute ();
    CHECK (vic->foregroundColor () == 2);
    CHECK (io->value (0x20) == UByte (2));
    CHECK (mem.value (border) == UByte (0xF2));
    std::cout << "D020: 06 pending 02; put 05; execute 02; read F2\n";
    mem.set (border, UByte (3));
    cfg.setBufferMemorySetCommands (false);
    CHECK (vic->foregroundColor () == 2);
    cfg.setBufferMemorySetCommands (true);
    cfg.executeMemorySetCommandsBuffered ();
    CHECK (vic->foregroundColor () == 3);
    cfg.setBufferMemorySetCommands (false);
    std::cout << "Disable: 02; re-enable and drain: 03\n";
    mem.resetMemoryAccessTracker ();
    for (int i = 0; i < 5; ++i)
    {
        auto n = mem.lastMemoryAccesses ().size ();
        std::cout << n << " ";
        CHECK (n == (i == 0 ? 0 : (i - 1) % 3));
        if (i < 4) mem.value (border);
    }
    std::cout << "PASS\n";
    using Clock = std::chrono::steady_clock;
    auto* view = mem.activeView ();
    std::vector<double> samples [3];
    for (int r = -1; r < 9; ++r)
        for (int j = 0; j < 3; ++j)
        {
            int m = (j + r + 3) % 3;
            mem.resetMemoryAccessTracker ();
            unsigned sum = 0, entries = 0;
            auto start = Clock::now ();
            for (int i = 0; i < 30000; ++i)
            {
                sum += (m == 0 ? view->value (border) : mem.value (border)).value ();
                if (m == 2) entries += mem.lastMemoryAccesses ().size ();
            }
            auto stop = Clock::now ();
            CHECK (sum == 7290000 && entries == (m == 2 ? 30000u : 0u));
            if (r >= 0) samples [m].push_back (
                std::chrono::duration<double, std::milli> (stop - start).count ());
        }
    for (auto& s : samples)
    {
        std::sort (s.begin (), s.end ());
        for (double t : s) std::cout << t << " ";
        std::cout << "ms\n";
    }
}
