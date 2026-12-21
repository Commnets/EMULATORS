#include <CORE/MBElement.hpp>
#include <CORE/Bus.hpp>
#include <CORE/Wire.hpp>
#include <CORE/Latch.hpp>
#include <iostream>
using namespace MCHEmul;
struct Tap : Observer
{
    char name;
    explicit Tap (char c) : name (c) {}
    void processEvent (const Event& e, Notifier* n) override
    {
        auto& w = *dynamic_cast<Wire*> (n);
        bool edge = w.positiveEdge ();
        std::cout << name << " " << e.value () << " " << edge << "\n";
    }
};
struct Meter : Observer {
    void processEvent (const Event& e, Notifier* n) override {
        auto& b = *dynamic_cast<Bus*> (n);
        std::cout << e.id () << " " << e.value () << " " << +b.value ()[0].value () << "\n";
    }
};
struct Counter : Observer {
    int rises = 0;
    void processEvent (const Event& e, Notifier*) override {
        if (e.id () == Wire::_WIREDCHANGED && e.value () == 1) ++rises;
    }
};
int main () {
    {
        Wire line (9);
        Counter x, y, z;
        x.observe (&line);
        y.observe (&line);
        line.setValue (true);
        line.setValue (true);
        line.setValue (false);
        x.unObserve (&line);
        x.observe (&line);
        line.setValue (true);
        z.observe (&line);
        std::cout << x.rises << " " << y.rises << " " << z.rises << " " << line.value () << "\n";
    }
    static_assert (sizeof(void*) == 4);
    Wire w (7);
    Tap a ('A'), b ('B');
    a.observe (&w);
    a.observe (&w);
    b.observe (&w);
    w.setValue (true);
    w.setValue (true);
    w.setValue (false);
    a.unObserve (&w);
    a.observe (&w);
    w.setValue (true);
    Wire test (8);
    test.setValue (true);
    std::cout << test.peekTransition () << " ";
    std::cout << test.peekTransition () << " " << test.value () << "\n";
    auto one = [] (unsigned char x) { return UBytes (std::vector<UByte>{UByte (x)}); };
    Bus bus (7, 1);
    Meter meter;
    meter.observe (&bus);
    bus.setValue (one (0x41));
    bus.setValue (one (0x41));
    bus.setValue (UBytes (std::vector<UByte>{UByte(0),UByte(0x42)}));
    std::cout << +bus.value ()[0].value () << "\n";
    bus.setValue (one (0x42));
    Latch l (1, "Data", one (0));
    l.set (one (0x41));
    l.set (one (0x42));
    const auto& ref = l.values ();
    auto copy = ref;
    l.set (one (0x42));
    std::cout << +copy[0].value () << " " << +ref[0].value () << "\n";
}
