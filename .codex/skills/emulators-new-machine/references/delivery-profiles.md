# Delivery profiles

Choose the narrowest profile matching the request. Record exclusions, target models and the acceptance example before implementing. Honor read-only requests in every profile, including planning and resume. Give results in chat when writes are excluded.

| Profile | Scope and stopping point |
|---|---|
| research | Assess feasibility, source quality, available firmware, likely reuse, unknowns and the cheapest experiment to resolve each major risk. Stop before implementation. |
| architecture | Add the model matrix, component decisions, ownership graph, timing, maps, planned interfaces, projects and independent test oracles. Stop at a reviewable design. |
| prototype | Build the smallest executable proving deterministic reset, documented first accesses, bounded CPU execution and one observable effect. Identify stubs and their impact. |
| functional | Demonstrate a named use case with the required devices, input, video or other output, media and diagnostics. Verify it from a clean reset. |
| complete | Default for an unrestricted new emulator. Deliver the integrated library, standalone, local console, remote pair, Qt, diagnostics, applicable examples, tests, guides and verified installation. Apply all relevant completion checks. |
| variant | Identify a baseline model and target differences. Trace changes through selection, resources, hardware, interfaces, tests and packaging. Verify both the new case and unchanged baseline. Preserve existing defaults unless the request changes them. |
| resume | Recover the prior profile and scope from development state and current instructions. Reconcile evidence before continuing. Never replace the intended delivery profile with resume. |

Use the requested milestone as the boundary even when the eventual goal is complete. For a variant, apply the affected gates of the existing product or the explicit delivery target. Adding a ROM revision alone does not require adding a new frontend. Explain any missing full-product capability.
