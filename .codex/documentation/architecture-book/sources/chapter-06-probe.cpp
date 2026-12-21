#include <CORE/MBElement.hpp>
#include <CORE/Bus.hpp>
#include <CORE/Wire.hpp>
#include <iostream>
using namespace MCHEmul;
class Probe final : public MotherboardElement
{
public:
    Probe () : MotherboardElement (42, "Probe") {}
    unsigned int events = 0;
    void processEvent (const Event&, Notifier*) override
        { ++events; }
};
int main ()
{
    static_assert (sizeof (void*) == 4);
    Bus bus (7, 1);
    Wire wire (7);
    Probe probe;
    auto report = [&] () {
        std::cout << probe.connectedToBus (7) << " "
            << probe.connectedToWire (7) << " "
            << probe.events << std::endl;
    };
    report ();
    bus.connectElement (&probe);
    wire.connectElement (&probe);
    wire.setValue (true);
    wire.setValue (false);
    report ();
    wire.disconnectElement (&probe);
    wire.setValue (true);
    report ();
    bus.disconnectElement (&probe);
}
