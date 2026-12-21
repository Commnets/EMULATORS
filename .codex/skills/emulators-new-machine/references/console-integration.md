# Local and remote consoles

Use this independent procedure for console integration. Record actual names in [interface-matrix.yaml](../assets/interface-matrix.yaml).

1. Inspect standalone, EmulatorC and monitor entry points together. Follow the communication service from the standalone host to the remote client, including startup switches, endpoint, protocol, libraries, dependencies and working directory. Check naming exceptions such as R64Console and R264Console.
2. Follow CommandBuilder through machine, family and StandardCommandBuilder. Identify local-only services, emulator operations and serializable responses. Record options and commands separately for each consumer. Check aliases, permissions available through the interface, parsing errors and unsupported operations.
3. Resolve the effective .fmt and .hlp chain for each entry point. Include shared and vendor resources. Remote filenames may follow the machine name even when the executable does not, as in R64Console.exe and C64RConsole.fmt. Verify formatted results and help from the deployment directory.
4. Build matching host and client configurations. Start the intended host with its documented connection settings. Connect locally, query known state, exercise a reversible supported action, confirm state on the host, restore it and disconnect. Check unavailable host, malformed input, reconnect and clean shutdown. Avoid sending commands to unrelated running instances.
5. Exercise the local console separately. Compare the same query on supported channels against a paused or deterministic state. Document deliberate differences, /h behavior, startup examples and connection steps. Capture commands and observed output in the validation matrix.
