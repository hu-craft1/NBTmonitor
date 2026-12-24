# Head unit safety

**NEVER run `/sbin/shutdown` on the BMW NBT head unit.** This applies to humans and agents, whether working over
SSH, on the serial console, or through scripts or automation. The command causes a boot lock that can only be cleared
by disconnecting the vehicle battery.

To reset the head unit, **use the vehicle's ZGW (central gateway)** to send the diagnostic reset to the NBT.
The installer's **Repornește NBT** does this ([restart.js](installer/core/restart.js)).

# Code rules

Layout, size limits and comment rules are in [docs/CODE-RULES.md](docs/CODE-RULES.md). Follow them in every new or
moved file.

# Commands for the head unit

The head unit runs QNX 6.5, not Linux. Commands and options that every Linux has can be missing there (`rmdir`, `head`,
`awk`, `ls -A`), and a QNX program may ignore an option it does not know and still exit with 0. A pretend head unit in a
test only confirms what its author believed.

1. **Run every new or changed command on real QNX before it is committed**: its output, its error output and its exit
   code, also for a missing file, an empty folder and a folder with files. Reading a manual or a usage text is no proof.
2. Use only the programs in [commands.txt](installer/commands.txt), the list of what the head unit has. Add one only
   when it was seen on a head unit.
3. `npm test` runs the installer against a pretend head unit with this PC's shell. It shows that the steps are in order,
   not how QNX behaves: check a changed workflow on a head unit or on real QNX before a release.
