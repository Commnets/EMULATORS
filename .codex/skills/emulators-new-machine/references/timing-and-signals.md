# Timing and signals

Resolve oscillator ratios and units before implementing a scheduler. For each domain record source, numerator, denominator, phase origin, synchronization owner and carry across calls. Specify whether timestamps identify the start or end of a master tick, CPU cycle, chip cycle or raster position. Keep host time and polling outside deterministic device state.

Trace one reset and one contested or simultaneous access. List the bus owner, visible address, selected region, direction, sampled value, side effects, wait insertion and release at each relevant phase. Distinguish CPU, DMA, video and debugger views. Account for mirrors, overlays, unmapped reads and asymmetric writes. Verify that observation does not accidentally acknowledge a device.

For interrupt lines document polarity, edge or level, shared drivers, priority, sampling, masking, acknowledgement and release. Test a transition immediately before, at and after the boundary. Where applicable compare instruction and per-cycle execution at a common observation point. Record expected differences and accumulated drift over a frame or other fixed interval.
