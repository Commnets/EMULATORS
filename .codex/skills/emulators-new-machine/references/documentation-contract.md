# Documentation contract

Use $emulators-documentation-authoring for maintained documents. Plan coverage during design and update affected sections alongside visible changes. Preserve the official template and ARGOS branding.

- Review root Configure.docx for changes to prerequisites, build settings, solution mappings, dependencies, ROM layout, working directories, first run, validation, packaging or a newly operational project. When instructions change, update .codex/documentation/configure/sources/guide.md first and regenerate the English guide in the same change. A hardware-only change leaving it accurate needs no regeneration.
- Maintain one canonical docs/<Machine>Data/<Machine>Emulator_UserGuide.docx per family. Cover supported models, limitations, installation-specific resources, standalone, local, remote and Qt use. Cross-check actual options, defaults, /h, commands, .hlp, .fmt, media and examples per executable.
- For Qt use real captures and action-to-command mappings where available. Follow the MSX guide for organization. Verify both Help actions. Update affected DEBUG documentation for trace changes.
- Validate structure, fields and rendered pages following the authoring skill. Check Visual Studio, all.bat and installer copies against the verified canonical document. Record deferred checks explicitly. Keep working material out of docs/.
