# Completion review

Use [delivery-matrix.yaml](../assets/delivery-matrix.yaml) for applicable checks. Split rows by model, interface or backend where results differ. Use passed with evidence, failed with observed mismatch, pending for untested work, blocked with the dependency, or not_applicable with a scope justification. Preserve failed attempts when retesting.

| Area | Acceptance evidence for complete |
|---|---|
| Hardware | Models, revisions, sources, reuse decisions, class graph, maps, clocks, interrupts, deterministic boot and functional scenario verified. Limitations explicit. |
| Integration | Solution builds, resources resolve, standalone and local console run, remote pair connects, Qt works, commands agree with help and formatters. |
| Quality | Machine-specific checks, critical interactions, valid and invalid configurations, affected regressions and repeatable results. |
| Documentation | Canonical guide, real Qt captures when applicable, startup and command references, Configure review and official document validation. |
| Distribution | Inventory, all.bat, applicable SDL scripts, matching dependencies, prepared folder, selected installer and installed first run verified. |

Close the requested profile only when all required rows pass. State exclusions and distinguish a finished milestone from a finished product. Give exact build and test commands, configuration, working directory, evidence locations, verified models, maturity, scoped fidelity, coverage, approximations and remaining work. For a read-only assessment distinguish inspected structure from observed execution.
