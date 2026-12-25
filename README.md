# NBTmonitor · HUCraft

**Live diagnostics for BMW diesels, right on the factory iDrive 4 (NBT) screen.**
No tablet and no OBD dongle left in the car: the pages live under **MENU → Vehicle information → NBTmonitor**.

![A tour through the NBTmonitor pages](docs/images/tour.gif)

TikTok: [@hucraftro](https://www.tiktok.com/@hucraftro)

## Download

The [Releases](https://github.com/hu-craft1/NBTmonitor/releases) page has, for each version:

- **NBTmonitor-Installer.exe**: the Windows installer, nothing to build;
- **Source code** as ZIP or tar.gz.

The `.exe` is not code-signed, so Windows may warn about it: **More info → Run anyway**.

## What it does

NBTmonitor adds diagnostic pages to the head unit. The values are read from the car's control units while a page is on
the screen. It writes no control unit settings and never starts a regeneration. The only thing it deletes is the engine's
fault codes, and only after you confirm. To read, it prepares a temporary list of values in the engine control unit and,
if every value is refused, briefly asks for the extended diagnostic session.

| Page | What it shows |
|---|---|
| **Welcome** | the car from above: doors, bonnet, trunk, lights, indicators, interior light and tyre pressures |
| **DPF** | soot, ash, distance since regeneration, temperature and pressure at the filter, soot load, regeneration |
| **Statistics** | regenerations, interrupted ones, time and fuel since the last one, measured and modelled soot |
| **Engine** | oil temperature, pressure and level, coolant, fuel temperature, engine speed |
| **Turbo** | boost pressure and its target, turbine speed, air mass, intake temperatures |
| **Injection** | cylinder corrections, injected quantity, fuel consumption, rail pressure |
| **Battery** | state of charge, voltage, current, temperature, alternator |
| **Gearbox** | fill pressures and rapid fill times of clutches A to E (8-speed automatic) |
| **Fault codes** | the engine's stored fault codes with description and status, and clearing them |

## The pages

The pictures are rendered from the application's own files with example values. They are not photos from a car.

### Welcome

The car on the screen reacts to your car.

![Welcome](docs/images/screens/welcome.png)

| Lights on | Doors, bonnet and trunk open |
|---|---|
| ![Lights](docs/images/screens/welcome-lights.png) | ![Open doors](docs/images/screens/welcome-open.png) |

### Particulate filter (DPF)

The honeycomb in the filter fills up with the soot load and changes colour. It pulses during a regeneration.

![DPF](docs/images/screens/dpf.png)

| Regenerating | Statistics |
|---|---|
| ![Regeneration](docs/images/screens/dpf-regeneration.png) | ![Statistics](docs/images/screens/statistics.png) |

### Engine, turbo, injection, battery

| Engine | Turbo |
|---|---|
| ![Engine](docs/images/screens/engine.png) | ![Turbo](docs/images/screens/turbo.png) |

| Injection | Battery |
|---|---|
| ![Injection](docs/images/screens/injection.png) | ![Battery](docs/images/screens/battery.png) |

### Gearbox and fault codes

| Gearbox | Fault codes |
|---|---|
| ![Gearbox](docs/images/screens/gearbox.png) | ![Fault codes](docs/images/screens/faults.png) |

## How to use it

- Pick a page with the buttons on the left, using the iDrive controller.
- On **DPF**, press its button once more for **Statistics**.
- Values appear within a few seconds. A `--` means there is no value or the control unit does not give it.
- Clearing fault codes: on **Fault codes**, press the button again until the bin shows (with many codes the next ones
  come first), press once more to be asked, and the next press confirms.

## Compatibility

- **NBT (iDrive 4) only.** Not for CIC (iDrive 3), NBT Evo (iDrive 5 and 6) or EntryNav.
- Used on a **BMW F10 with the B47 engine**. The N47 is provided for in the code but has not been tried.
- Not all values have been compared with a tester (ISTA).
- Clearing fault codes has not been tried on a car yet.

Where each value comes from and what is not verified: [apps/dpf/README.md](apps/dpf/README.md).

## Install with the .exe

You need a car with the NBT unit and root SSH access to it, an ENET cable in the OBD port with the ignition on, and a
Windows PC.

Run **NBTmonitor-Installer.exe**. It walks you through four steps: accept the risk and press **Start**, then
**Connect**, **Install** and **Restart NBT**. Keep the ignition on for 2 minutes at the first start of the page. **Uninstall** removes it; after that, restart the unit and connect again so
that the files are deleted.

![The installer](docs/images/installer.png)

If something does not work, press **Save logs** **before** restarting the unit: a restart deletes the logs.

## Build from the source code

You need [Python 3](https://www.python.org/) with Pillow, [Node.js 22](https://nodejs.org/) or newer, QNX SDP 6.5 and
the folder `local/hmi-libs` with `libAppFramework.A.so` and `libCoreFramework.A.so` from the head unit.

Unpack the source code and run these in its folder.

```bash
npm ci
```

```bash
python tools/build/build.py
```

Start the installer from the source:

```bash
npm start
```

Or make the single file `build/installer/NBTmonitor-Installer.exe`:

```bash
npm run dist
```

## Warning

An experimental project. There is no warranty of any kind: it runs inside the car's iDrive and can cause restarts,
loss of functions or, in the worst case, a unit that needs repair. You install and use it at your own risk. Do not
operate it while driving.

## Credits

Based on myNBT-iD4-Apps by Kamil Bugla (Kammelleon), https://github.com/Kammelleon

NBTmonitor runs on the platform of [myNBT-iD4-Apps](https://github.com/Kammelleon/myNBT-iD4-Apps). HUCraft changed it in
2026 and added the diagnostic pages and the installer. The client that talks to the control units comes from
[NBT-AAD](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto) by nanaisu, reworked by Valentin Radu and JayJay3071.

## License

NBTmonitor and its installer: © 2026 HUCraft. The terms and the components used are in [LICENSE.md](LICENSE.md).
It may not be sold; if you pass it on, pass on the source code too, with all license files.
