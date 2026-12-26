<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what the DPF page shows, where each value comes from, how it is built and what is not verified -->

# NBTmonitor for NBT Classic

Open **Vehicle information > NBTmonitor**. The toolbar on the left holds these buttons under one another: **Welcome**
(a hexagon), **DPF**, **Engine**, **Turbo**, **Injection**, **Battery**, **Gearbox** and **Fault codes**. Move onto a
button with the iDrive controller and press it. The DPF page has two tabs, **Monitor** and **Statistics**; pressing the DPF button on its
Monitor tab shows Statistics, and pressing it again goes back. The app opens on Welcome, and coming back to it from
Vehicle information shows the page picked last. Back returns to Vehicle information.

**Option > Animations** is on at first and moves the engine, the turbocharger and what is in the filter; off, they
are drawn still. The choice is kept in the app's folder (`animations`) and survives a reinstall.

How many cylinders the engine has, four (the default) or six, is picked in the installer on the PC. The build makes
the images twice, `Dpf_ALL_Images.zip` with four injectors and `Dpf_ALL_Images_6.zip` with six; the installer copies
one of them to the head unit, under the first name, and writes `4` or `6` into the file `cylinders`. The phone app
does not ask yet and copies the images for four.

![The Welcome page](../../docs/images/welcome.png)
![The Monitor tab](../../docs/images/dpf-monitor.png)
![The Statistics tab](../../docs/images/dpf-statistics.png)

Previews are composed from the installed images, with the models and texts the page code picks for the figures of the
design; the head unit writes the texts in its own font. Nothing here shows a reading of a real car.

## Welcome

A short guide, the HUCraft mark and link, and the see-through car seen from above with its cabin, and the
pressure and the colour of each tyre.

| What the car does | What the picture does | Source |
|---|---|---|
| lights on | two head beams, both head lamps and both tail lamps light up | CDS `controls.lights`, `controls.headlights` |
| indicators or hazard lights | amber lamps flash on that side, front and rear | CDS `controls.turnSignal` |
| a door opens | that door swings out, and a warm light fills the cabin | CDS `sensors.doors` |
| the interior light is switched on | the same warm light | the light and footwell unit (FRM) |
| the bonnet opens | it lifts, with its badge | CDS `sensors.lid` |
| the trunk opens | its lid lifts | CDS `sensors.trunk` |
| a tyre's pressure is right | the tyre turns green | the tyre pressure unit |
| a tyre is low | tyre and pill turn red: under 1.8 bar, or 0.4 bar and more under the highest | the tyre pressure unit |
| a tyre is over 4 bar | tyre and pill turn red | the tyre pressure unit |

The values of `controls.turnSignal` are not documented: the page takes 1 as left, 2 as right and 3 or more as both,
and was not checked further on a car. On one F10, lamps drawn as soon as the car reported them ran opposite to the
car's, so the picture takes each report up half a flash, 350 ms, later. Where the car reports every flash, the lamps
follow it; where it reports only the switch, the page times the flashes itself from that moment, 85 a minute, so that they
can drift from the car's. `dpf-page.log` keeps the first 40 changes it receives, with their times.

The interior light is not in CDS: the reader asks the light and footwell unit (FRM, address 0x72) for the state of the
front interior light (`22 D57C`, from its data description), about once a second while Welcome is up. **It was not
tried on a car.** If the unit does not answer, only an open door lights the cabin of the picture. `dpf-reader.log` has
a `did=D57C` line with the reply at the first reading and at each of the first changes.

The pressures leave the picture while anything is open, and the tyres keep their colour. A wheel without a fresh
reading, as just after another page, shows the last pressure read for it, until it is read again: what you see may then
be old. A wheel not read yet shows `--` and keeps the colour of the drawing. The page shows `<1.0` under 1 bar and `>4.0`
over 4 bar. Pressures need sensors in the wheels: a car that only has the flat tyre indicator measures none.

The tyre pressure unit sends an absolute pressure, so the page takes 1 bar off it for the air around. On one F10 the
sent figures were 1.0 bar over those of the car's own Vehicle status page. The page was not compared with a gauge: go by
the car's own display and a gauge when you set the tyres.

![Doors, bonnet and trunk open, lamps on](../../docs/images/welcome-open.png)

## Fault codes

![Fault codes](../../docs/images/faults.png)

The codes stored in the engine control unit (DDE) on a table of four rows; pressing the Fault codes button again shows
the next ones. **Active** means the fault is there now, **Stored** that it was confirmed, **Pending** neither. About 90
common codes of the B47 and N47 have a short English text; the others say so, and their number can be looked up.

With a list of your own in `local/fault-texts.tsv`, the build puts its names into the page library. It is a text file
with a tab between unit, code and text on each line, such as `12`, `245700`, `DPF heavily loaded`; lines that
start with `#` are skipped. Only unit `12`, the engine control unit, is used. Each name gets one row: a long one is
abbreviated (`short to ground` becomes `short gnd`), and what still does not fit is cut with `...`, in the part's name
where that lets the fault after the colon stay whole. No such list is part of this repository.

Clearing takes the same button. After the last codes, the next press turns its triangle into a **bin**. A press on the
bin asks **Clear all fault codes?**, and a further press within 8 seconds clears them; a press in the first 2 seconds of
the question does not count. An unanswered question, or another page, brings the triangle back. Clearing deletes every
fault code of the engine control unit, with what the unit stored about it, and cannot be undone. A fault that is still
there comes back.

## Gearbox

![Gearbox](../../docs/images/gearbox.png)

The adaptation values of the 8-speed automatic's clutches A to E, as ISTA lists them: the **fill pressures** in mbar
and the **rapid fill times** in ms. They come from the gearbox control unit (EGS, address 0x18) with `22 413A` and
`22 4140`, each five signed 16-bit figures, after the data descriptions of the ZF 8HP (`GSZFB1`, `gkeb23tu`). The page
only reads; nothing adapts or resets the gearbox. On an F10 the unit answered with figures; **they were not compared with
ISTA.** A manual gearbox has no such unit, and
the page then shows dashes. `dpf-reader.log` keeps the first reply of each whole, or the refusal of the unit.

## Monitor

Six cards and the filter. As the soot load rises, the walls of the honeycomb behind the window of the filter turn a
colour, from the inlet up to the load's share of the window, in 10 steps: blue below 45 %, amber below 85 %, then red.
The holes stay dark, the rest of the honeycomb keeps its natural colour and nothing is drawn over it. The load in percent
stands under the filter. The 100 % mark is **45 g** of soot, a display reference chosen for the picture; it is not a limit
of the control unit. Below it a pill says **Regeneration not running**, **running** or **blocked** (the control unit
reports a locked regeneration); it is left out while the control unit says nothing about it.

| Card | Value | Unit |
|---|---|---|
| Soot | soot mass the control unit calculated | g, one decimal |
| Ash | ash mass | g, one decimal |
| Since regeneration | distance since the last regeneration | km |
| Temperature before DPF | exhaust temperature before the filter | °C |
| Pressure difference | pressure drop over the filter | mbar |
| Regeneration every | average distance between regenerations | km |

## Statistics

| Row | Value |
|---|---|
| Regenerations | number of regenerations |
| Interrupted | regenerations interrupted (see below) |
| Time and fuel since regen. | hours and litres since the last regeneration |
| Soot measured / model | soot from the pressure sensor and from the control unit's model, g |
| ECU wants regen. / locked | whether the control unit asks for a regeneration, and whether one is locked out |
| Exhaust sensors / link | temperature before the filter and before the oxidation catalyst, °C, and the link state |

A page shows the last reading of each value, and the last list of fault codes, as soon as it comes up, also after another
page or a later visit, and replaces it when it is read again: for the first seconds a figure may be an earlier one. What
is not read again within a minute turns into a dash, except the tyres on Welcome and the gearbox's figures. The state of a regeneration is kept
for a minute at most. A dash means the value is missing or refused by the control unit. After a restart of the head unit every
value starts empty.

## Engine, Turbo, Injection and Battery

![Engine](../../docs/images/engine.png)
![Turbo](../../docs/images/turbo.png)
![Injection](../../docs/images/injection.png)
![Injection with six cylinders](../../docs/images/injection-six.png)
![Battery](../../docs/images/battery.png)

| Page | Under the picture | Left cards | Right cards |
|---|---|---|---|
| Engine | oil temperature, °C | coolant and fuel temperature, engine speed | oil pressure and its target, oil level |
| Turbo | boost, bar | boost target, turbo speed, air mass | intake and charge air temperature, ambient pressure |
| Injection | four or six cylinder corrections, mg | injected quantity, l/h, rail pressure | fuel temperature, l/100km, rail target |
| Battery | state of charge, % | voltage, battery temperature, current | alternator current, DDE voltage, outside temperature |

Boost and its target are shown above the ambient pressure (above 1013 mbar while the ambient pressure is unknown), and
never below 0. A cylinder correction is green up to 2.5 mg either way and amber beyond. The colours are a reading aid
chosen for the picture, not a limit of BMW or of the control unit.

With six cylinders the page asks cylinders 5 and 6 too (`22 5595`, `22 5596`, after `22 5591` to `5594` for the first
four, as BMW's description of the N57 numbers them), and the fuel consumption in l/h is worked out for six.

iDrive draws the first 60 components of a page, texts counted like images, and silently leaves out the rest. The page has
exactly 60: the figures of Statistics, Gearbox and Fault codes are texts in iDrive's own font, over the lines of the
picture, and these pages have no Statistics view. The build stops when a page places more.

## Moving pictures

One layer above the pictures moves, about three times a second.

| Page | What moves | Still when |
|---|---|---|
| DPF, Monitor tab | pale puffs leave the pipe | the pressure difference is 0 |
| DPF, during a regeneration | the walls of the whole honeycomb pulse from dull red to light red-orange | no regeneration runs |
| Engine | the pulleys turn, faster from 1500 rpm | the engine speed is 0 |
| Turbo | the compressor wheel turns, faster from 60 000 rpm | the air mass is 0 |
| Injection and Battery | nothing | always |

Everything is still while no value has arrived, on the Statistics tab and on the split screen. The movement is a sign that
the part works; its speed is not the real speed.

A regeneration runs when bit 0 of the status value `0x5372` is set (the status byte of OBD PID 8B in the B47
description). A car that refuses that value shows the glow while the control unit asks for a regeneration and the
temperature before the filter is at least 500 °C. Both rules are assumptions that no car has confirmed.

## Where the values come from

The values are not in CDS. The reader `nbt_dpf` asks the diesel control unit (DDE, diagnostic address 0x12), on
Welcome two other units and on Gearbox the gearbox's, through the MOST diagnostic tunnel, like ISTA does. It never writes a setting and never starts a regeneration. It runs only while
the page is on screen, holds the same lock as every reader of this project (so two apps never talk to the control unit
at once). It stays for five minutes after the page is left, without asking anything, so that the values are there at once
when the page comes back.

| What it sends | To | When |
|---|---|---|
| `2C 03 F302`, `2C 01 F302` empty and fill a list (and `F303`) | DDE 0x12 | when a page is opened |
| `22 F302`, `22 F303` read a list | DDE 0x12 | the values of the DPF and engine pages, over and over |
| `22 xxxx` read data by identifier | DDE 0x12 | only a value the unit does not take into a list |
| `22 DCD5` to `22 DCD8` | tyre pressure unit 0x20 (assumed) | on Welcome, one block for each wheel |
| `22 D57C` interior light status | light and footwell unit 0x72 | on Welcome, about once a second |
| `22 413A`, `22 4140` clutch adaptation | gearbox 0x18 | on Gearbox, every 3 s |
| `19 02 0C` read fault codes | DDE 0x12 | on Fault codes, every 3 s |
| `14 FF FF FF` clear fault codes | DDE 0x12 | only after the confirming press on the bin |
| `10 03`, `10 01` session control | DDE 0x12 | only while the filter's six values are refused (see below) |

`dids.cfg` (installed next to the app) lists the identifiers, width and scale of each value. The defaults come from the
EdiabasX documentation of the BMW data descriptions (SGBD) of **N57 DDE7.3** (D73N57E0), **B47/B57 DDE 8.32** (D83BX7C0) and
the **N47** descriptions (D70N47A0 to D73N47A0, D72N47B0). Two families of identifiers exist, with the same widths and
scales, so each line of the file names both and the reader asks them in turn:

| Value | 1st DID (N57, B47, some N47) | 2nd DID (other N47) | Bytes | Scale |
|---|---|---|---|---|
| soot | 44BE | 03EA | 2 | × 0.015259 g |
| ash | 44BD | 03E9 | 2 | × 0.015259 g |
| since regeneration | 44BF | 03EB | 4 | m, shown as km |
| temperature before filter | 44EF | 041B | 2 | × 0.031281 − 50 °C |
| pressure difference | 44F8 | 0424 | 2 | × 0.045777 − 1000 hPa |
| regeneration every | 44C7 | 03F3 | 2 | km |
| regenerations | 44B8 | 0407 | 2 | count |
| interrupted | 44C0 | 03EC | 2 | status word |
| time since regeneration | 44B7 | 0408 | 4 | s, shown as hours |
| fuel since regeneration | 44BC | 03E8 | 2 | × 0.01 l |
| soot measured | 44B9 | 0405 | 2 | × 0.01 g |
| soot model | 44C1 | 03ED | 2 | × 0.01 g |
| ECU wants regeneration | 44BB | 0404 | 1 | 0 = no |
| regeneration locked | 44C2 | 03EE | 1 | 0 = no |
| temperature before catalyst | 44F2 | 041E | 2 | × 0.031281 − 50 °C |
| regeneration status | 5372 | none | 1 | bit 0 = running |

### The lists

The B47 of the car this was built on refuses most values when they are asked one by one, and answers them through its own
lists, which BMW's testers use. The reader empties a list (`2C 03 F302`), adds the values of the page to it, one request
each (`2C 01 F302 461B 01 02`: identifier, from its first byte, two bytes), and then reads the whole list with
`22 F302` again and again. A list takes five values, so a page with more uses `F303` as well. A list is kept in the
control unit's working memory: nothing is stored and nothing is set, and the ignition clears it. A unit that refuses the
second list, takes fewer values or keeps only the last one is read accordingly, and one without lists is asked one by one
as before. The log has `nbt_dpf list` lines: the first replies with their bytes, and each request that was refused.

The values of the Engine, Turbo, Injection and Battery pages were read this way on a **B47** standing with the engine
idling. The battery's charge (`43C2`) was not among them and may stay a dash. The fuel consumption in l/h is computed
from the engine speed and the injected quantity. The DPF values have not been read through a list on a car yet; where the
unit refuses them there, they are asked one by one as described below.

### Asked one by one

The reader asks the first identifier. When the control unit refuses it, it asks the same value again with the next one
and keeps the one that answers for as long as it runs. The first value that answers also tells the family of the car: the
values that have not answered yet start from that family, so a car with the 03xx identifiers is asked the wrong family
once, not for every value. A value refused under every identifier is skipped and shows a dash, and the others go on.

The log names each identifier that was refused and, for each value, the first one that answered, with `choice=1` for
the first identifier of its line (N57, B47, some N47) and `choice=2` for the second (the other N47).

A line about one of the identifiers of the table ends with `name=soot`, `name=ash` and so on, so the two values can be
followed through both identifiers with a search for their names. `nbt_dpf first value after N ms` says how long the first
value took.

Values asked one by one follow each other 0.1 s apart, the requests of the lists 0.03 s apart. A value refused under
every identifier is asked again 10 s later, so a unit that was not ready yet still fills the page. After the fault codes
or the gearbox's figures are read, those are left alone for 3 s; the values of another page are asked at once.

Until one of the filter's readings has answered, the engine control unit is asked for six values only, whatever the page
shows: soot, ash, distance since regeneration, temperature before the filter, pressure difference and regeneration
interval. The other values of the page follow as soon as one of the six answers, so they appear a few seconds later than
those. The tyre pressures on Welcome are read after these six too. If all six are
refused, the reader asks for the control unit's extended session (service `10 03`), reads the active session and the
soot, and asks for the default session again (`10 01`). This also happens while driving. Nothing is written and no
regeneration is started. It is tried at most three times in a row, 5 s apart, and the log has one `session step` line
for each request (`did=10003` is `10 03`, `did=10001` is `10 01`). If your car never needs it, the log has no such line.
If nothing answers after the three times, the reader goes on to the other values of the page.

An answer that cannot be used (a refusal by the head unit's tunnel, a wrong or broken frame, no reply) leaves that reading
out, is logged with its bytes, and slows the next request to 1 s. Five in a row end the reader, as a lost link does.

The reader asks only for the values of the page on screen. The values of the Engine, Turbo, Injection and Battery pages
have one identifier each. An N47 may refuse some of them or scale them differently; such a value shows a dash, and the
log says `skipped=denied` or `skipped=width` for it.

### The log

`/fs/ram3/dpf-reader.log` has one line `nbt_dpf got soot=1861` for each value the first time it arrives, whichever way it
was read, and each refusal of a list once. The one-time survey of all identifiers (`reader/survey.hpp`) is switched off
in the reader, so it does not take time from the values on screen.

A line of `dids.cfg` is `name did[/did[/did]] width signed mul add`, up to three identifiers, each four hexadecimal
digits at most; `name off` leaves a value out. A line that does not parse stops the reader, so the page never shows values
it could not scale. Edit the file on the head unit (or before building) instead of changing code.

The scales are those of the data descriptions. The page keeps soot, ash and the fuel and time values in tenths. The oldest
N47 description (D70N47A0, DDE7.0) scales the pressure difference and the regeneration interval differently and is not
covered by the defaults.

## What is not verified

- **The new pages were tested on a PC only** (the page lifecycle with the shared test harness, the wire format, the
  sessions, the image selection and the generated layout). The QNX programs and the page library were not built here,
  because the QNX SDP 6.5 and the head unit's libraries are needed for that.
- **Seen on one F10 head unit:** the toolbar buttons, the car drawing, the lamps lighting with the real ones and four
  figures from the tyre pressure unit. The pictures of the opened doors, bonnet and trunk and of the pressures were
  drawn after that and were not tried on a head unit.
- **The interior light** (`22 D57C` of the FRM) was not tried on a car: neither that the unit answers, nor that its
  reply means what the description says.
- **The pressures with 1 bar taken off** were not tried on a car. The log keeps every reply whole, with the set
  pressure of each wheel.
- **The CDS names of the doors, bonnet and trunk** come from a community list and were not confirmed on a car. The
  page's log writes what each of them sends.
- **Reading and clearing fault codes** were not tried on a car.
- **The gearbox values** were not compared with those of ISTA.
- **The moving pictures** were not tried on a head unit. It is not known how smoothly it redraws them.
- **The regeneration status** `0x5372` and the meaning of its bit 0 are not confirmed on a car.
- **The values of the Engine, Turbo, Injection and Battery pages** come from the B47 data descriptions and were not
  compared with another tool.
- **Six cylinders** were not tried on a car: neither on a head unit nor the answers of an N57 to
  `22 5595` and `22 5596`.
- **The identifiers are from the BMW data descriptions, not from a car.** Whether your control unit answers them is only
  known once it has. Check `/fs/ram3/dpf-reader.log` after opening the page: it names, for each value, the identifier
  that gave the first reading and the ones the control unit refused. `nbt_dpf start build=29` shows which reader ran.
- **Interrupted** is a status word in the data descriptions, not a counter. It may show a code, not a count.
- **The toolbar icons** are custom images. With `--factory-flag` the DPF button keeps the factory flag; the others have
  no factory picture.
- **Split screen:** every page has a narrower layout beside iDrive's split screen. The pictures, the values in the middle
  and the cylinder corrections are left out there.

## Build and install

```
python tools/build/build.py                   # the QNX SDP 6.5 and local/hmi-libs are needed
python tools/build/build.py --factory-flag
npm ci && npm start
```

Then connect, install and restart the head unit from the installer, as described in [README.md](../../README.md).
Host tests: `tools/test/run_host_tests.sh` and `npm test`.

## Startup guard

Like every page of this project, the page is checked for 2 minutes after the first start and is not loaded again if the
head unit restarts sooner.

## Files

| Path | What |
|---|---|
| `page/` | the iDrive page: models, values, lifecycle, the manifest and the description template |
| `reader/` | `nbt_dpf`, the diagnostic reader, and the files of its `nbt_sport` copy |
| `panel/` | the image generator, the pictures of the pages and the checks of the generated layout |
| `dids.cfg` | the table of values the reader asks for |

Licensing: [LICENSE.md](LICENSE.md). The diagnostic programs contain the PolyForm Noncommercial MOST client, so the app is
for noncommercial use.
