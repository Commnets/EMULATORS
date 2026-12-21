#include <algorithm>
#include <chrono>
#include <iostream>
#include <CORE/Ticks.hpp>

struct Result { unsigned int total, last, sum; };
Result run (int mode)
{
    MCHEmul::TicksCounterDelayed counter (3);
    unsigned int sum = 0;
    for (int block = 0; block < 10000; ++block)
    {
        if (mode == 0)
        {
            for (int i = 1; i <= 24; ++i)
            {
                counter.count (1);
                if (i == 5) sum += counter.ticks ();
            }
        }
        else if (mode == 1)
        {
            counter.count (5);
            sum += counter.ticks ();
            counter.count (19);
        }
        else counter.count (24);
    }
    return {counter.ticks (), counter.elapsedTicks (), sum};
}

int main ()
{
    using Clock = std::chrono::steady_clock;
    std::vector<double> samples[3];
    for (int r = -1; r < 9; ++r)
        for (int j = 0; j < 3; ++j)
        {
            int m = (j + r + 3) % 3;
            auto start = Clock::now ();
            Result v = run (m);
            auto end = Clock::now ();
            if (v.total != 80000 || v.sum != (m == 2 ? 0u : 399970000u)
                || v.last != (m == 0 ? 1u : m == 1 ? 7u : 8u)) return 1;
            if (r >= 0) samples[m].push_back (
                std::chrono::duration<double, std::micro> (end - start).count ());
            else std::cout << m << " " << v.total << " " << v.last << " " << v.sum << "\n";
        }
    for (auto& s : samples)
    {
        std::sort (s.begin (), s.end ());
        for (double t : s) std::cout << t << " ";
        std::cout << "us\n";
    }
}
