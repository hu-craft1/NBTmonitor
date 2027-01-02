# NBTmonitor · HUCraft

**Live diagnostics for BMW diesels, right on the factory screen of the first-generation NBT (Next Big Thing).**
Not for NBT Evo, also not NBT Evo ID4.
No tablet and no OBD dongle left in the car: the pages live under **MENU → Vehicle information → NBTmonitor**.

![A tour through the NBTmonitor pages](docs/images/tour.gif)

TikTok: [@hucraftro](https://www.tiktok.com/@hucraftro)

## New in 2.0

- **Uninstall in the car:** **Option → Settings → Uninstall** removes the app without a cable or a PC, at the next
  restart of the head unit.
- **A value the control unit refuses once** is asked for again, and no longer stays a dash.
- **Regeneration popup:** asked for again when it did not come up or was taken away at once. With six cylinders it
  also comes up beside the Injection page.
- **A restart of iDrive** during a drive no longer switches the app off for good.
- **Old readings:** what was read more than half an hour ago is not shown, except tyres and the gearbox's figures.
- **Uninstall in the installer** no longer stops at the fault codes kept before a clearing.
- **Easier to read:** larger tyre pressures and a larger notice on the welcome page, and a lighter line for the
  filter's life on the Monitor tab.
- **Turning pages:** the texts and pictures of the page left go before the new page comes, and a button pressed while
  a page is drawn stops that drawing.

The refused values, the popup, the restart and the old readings come from [OrpheeGT](https://github.com/OrpheeGT).

## xDrive ON/OFF

For cars with **xDrive**: tick it in the installer and the Welcome page gets an **ON / OFF** switch. On the F10 the
drawing shows what is driven: all four wheels with ON, the rear ones with OFF.

![xDrive ON and OFF on the Welcome page of an F10](docs/images/screens/welcome-xdrive.png)

Switching is done only with the car standing still, the engine running and the gearbox in P, after a second press of
the HU button. It uses [NBTxDrive](https://github.com/SFGtoha/NBTxDrive) by SFGtoha. It is experimental: a stability
warning has been reported with xDrive off.

## Download

The [Releases](https://github.com/hu-craft1/NBTmonitor/releases) page has, for each version:

- **NBTmonitor-Installer.exe**: the Windows installer, nothing to build;
- **Source code** as ZIP or tar.gz.

The `.exe` is not code-signed, so Windows may warn about it: **More info → Run anyway**.

## What it does

NBTmonitor adds diagnostic pages to the head unit. The values are read from the car's control units while a page is on
the screen and, on a car with its particulate filter, for a moment about every half minute while the engine runs, so
that a popup can tell you when a regeneration starts. It writes no control unit settings and never starts a
regeneration. The only thing it deletes is the engine's fault codes, and only after you confirm. To read, it prepares a temporary list of values in the engine control unit and,
if every value is refused, briefly asks for the extended diagnostic session.

| Page | What it shows |
|---|---|
| **Welcome** | your car, see-through: doors, bonnet, trunk, lights, indicators, interior light and tyre pressures |
| **DPF** | soot, ash, distance since regeneration, temperature and pressure at the filter, soot load, regeneration, km the filter has left and has done |
| **Statistics** | regenerations, whether one was interrupted, time and fuel since the last one, measured and modelled soot |
| **Engine** | oil temperature, pressure and level, coolant, fuel temperature, engine speed. On an N57: gearbox oil temperature and engine load in place of the oil pressure. On an N47: a low pressure warning and engine load |
| **Turbo** | boost pressure and its target, turbine speed, air mass, intake temperatures |
| **Injection** | the corrections of 4 or 6 cylinders, injected quantity, fuel consumption, rail pressure |
| **Battery** | state of charge, voltage, current, temperature, alternator |
| **Gearbox** | fill pressures and rapid fill times of clutches A to E (8-speed automatic), and its oil temperature (on an N57 that is on the Engine page) |
| **Fault codes** | the engine's stored fault codes with description and status, and clearing them |

## The pages

The pictures are rendered from the application's own files with example values. They are not photos from a car.

### Welcome

The car on the screen reacts to your car.

![Welcome](docs/images/screens/welcome.png)

| Lights on | Doors, bonnet and trunk open |
|---|---|
| ![Lights](docs/images/screens/welcome-lights.png) | ![Open doors](docs/images/screens/welcome-open.png) |

The page speaks Romanian, English, French and German:

![The Welcome page in the four languages](docs/images/welcome-languages.png)

The car is the one picked in the installer, with your number plate or name on it if you type one. These are the cars to
pick from, here with HUCRAFT on the plate:

![The fifteen cars to pick from](docs/images/screens/cars.jpg)

**xDrive cars only:** if you tick **xDrive** in the installer, the words on the left give way to an **xDrive ON/OFF**
switch. The installer checks the car first and refuses one the check does not know. Switching is done only with the car
standing still, the engine running and the gearbox in P, after a second press of the HU button. It uses the check and
switch of [NBTxDrive](https://github.com/SFGtoha/NBTxDrive) by SFGtoha, with the author's agreement. It is
experimental: a stability warning has been reported with xDrive off.

### Particulate filter (DPF)

The honeycomb in the filter fills up with the soot load and changes colour. It pulses during a regeneration.

When a regeneration starts, a popup says so over whatever the head unit shows, also while NBTmonitor is closed. It
closes by its button or after 20 seconds, and comes once for each regeneration. It is not there on a car whose DPF page
was left out in the installer. **It was not tried on a car**; the picture, in Romanian, is from an emulator.

![The regeneration popup](docs/images/screens/regeneration-popup.png)

For a car without its particulate filter, tick **Hide DPF** in the installer: the app then has no DPF page and no
Statistics.

![The Welcome page with and without the filter](docs/images/screens/hide-dpf.png)

Under the six cards of the DPF page stand the kilometres the filter has left, as the engine control unit reckons them,
and the kilometres it has done since it was replaced.

![DPF](docs/images/screens/dpf-distance.png)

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

Installed for **6 cylinders**, the Injection page shows six injectors:

![Injection with six cylinders](docs/images/screens/injection-six.png)

Installed for an **N57**, the Engine page shows the **gearbox oil temperature** and the **engine load** in place of
the oil pressure and its target: the N57 has no oil pressure sensor, so those two always showed 0.0 bar. The other
engines, the B57 too, keep the oil pressure.

![Engine of an N57](docs/images/screens/engine-n57.png)

The **N47** has a pressure **switch** in place of the sensor. Installed for it, the Engine page shows **OK**, or
**LOW** in red (in the language of the screen), as the switch says while the engine runs, a dash while it stands, and
the **engine load** in place of the pressure's target.

![Engine of an N47, with the oil pressure OK and LOW](docs/images/screens/engine-n47.png)

### Gearbox and fault codes

| Gearbox | Fault codes |
|---|---|
| ![Gearbox](docs/images/screens/gearbox.png) | ![Fault codes](docs/images/screens/faults.png) |

## How to use it

- Pick a page with the buttons on the left, using the iDrive controller.
- On **DPF**, press its button once more for **Statistics**.
- Press **Option** on the iDrive controller, then **Settings**:
  - **Animations**: pick **Off** to have the engine, the turbocharger and the filter drawn still.
  - **Regeneration alert**: pick **Off** to have no popup when a regeneration starts. The app then asks the car
    nothing while it is closed.
  - **Quick return (5 min)**: pick **Off** to have the program that reads the values end 10 seconds after the app
    is closed, not after five minutes. It still stays with the regeneration alert on.
  - **Reboot**, then **Yes, reboot**: restarts the head unit (not tried on a car yet; if nothing happens, hold the
    volume button for 20 seconds).
  - **Uninstall**, then **Yes, uninstall**: removes the app from the car, without a cable or a PC. It is gone after
    the next restart of the head unit, for example with **Reboot** (not tried on a car yet). With xDrive OFF, set it
    ON first.

The language is not chosen in the car: it is picked in the installer.

- Values appear within a few seconds. A `--` means there is no value or the control unit does not give it.
- Clearing fault codes: on **Fault codes**, press the button again until the bin shows (with many codes the next ones
  come first), press once more to be asked, and the next press confirms.

## Switch it off with a USB stick

If the page causes trouble and you have no PC at hand, a USB stick keeps it from loading:

1. Put an empty file named `disable_aacp.txt` in the root of the stick, not in a folder. In the Windows command prompt,
   with the stick as `E:`, this makes it: `type nul > E:\disable_aacp.txt`
2. Plug the stick into the car and restart the head unit: hold the volume button for 20 seconds.
3. NBTmonitor does not load while the stick is there. To have it back, take the stick out and restart again.

This has not been tried on a car yet. To remove the app for good, use **Uninstall** in the installer, or in **Option → Settings** in the car.

## Compatibility

- **First-generation NBT (Next Big Thing) only.** Not for NBT Evo, whatever its version (ID4, ID5 or ID6),
  and not for CIC or EntryNav.
- Used on a **BMW F10 with the B47 engine**. One **N47** (F10 520d of 2014) was tried by its owner: it refused the
  oil pressure switch and the engine load. The switch is read by the identifiers of BMW's data descriptions; on the
  units described for **D71N47A0** they differ, and there the warning shows a dash. Where the tyre pressures are not in
  a unit of their own, the app asks the stability control for them; they were read on one F15 with an N57.
- The other cars the installer offers only change the drawing on the Welcome page. None of them has been tried: not
  whether their values are read, not their pictures on a head unit. The M3 (F80) and M4 (F82) have petrol engines, so
  the diesel pages have nothing to show on them.
- Six cylinders (N57, B57) have not been tried on a car.
- Not all values have been compared with a tester (ISTA).
- Clearing fault codes has not been tried on a car yet.
- The changes of version 1.3 were tested on an emulator only, not in a car.
- The new car of version 1.4 has not been tried in a car.
- What version 1.5 adds, the choice of car and language in the installer, the number or name on the car, **Hide DPF**
  and the popup at the start of a regeneration, has not been tried on a head unit in a car.
- Version 1.5 takes the oil temperature from the figure the engine sends to the instrument cluster; this has not been
  tried in a car.
- What version 1.5.1 adds, the gearbox oil temperature (on the Gearbox page, on an N57 on the Engine page) and the
  engine load on an N57's Engine page, has not been tried in a car.
- What version 1.6 adds, the **xDrive ON/OFF** switch, has not been tried in a car. The cars its check knows are
  listed in [third_party/nbtxdrive](third_party/nbtxdrive/src/diagnostics/compatibility.hpp).
- The changes of version 1.7 have not been tried in a car, apart from the tyre pressures from the stability control.
  MOST 4.3 was not tried by NBTmonitor on any head unit.
- The changes of version 1.8 have not been tried in a car.
- The changes of version 1.9 have not been tried in a car.
- The changes of version 2.0 have not been tried in a car.

Where each value comes from and what is not verified: [apps/dpf/README.md](apps/dpf/README.md).

## Install with the .exe

You need a car with the first-generation NBT unit and root SSH access to it, an ENET cable in the OBD port with
the ignition on, and a Windows PC.

Run **NBTmonitor-Installer.exe**. It walks you through four steps: accept the risk and press **Start**, then
**Connect**, **Install** and **Restart NBT**. Before **Install**, pick the car, which the window shows, the engine,
**B47**, **N47** (four cylinders), **N57** or **B57** (six), and the language of the car's screen, **English**,
**Română**, **Français** or **Deutsch**: only the pictures for that car, engine and language go on the head unit. With **With number** you also
type up to 10 letters, your number plate or your name, which go on the plate of the car on the Welcome page; with **No
number** the car has none. If the car has no particulate filter any more, tick **Hide DPF**: the app then has no DPF
page and no Statistics, and does not ask for the filter's values. To change any of this, install again. The names of
about 90 common fault codes are in that language too. Keep the ignition on for 2 minutes at the first start of the page.

The cars to pick from, drawn on the Welcome page:

| Series | Cars |
|---|---|
| 1 and 2 | F20 (5 doors), F21 (3 doors), F22 Coupé, F23 Convertible |
| 3 | F30 Sedan, F31 Touring, F34 Gran Turismo, M3 (F80) |
| 4 | F32 Coupé, F36 Gran Coupé, M4 (F82) |
| 5 | F10 Sedan, F11 Touring |
| X | F25 X3, F15 X5 |

A newer version is installed the same way, over the old one: there is no need to uninstall first.

**Uninstall** removes it; after that, restart the unit and connect again so that the files are deleted.

![The installer in four steps: Safety, Connect, Install, Restart](docs/images/installer-steps.png)

At **Install** you choose the car, the engine, the language of the car's screen, the number or name on the car,
whether to hide the DPF page and, for an xDrive car, the switch:

![The Install step of the installer](docs/images/installer-car.png)

If something does not work, press **Save logs** **before** restarting the unit: a restart deletes the logs.

## Build from the source code

You need [Python 3](https://www.python.org/) with Pillow, [Node.js 22](https://nodejs.org/) or newer, QNX SDP 6.5 and
the folder `local/hmi-libs` with `libAppFramework.A.so` and `libCoreFramework.A.so` from the head unit.
Lists of fault code names of your own in `local/fault-texts.tsv`, and translated ones beside it, are built into the
fault codes page ([how](apps/dpf/README.md#fault-codes)).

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

## Thanks

**xDrive ON/OFF:** [NBTxDrive](https://github.com/SFGtoha/NBTxDrive) by [SFGtoha](https://github.com/SFGtoha), used
with the author's agreement.

**Code:** [OrpheeGT](https://github.com/OrpheeGT), for the fixes of versions 1.8, 1.9 and 2.0.

**Reports and ideas:** [4ntaury](https://github.com/4ntaury), for the N47 report and the DPF filter's kilometres
([#12](https://github.com/hu-craft1/NBTmonitor/issues/12), [#14](https://github.com/hu-craft1/NBTmonitor/issues/14)).
[iDachV](https://github.com/iDachV), for the report on NBT software of 2012 ([#16](https://github.com/hu-craft1/NBTmonitor/issues/16)).

## Warning

An experimental project. There is no warranty of any kind: it runs inside the car's iDrive and can cause restarts,
loss of functions or, in the worst case, a unit that needs repair. You install and use it at your own risk. Do not
operate it while driving.

## License

NBTmonitor and its installer: © 2026 HUCraft. The terms are in [LICENSE.md](LICENSE.md); the authors
and components used are in [docs/NOTICE.md](docs/NOTICE.md).
It may not be sold; if you pass it on, pass on the source code too, with all license files.
