#include <string>
#include <CORE/Clock.hpp>
#include <thread>
#include <iostream>
using namespace MCHEmul;
int main ()
{
    static_assert (sizeof(void*) == 4);
    Clock slow (10);
    slow.setTicksCounters ({ TicksCounterDelayed (1) });
    slow.start ();
    slow.countCycles (1);
    bool early = slow.tooQuick ();
    std::this_thread::sleep_for (std::chrono::milliseconds (130));
    for (int i = 0; i < 31; ++i)
        slow.countCycles (0);
    bool before = slow.tooQuick ();
    slow.countCycles (0);
    bool after = slow.tooQuick ();
    std::cout << early << " " << before << " " << after << " " << slow.ticksCounter ().ticks () << "\n";
    Clock pace (985248);
    pace.setTicksCounters ({ TicksCounterDelayed (3) });
    for (auto part : {2, 4, 0, 2}) {
        pace.countCycles (part);
        std::cout << part << " " << pace.ticksCounter ().ticks () << " " << pace.ticksCounter ().elapsedTicks () << "\n";
    }
    pace.setFactor (2.0);
    pace.countCycles (1);
    std::cout << pace.cyclesPerSecond () << " " << pace.ticksCounter ().ticks () << "\n";
    pace.start ();
    pace.countCycles (1);
    std::cout << pace.ticksCounter ().ticks () << "\n";
    return !(early && before && !after && slow.ticksCounter ().ticks () == 1);
}
