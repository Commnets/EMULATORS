# Development workflow

Use the numbered phases as checkpoints. Plan validation, diagnostics, documentation and frontend needs with the design. Exercise each slice as it becomes available. A checkpoint may use evidence from earlier work if the relevant inputs still match.

| Phase | Inputs and decision | Evidence to leave before advancing |
|---|---|---|
| 0 Scope | Request, existing family and exclusions. Select profile and target fidelity per interaction. | Named default model, expected user scenario and applicable deliverables. |
| 1 Research | Compare manuals, schematics, revisions, ROMs, diagnostics and traces. Resolve conflicting sources or design a discriminating experiment. | Source locations, applicable revisions, firmware availability, open questions and feasibility. M0 |
| 2 Reuse | Compare candidate source and tests across nearby machines. | Component inventory with compatibility limits, ownership and missing capabilities. |
| 3 Architecture | Resolve model differences, address domains, clock conversions, interfaces and dependencies. | Class and signal graph, model matrix, test plan and resource locations. M1 |
| 4 Boot | Start with the narrowest library and executable. Add reset, fetch, CPU, timing and interrupt paths incrementally. | Build log for M2. Repeatable reset, first accesses and bounded execution for M3. |
| 5 Hardware | Connect required chips, ports, input, video, sound and media in dependency order. | Named scenario with observed output and negative cases for M4. |
| 6 Diagnostics | Trace each state query or mutation through its consumers. | Representative commands, formatted results, help and trace evidence. |
| 7 Interfaces | Exercise each entry point, including remote connection and Qt lifecycle where applicable. | Working interfaces and resource checks for M5. |
| 8 Validation | Compare actual results against independent expectations per model. | Coverage, fidelity, regressions, missing evidence and limitations. |
| 9 Documentation | Cross-check final behavior and distribution paths. | Verified canonical guides, help and current configuration instructions. |
| 10 Distribution | Assemble the selected release and test its installation. | Matching binaries, dependencies, guides and installed first run for M6. |

## Continuing work

For persistent work use [development-state.yaml](../assets/development-state.yaml). At each meaningful checkpoint record the actual revision or source fingerprint including relevant local edits, model, tools, build settings, evidence IDs, outstanding risks and next reproducible step. Keep pending work separate from failures.

On resume compare the state to the current tree, active instructions and available resources. Check changes to shared dependencies, firmware, timing, project options and runtime versions. Retain historical results, mark affected checks pending and rerun their dependent scenarios before relying on them. Recalculate maturity from surviving evidence. If state is missing, reconstruct it from artifacts, marking unverified claims pending. Preserve unrelated work and earlier evidence.
