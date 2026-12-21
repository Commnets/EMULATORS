# Runtime inventory

Fill [resource-manifest.yaml](../assets/resource-manifest.yaml) from real file opens, project copy rules, scripts and installer entries. Include BIOS, BASIC, KERNAL, character ROMs, model tables, .fmt and .hlp dependencies, printer templates, icons, examples, guide, SDL libraries, Qt runtime and plugins where applicable.

Track a canonical source, applicability, identity or version, required status, redistribution basis and destinations for development, standalone, local, remote, Qt and installed runs. Resolve each relative path against its actual working directory. Include nested firmware folders and transitive shared resources.

Treat locally available firmware and redistributable firmware separately. When redistribution is unknown or excluded, omit it from the package and describe user provisioning. Check missing or wrong revisions and first-run diagnostics. For generated copies compare hashes against the final canonical file, especially after updating the guide. Test from a clean distribution location without relying on developer paths or previously copied files.
