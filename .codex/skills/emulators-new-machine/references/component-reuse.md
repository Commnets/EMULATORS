# Component decisions

Start from the board diagram and software-visible behavior. Search include/, src/, projects/ and tests/ by part number, family, aliases and interface. Trace constructors, register access, simulation calls and consumers. Inspect manufacturer libraries such as COMMODORE, TEXASINSTRUMENTS and GENERALINSTRUMENTS before placing generic behavior inside a machine.

For each part fill [component-inventory.yaml](../assets/component-inventory.yaml). Compare revision, registers and side effects, logical signal levels, pin roles, address width, timing phases, bus visibility, waits, DMA, interrupts and reset. Mark irrelevant dimensions explicitly. Cite the hardware source and matching code or test. Record a counterexample at the compatibility boundary.

| Decision | Criterion |
|---|---|
| reuse | Existing implementation meets the required contract unchanged. |
| configure | Existing supported parameters express the differences. Test the selected values. |
| derive | Substitution remains valid and existing hooks expose the required behavior. Verify both base and specialized paths. |
| adapt | Translate signals, addresses, timing or API through composition where direct substitution fails. Verify both sides. |
| new | No suitable contract exists. Justify the missing behavior and place reusable parts in the lowest suitable namespace. |

For a shared change identify existing consumers and run affected regressions. Use the matching chip or machine audit when its trigger applies. Avoid global CPU changes for one board's wait logic unless the missing facility is truly common.
