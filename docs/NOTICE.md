# Notices

## NBTmonitor

Copyright (C) 2026 HUCraft: the NBTmonitor app (`apps/dpf/`), its installer (`installer/`), `tools/build/build.py` and
the previews in `docs/`. GNU General Public License version 3 (`GPL-3.0-only`, see
[LICENSE-GPL-3.0.txt](../LICENSE-GPL-3.0.txt)).

NBTmonitor is built on the parts listed below, which HUCraft changed where it needed to in 2026. They keep their own
authors and terms.

## Base platform

`platform/idrive/`, `platform/sport-page/`, `platform/sport-reader/`, `platform/picture/`, `tools/build/` (except
`build.py`), `tools/ci/`, `tools/check/` and `tools/test/`:

Copyright (C) 2026 Kamil Bugla (Kammelleon, <https://github.com/Kammelleon>)

GNU General Public License version 3 (`GPL-3.0-only`) with the two terms below.

    This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
    License as published by the Free Software Foundation, version 3.

    This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
    warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
    details.

Author attribution (GNU GPL version 3 section 7(b)): any conveyed copy of these files or of a work based on them, in
source or object form, must preserve this attribution in the documentation that comes with the work (such as its
README or NOTICE file) and in the Appropriate Legal Notices that the work displays, if it displays any:

    Based on myNBT-iD4-Apps by Kamil Bugla (Kammelleon), https://github.com/Kammelleon

Additional permission under GNU GPL version 3 section 7: If you modify this program, or any covered work, by linking
or combining it with (a) the files of this repository that are under the PolyForm Noncommercial License 1.0.0, or
(b) the libraries of the BMW NBT head unit (its operating system, its HMI framework and its multimedia and window
libraries, and the libraries they use), containing parts covered by the terms of their own licenses, the licensors of
this program grant you additional permission to convey the resulting work. Corresponding Source for a non-source form
of such a combination shall not include the source code for the parts of the head unit's libraries. The parts under
the PolyForm Noncommercial License keep that license, so a work that contains them may only be used and conveyed for
noncommercial purposes.

## NBT-AAD

`platform/most-dsi/` (the MOST and DSI client) is taken from or based on NBT-AAD by nanaisu,
<https://github.com/Sq00ky/Supra-iDrive6-Android-Auto>, licensed under the
[PolyForm Noncommercial License 1.0.0](../LICENSE-PolyForm-Noncommercial-1.0.0.md), and was reworked by Valentin Radu and
JayJay3071 under the same license.

Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)

Required Notice: Copyright (c) 2026 the NBT Android Auto contributors

Required Notice: Copyright (c) 2026 Valentin Radu <valentin.radu@valinet.ro>

Required Notice: Copyright (c) 2026 JayJay3071 and the NBT Android Auto contributors

## Giving a build to someone else

The programs `nbt_sport` and `nbt_dpf` contain the PolyForm client, so a build with them may only be used and passed
on for noncommercial purposes. A build that is passed on has to come with its source code (GNU GPL version 3, section 6)
and with this file.

## Fonts and libraries

The pages render their digits and captions with Saira Condensed Bold and Medium by The Saira Project Authors, under the
[SIL Open Font License 1.1](../platform/sport-page/panel/fonts/OFL.txt). Saira is a reserved font name. The installed
images contain rasterized glyphs. The installer bundles Electron and ssh2 (MIT License); their licenses ship inside the
packaged program.

## Not included

No BMW, Harman, NVIDIA, Cinemo or QNX software is included. The programs use the libraries that are already installed
on the head unit at run time. Building requires the QNX Software Development Platform 6.5, which you have to obtain
under its own license.

## Trademarks

BMW and iDrive are trademarks of BMW AG. NBTmonitor is not affiliated with or endorsed by them.
The car on the Welcome page is a drawing made for this project; the small emblem on its bonnet is BMW's mark.
