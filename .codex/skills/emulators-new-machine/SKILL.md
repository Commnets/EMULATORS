---
name: emulators-new-machine
description: Research, design, build, resume or extend an EMULATORS computer or console family. Use for new emulators, hardware variants and coordinated delivery from component reuse and deterministic boot through local, remote and Qt interfaces, testing, documentation and Windows installation.
---

# Build an EMULATORS machine — 2.0

## Select the scope

1. Read repository instructions and [delivery profiles](references/delivery-profiles.md). Choose research, architecture, prototype, functional, complete, variant or resume. Default to complete for an unrestricted new emulator. Respect narrower milestones and read-only requests.
2. Apply [workspace rules](references/workspace-artifacts.md) across all specialists. For authorized multi-subsystem work start or reuse [machine-spec.yaml](assets/machine-spec.yaml) under `.codex/work/emulators/<machine>/<model-or-variant>/<scope>/`. Copy only the needed templates there. Keep existing work intact.
3. Use the [machine contract](references/machine-contract.md) and [eleven-phase workflow](references/development-workflow.md). For continuing projects reconcile [development state](assets/development-state.yaml) with the actual tree before relying on old evidence. Record unknowns and sources. Avoid unrelated modernization.

## Route work as needed

| Decision | Reference and specialist |
|---|---|
| What to reuse | Compare [reference machines](references/reference-machines.md) per responsibility. Follow [component reuse](references/component-reuse.md) and any applicable hardware audit. |
| What changes per model | Resolve [models and variants](references/models-and-variants.md) and defaults before creating projects. |
| How devices interact | Draw [timing and signals](references/timing-and-signals.md), maps and ownership first. Use $emulators-cpu-builder for processors, instructions, interrupt models and CPU timing, $emulators-chip-builder for chips and registers, $emulators-io-builder for buses, host input, media and peripherals. |
| How to wire and build | Use $emulators-machine-core-builder with [project integration](references/project-integration.md). Apply $emulators-framework-cpp-style for C++ changes and $emulators-windows-build-runtime when building, testing or running on Windows. Use $emulators-code-complexity-audit for focused complexity reviews. |
| How to observe state | Plan [diagnostics](references/debugging-and-observability.md) with the first slice. Use $emulators-fmt-audit for visible formatter contracts and $emulators-debug-log-audit for traces. |
| How users interact | Follow [local and remote console integration](references/console-integration.md). Plan [Qt integration](references/qt-integration.md) at design time and use $emulators-qt-console-builder for the graphical variant. |
| What to verify | Use $emulators-system-test-builder with [validation and fidelity](references/validation-and-fidelity.md). Build the narrowest affected target and verify each vertical slice before relying on it. |
| What to ship | Track [runtime resources](references/runtime-resources.md), apply [documentation requirements](references/documentation-contract.md) with $emulators-documentation-authoring and follow [installer and distribution checks](references/distribution-contract.md). |

Keep root Configure.docx synchronized in the same change whenever prerequisites, configuration, build, runtime resources, first run or packaging instructions change. Review the maintained source and regenerate as required by the documentation skill.

## Close the requested scope

Apply [completion criteria](references/completion-criteria.md). Report product maturity, coverage and fidelity separately. Provide decisions, verified behavior, commands, limitations and the next unresolved checkpoint. A build or reset alone cannot establish functional completion.
