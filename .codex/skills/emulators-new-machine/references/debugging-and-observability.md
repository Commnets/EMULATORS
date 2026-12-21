# Diagnostics from the first slice

Choose an observable for each hardware claim before coding. Identify CPU registers, flags and cycles, bank selection, video raster and events, sound channels, timer counters, port direction and levels, peripheral connection and mounted media where applicable.

For a representative query trace the device state through InfoStructure, Command, CommandBuilder, .fmt, .hlp, supported interfaces and guide. Check field names, nesting, units and presentation with $emulators-fmt-audit when changing visible fields or formatters. Verify that a query leaves side-effect registers and timing intact. For a mutation verify both accepted and rejected input against actual state.

Use $emulators-debug-log-audit for trace work. Record sampling phase, event order, clock units, address domain and trace settings. Compare a bounded interval with logging enabled and disabled. Preserve the smallest failing interval and independent expected observation. Update applicable DEBUG file documentation when its contract changes.
