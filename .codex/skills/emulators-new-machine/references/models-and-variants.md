# Models, options and variants

Use [model-matrix.yaml](../assets/model-matrix.yaml) for effective configurations. Distinguish the family and executable from the selected historical machine, board revision, ROM revision, RAM, language, region, video standard and peripherals. Record default selection and the result of missing, unknown or incompatible values. Identify the owner and lifetime of model data.

Prefer configuration for ROM revisions, RAM sizes and clock standards when the existing implementation supports them. Compose optional devices. Specialize decoding when maps diverge. Consider a separate family when wiring and execution contracts cannot be shared cleanly.

Inspect argument parsing in base and derived classes, initialization and actual help per entry point. Track each option in [interface-matrix.yaml](../assets/interface-matrix.yaml). Never infer semantics from a letter. For example, /w selects SID behavior on C64 and RAM expansion on VIC20. Check Japanese VIC20 with PAL, ZX81 with /n and MSX model-specific RAM choices as examples of restrictions or fallback.

Verify default, explicit selection, unsupported combination, missing ROM and unknown model. Compare actual initialized identity against memory, clocks, resources, Qt title and menu, diagnostics and guide. For a variant include a regression using the previous default and at least one distinguishing observation for the new model.
