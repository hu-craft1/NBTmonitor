<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- what the DPF page shows, where each value comes from, how it is built and what is not verified -->

# NBTmonitor for NBT Classic

Open **Vehicle information > NBTmonitor**. The toolbar on the left holds these buttons under one another: **Welcome**
(a hexagon), **DPF**, **Engine**, **Turbo**, **Injection**, **Battery**, **Gearbox** and **Fault codes**. Move onto a
button with the iDrive controller and press it. The DPF page has two tabs, **Monitor** and **Statistics**; pressing the DPF button on its
Monitor tab shows Statistics, and pressing it again goes back. The app opens on Welcome, and coming back to it from
Vehicle information shows the page picked last. Back returns to Vehicle information.

**Option > Settings** holds **Animations**, **Regeneration alert**, **Quick return**, **Reboot** and **Uninstall**. The
first three are on at first. Animations moves the engine, the turbocharger and what is in the filter; off, they are drawn still.
Regeneration alert brings the regeneration popup (below); off, the app asks the control units nothing while it is
closed. Quick return keeps the reader for five minutes after the page is left; off, it ends after 10 seconds. The
choices are kept in the app's folder (`animations`, `regeneration-alert`, `quick-return`) and survive a reinstall.

The language, English, Română, Français or Deutsch, is picked in the installer on the PC, not in the car. Most words are
drawn into the images, so the build makes an image archive and a text archive for each language (`images-ro.zip`,
`texts-ro.zip`, and so on), each image archive within iDrive's limit. The installer puts one language on the head unit,
as `Dpf_ALL_Images.zip` and `Dpf_ALL_Texts.zip`, and writes its code into the file `language`. The names of the fault
codes follow it; the first-start notice stays in English. The words are in `panel/words_*.py` (images) and
`page/words.hpp` (written by the page code).

The framework takes each byte of a plain string for a whole letter, so the page's own texts go through
`platform/idrive/text.hpp`, which hands them over as wide strings. When the framework libraries the page is built
against do not export what that needs, the build says so, and letters such as `ă`, `ş` and `ţ` lose their marks.

**Option > Settings > Uninstall > Yes, uninstall** takes the app off the head unit without a cable or a PC. It only
leaves the mark `uninstall` in the app's folder and says so in a popup. At the next start of the head unit (**Reboot**
does it now) the app empties its folder and removes it before anything of it is used, the manifest first, so that a
power cut leaves nothing that iDrive would load. Installing again from the PC before that restart calls it off. With
the xDrive switch set to OFF, set it ON first: the switch goes away with the app. **Not tried on a head unit.**

**Option > Settings > Reboot > Yes, reboot** restarts the head unit. It asks for the same diagnostic hard reset
as the installer's Restart NBT (`11 01` to the unit's address `63`). The page has no cable to the car's gateway, so
`nbt_dpf` asks the unit's own diagnostic server (`127.0.0.1`, port `6801`). If that does not restart it, the request
goes on the MOST diagnostic tunnel the values are read through, which an F15 refused (`nrc=11`). **The first way was
not tried on a head unit**: if nothing happens, hold the volume button for 20 seconds. The reader's log says what
the unit answered. A restart asked for this way is not counted as a failed start of the page.

The car of the Welcome page is picked in the installer too, F10 unless another one is chosen. Its drawings are in
`panel/renders/cars/<code>/`, and the codes in `panel/car_art.py`. The images of a language show the F10; for every
other car the build packs what differs, the two backdrops in each language (`car-f30-ro.zip`, and so on) with the
parts that move, and checks that the images with them laid over stay within iDrive's limit. The installer lays the
chosen car's pack over the language's images, so only that car goes on the head unit, and writes its code into the
file `car`. The pictures of the pages in these documents show the F10.

The engine is picked in the installer on the PC: B47 (the default) or N47 with four cylinders, N57 or B57 with six. The build
makes each image archive twice, with four injectors (`images-en.zip`) and with six (`images-en-6.zip`); the installer
puts the set for that engine on the head unit, under the names without `-6`, and writes `4` or `6` into the file
`cylinders`. For an N57, which has no oil pressure sensor, it also lays that engine's Engine and Gearbox pages over
the images (`n57-ro.zip`, and so on) and writes `0` into the file `oil-sensor`. For an N47, which has a pressure
switch, it lays that engine's Engine page over them (`n47-ro.zip`) and writes `2` (`1` for the B engines).

A car without its particulate filter is told to the installer too, with **Hide DPF**. It writes `0` into the file
`filter` (`1` otherwise), takes the DPF button out of `Dpf.xml`, lays welcome pictures whose words leave the filter
out over the images (`nofilter-ro.zip`, and `nofilter-f30-ro.zip` for another car than the F10), and the page does not
ask for the filter's values on the Welcome page. The filter in the drawing of the car stays.

![The Welcome page](../../docs/images/welcome.png)
![The Monitor tab](../../docs/images/dpf-monitor.png)
![The Statistics tab](../../docs/images/dpf-statistics.png)

Previews are composed from the installed images, with the models and texts the page code picks for the figures of the
design; the head unit writes the texts in its own font. Nothing here shows a reading of a real car.

## Welcome

A short guide, the HUCraft mark and link, and the chosen car, see-through and seen from its front left, with the
pressure of each tyre in a corner: the front wheels left of the car, the rear ones right of it, the far side above the
near one.

| What the car does | What the picture does | Source |
|---|---|---|
| lights on | both head lamps light with their beams, and the near tail lamp | CDS `controls.lights`, `controls.headlights` |
| indicators or hazard lights | amber lamps flash on that side; on the far side only the front ones | CDS `controls.turnSignal` |
| a door opens | that door swings out, and a warm light fills the cabin | CDS `sensors.doors` |
| the interior light is switched on | the same warm light and the two roof lamps | the light and footwell unit (FRM) |
| the bonnet opens | it lifts on its struts | CDS `sensors.lid` |
| the trunk opens | its lid lifts, and a lamp in it lights with the head lamps | CDS `sensors.trunk` |
| a tyre's pressure is right | its figure is framed in green | the tyre pressure unit |
| a tyre is low | frame and figure turn red: under 1.8 bar, or 0.4 bar and more under the highest | the tyre pressure unit |
| a tyre is over 4 bar | frame and figure turn red | the tyre pressure unit |

A door, the bonnet and the trunk lid take a few steps to open or close; with Animations off they are drawn at once.

The values of `controls.turnSignal` are not documented: the page takes 1 as left, 2 as right and 3 or more as both,
and was not checked further on a car. On one F10, lamps drawn as soon as the car reported them ran opposite to the
car's, so the picture takes each report up half a flash, 350 ms, later. Where the car reports every flash, the lamps
follow it; where it reports only the switch, the page times the flashes itself from that moment, 85 a minute, so that they
can drift from the car's. `dpf-page.log` keeps the first 40 changes it receives, with their times.

The interior light is not in CDS: the reader asks the light and footwell unit (FRM, address 0x72) for the state of the
front interior light (`22 D57C`, from its data description), about once a second while Welcome is up. **It was not
tried on a car.** If the unit does not answer, only an open door lights the cabin of the picture. `dpf-reader.log` has
a `did=D57C` line with the reply at the first reading and at each of the first changes.

The pressures stay on the picture while something is open. A wheel without a fresh reading, as just after another page,
shows the last pressure read for it, until it is read again: what you see may then be old. A wheel not read yet shows
`--` in a grey frame. The page shows `<1.0` under 1 bar and `>4.0` over 4 bar. Pressures need sensors in the wheels: a
car that only has the flat tyre indicator measures none.

A car without a tyre pressure unit of its own measures them in its stability control (DSC 0x29): when the first unit
stays silent or refuses, the reader asks there (`22 DC98` to `22 DC9B`, the same block with the low byte of each figure
first, as BMW's job files describe it). The reader stays with the unit that answered. Read on an F15: this unit sends
the pressure over the air around, so nothing is taken off it, and the page shows the car's own figures.

The tyre pressure unit sends an absolute pressure, so the page takes 1 bar off it for the air around. On one F10 the
sent figures were 1.0 bar over those of the car's own Vehicle status page. The page was not compared with a gauge: go by
the car's own display and a gauge when you set the tyres.

![Doors, bonnet and trunk open, lamps on](../../docs/images/welcome-open.png)

## xDrive switch

Only if it was picked in the installer, for a car with xDrive. The words on the left give way to the switch: a big
**ON/OFF** button, with the half lit that the car is in, and the requirements under it, in the installed language. Press
the first toolbar button (HU) again on Welcome: a line asks you to press once more, and the second press, two to eight
seconds later, switches. The same line says why a press did nothing.

With the switch, an F10 has a second drawing, in `panel/renders/cars/f10-xdrive/`, which shows what is driven, lit in
orange: the rear axle and its wheels with xDrive off, both axles and all four wheels with xDrive on, nothing while the
state is not known. Doors, bonnet and boot open over it. The installer puts that drawing in place of the usual one
(`car-f10-xdrive-en.zip`, and so on) and lays the two axles over it (`drive-f10.zip`). Without the switch an F10 keeps
the usual drawing, and the other cars keep theirs with it too.

The check and the switch are the programs of [NBTxDrive](../../third_party/nbtxdrive/README.md) by SFGtoha, unchanged.
`nbt_xdrive_check` only reads. `nbt_xdrive_switch` writes one value to the stability control (`2E DBE1`) and only when
its own conditions hold: a car its list knows, standing still, the engine running, the gearbox in P, and both control
units answering. The page asks for the state when Welcome comes up and the last answer is a minute old.

The reader `nbt_dpf` runs the program before it registers on MOST: it ends when the page asks, and the reader started
next serves the request (`/fs/ram3/dpf-xdrive-ask`), publishes the state (`/fs/ram3/dpf-xdrive`) and goes on reading.
The program's output is in `/fs/ram3/dpf-xdrive.log`, saved with the installer's **Save logs**.

**This has not been tried on a car.** The author of NBTxDrive reports a stability warning seen with xDrive off, and once
a test mode warning with a brief change in the car's behaviour; the causes are not known. Manual gearboxes and hybrids
are not supported here.

## Fault codes

![Fault codes](../../docs/images/faults.png)

The codes stored in the engine control unit (DDE) on a table of four rows; pressing the Fault codes button again shows
the next ones. **Active** means the fault is there now, **Stored** that it was confirmed, **Pending** neither. About 90
common codes of the B47 and N47 have a short text in the chosen language; the others say so, and their number can be
looked up.

With a list of your own in `local/fault-texts.tsv`, the build puts its names into the page library. It is a text file
with a tab between unit, code and text on each line, such as `12`, `245700`, `DPF heavily loaded`; lines that
start with `#` are skipped. Only unit `12`, the engine control unit, is used. That list is the English one; lists in
the same form in `local/fault-texts-ro.tsv`, `-fr.tsv` and `-de.tsv` give the other languages their names. A code that
a language has no name for is shown in English. Each name gets one row: a long one is abbreviated (`short to ground`
becomes `short gnd`), and what still does not fit is cut with `...`, in the part's name where that lets the fault after
the colon stay whole. No such list is part of this repository.

Clearing takes the same button. After the last codes, the next press turns its triangle into a **bin**. A press on the
bin asks **Clear all fault codes?**, and a further press within 8 seconds clears them; a press in the first 2 seconds of
the question does not count. An unanswered question, or another page, brings the triangle back. Clearing deletes every
fault code of the engine control unit, with what the unit stored about it, and cannot be undone. A fault that is still
there comes back. When the unit refuses, the page says **Clearing refused** for 6 seconds and the codes stay.
When the unit has cleared them, the page asks for 10 seconds to switch the ignition off for
15 seconds once parked and to look at the codes again; the button takes the message away. The page itself never
switches the ignition.

When the codes change while the page is open, the bin goes and the pages start again, so that no code is cleared that
was not shown. Up to 100 codes are shown, and a longer list is never cleared. Before the request goes out, the codes are
written to `cleared-faults` in the app's folder; without that copy nothing is sent.

## Gearbox

![Gearbox](../../docs/images/gearbox.png)

The adaptation values of the 8-speed automatic's clutches A to E, as ISTA lists them: the **fill pressures** in mbar
and the **rapid fill times** in ms. They come from the gearbox control unit (EGS, address 0x18) with `22 413A` and
`22 4140`, each five signed 16-bit figures, after the data descriptions of the ZF 8HP (`GSZFB1`, `gkeb23tu`). The page
only reads; nothing adapts or resets the gearbox. On an F10 the unit answered with figures; **they were not compared with
ISTA.** A manual gearbox has no such unit, and
the page then shows dashes. `dpf-reader.log` keeps the first reply of each whole, or the refusal of the unit.

Under the picture stands the gearbox's oil temperature; on an N57 it is on the Engine page instead.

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

On a full screen one more line stands in its own frame above the two tabs: **Filter: … km left | … km done**, the
distance the engine control unit reckons the particulate filter has left, and the distance driven since the filter was
last replaced. Both are the control unit's own figures, in steps of 10 km; a value it does not give shows as dashes,
and so does a distance of 0 since the change, which an N47 answered on a car far past it.
These two have not been read from a car yet.

## Statistics

| Row | Value |
|---|---|
| Regenerations | number of regenerations |
| Interrupted | whether the control unit says a regeneration was interrupted (see below) |
| Time and fuel since regen. | hours and litres since the last regeneration |
| Soot measured / model | soot from the pressure sensor and from the control unit's model, g |
| ECU wants regen. / locked | whether the control unit asks for a regeneration, and whether one is locked out |
| Exhaust sensors / link | temperature before the filter and before the oxidation catalyst, °C, and the link state |

A page shows the last reading of each value, and the last list of fault codes, as soon as it comes up, also after another
page or a later visit, and replaces it when it is read again: for the first seconds a figure may be an earlier one. What
is not read again within a minute turns into a dash, except the tyres on Welcome and the gearbox's figures. Apart from those two, nothing read more than half an hour ago is shown. The state of a regeneration is kept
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
| Engine | oil temperature, °C | coolant and fuel temperature, engine speed | oil pressure and its target (N57: gearbox oil temperature and engine load; N47: the switch and engine load), oil level |
| Turbo | boost, bar | boost target, turbo speed, air mass | intake and charge air temperature, ambient pressure |
| Injection | four or six cylinder corrections, mg | injected quantity, l/h, rail pressure | fuel temperature, l/100km, rail target |
| Battery | state of charge, % | voltage, battery temperature, current (plus charging, minus discharging) | alternator current, DDE voltage, outside temperature |

The oil temperature is the figure the engine control unit sends to the instrument cluster (`22 428E`). Its own filtered
figure (`4517`) reads lower than the cluster's.

The gearbox's oil temperature (`22 DA12` of the gearbox 0x18, raw − 48 °C, `--` with a manual gearbox) stands under
the picture of the Gearbox page. The N57 has no oil pressure sensor, so its two pressure cards always showed 0.0 bar:
with **6 cylinders N57** chosen, the Engine page shows the gearbox's oil temperature and the engine load (`22 F404`,
the standard OBD figure, raw × 100 / 255 %) in their place, and the Gearbox page is left without the temperature. The
installer's choice sets this: the reader reads the `oil-sensor` file when it starts. An engine control unit that
refuses `F404` is asked for the same byte under `5204` (D72N47A0's job file) and then `0004` (D70N47A0, D73N47A0).
Not verified: the engine load has not been read from a car at all (an N47 refused `F404`). An F10 B47 answered `DA12`
with 007F and 0083, which is 79 and 83 °C.

The N47 has a pressure switch (`STAT_OELDRUCKSCHALTER_EIN_WERT` in its data descriptions, 1 while the pressure is too
low): `4B61`, one byte, on the units that answer the first family's identifiers (D72N47A0), `0ABE`, two bytes, on the
others (D70N47A0, D72N47B0, D73N47A0). D71N47A0 lists `00BF`, of a family of identifiers the app does not read. With
**N47** chosen, the Engine page shows **OK** or **LOW** in the pressure's card while the engine turns at 400 rpm or
more, a dash otherwise, and the engine load beside it. Not verified: neither identifier has been read from a car; an
F10 520d refused both, so its card stays a dash.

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

## The regeneration popup

When a regeneration starts, a popup of the app comes up over whatever the head unit shows. It closes by its button or
20 seconds after it came up. A car whose DPF page was left out in the installer does not have it. It has the rank of
iDrive's own small messages, so a camera or a call stays on top of it.

With **Option > Settings > Regeneration alert** off none of what follows runs; switched off while the head unit is on,
a timer that asks nothing stays until the next start.

The rule for a running regeneration is the one above, and it has to hold in readings 1.5 s apart. It is told once: again
only after a minute of readings without a regeneration (and without a request for one), or after the engine stood for
five minutes, so a stop at the lights does not repeat it. A popup that did not come up within a minute, or that
another page took away within three seconds, is asked for again, twice at most.

- **While the app is closed** the page library looks every half minute or so, starting 30 s after the head unit: it
  asks for `44BB`, `44EF` and `5372` alone, for at most 12 s, and stops as soon as the filter is known to be idle. The
  reader is started if it is not running and then stays while the engine runs, holding its lock, so another app that
  reads through the same lock waits.
- **Only while the engine runs**, by the engine speed from CDS (400 rpm or more): a switched off car is not asked, so
  that the watch does not keep it awake.
- **The extended session is not asked for** by these looks. A car that refuses the values until it was asked for gets
  no popup before one of the pages was opened.
- **While a page is shown** the request `44BB` is read with its values (with `44EF` while a regeneration is requested),
  so the unit's lists are not filled again for the watch. The Injection page of four cylinders fills both lists: the
  popup waits there until another page is picked.

## Where the values come from

The values are not in CDS. The reader `nbt_dpf` asks the diesel control unit (DDE, diagnostic address 0x12), on
Welcome two other units and on Gearbox the gearbox's, through the MOST diagnostic tunnel, like ISTA does. It never writes a setting and never starts a regeneration, and it resets the head unit only when asked to as above. It reads while a
page is on screen, holds the same lock as every reader of this project (so two apps never talk to the control unit
at once).

The reader opens the head unit's MOST server as version 4.4. Software of 2012 (`NBT_A12201I`, `NBT_C12341I`) serves
4.3 only: after a second without an answer the reader asks for 4.3 too, and uses the one that lets it in. NBTmonitor
was not run on such a head unit. `dpf-reader.log` has each state of the link. It stays for five minutes after the last
request, without asking anything, so that the values are there at once when the page comes back. With **Quick return**
off it ends 10 seconds after the last request, unless the regeneration alert is on, whose looks would else start it
each time. Without a page shown only the regeneration popup's looks ask (above). A reader that ends while a page stays
open, for example because the control unit stopped answering, is started again after 15 s, then at most once a minute.

| What it sends | To | When |
|---|---|---|
| `2C 03 F302`, `2C 01 F302` empty and fill a list (and `F303`) | DDE 0x12 | when a page is opened |
| `22 F302`, `22 F303` read a list | DDE 0x12 | the values of the DPF and engine pages, over and over |
| `22 xxxx` read data by identifier | DDE 0x12 | only a value the unit does not take into a list |
| `22 DCD5` to `22 DCD8` | tyre pressure unit 0x20 (assumed) | on Welcome, one block for each wheel |
| `22 DC98` to `22 DC9B` | stability control 0x29 | the same, only while the unit above has not answered |
| `22 D57C` interior light status | light and footwell unit 0x72 | on Welcome, about once a second |
| `22 413A`, `22 4140` clutch adaptation | gearbox 0x18 | on Gearbox, every 3 s |
| `22 DA12` oil temperature | gearbox 0x18 | on Gearbox; on an N57 on Engine |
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
| filter's distance left | 4C78 | 0BA4 | 2 | × 10 km |
| since filter change | 4C79 | 0BA5 | 4 | × 10 km |

### The lists

The B47 of the car this was built on refuses most values when they are asked one by one, and answers them through its own
lists, which BMW's testers use. The reader empties a list (`2C 03 F302`), adds the values of the page to it, one request
each (`2C 01 F302 461B 01 02`: identifier, from its first byte, two bytes), and then reads the whole list with
`22 F302` again and again. A list takes five values, so a page with more uses `F303` as well. A list is kept in the
control unit's working memory: nothing is stored and nothing is set, and the ignition clears it. A unit that refuses the
second list, takes fewer values or keeps only the last one is read accordingly, and one without lists is asked one by one
as before. A value refused in a list is asked there under its other identifiers before it is asked one by one: the N57
of an F15 (`D75BX7A0`) refuses nearly every value asked one by one, and has the engine load under `5204` only. The log
has `nbt_dpf list` lines: the first replies with their bytes, and each request that was refused. Lists that were given
up, or a value refused there for another reason than `31`, are tried again every 10 seconds while a value of the page
is refused: an engine that starts may refuse for a moment.

The values of the Engine, Turbo, Injection and Battery pages were read this way on a **B47** standing with the engine
idling. The battery's charge (`43C2`) was not among them: where the unit refuses it, the charge is computed from
the battery sensor's memory (`403B`), as the charge it holds over the capacity it has left. The fuel consumption in l/h is computed
from the engine speed and the injected quantity. The DPF values were read through the lists on that N57; where a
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

Values asked one by one follow each other 0.1 s apart, the requests of the lists 0.01 s apart. A value refused under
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
digits at most; `name off` leaves a value out, and a negative `mul` turns a sign round. A line that does not parse stops the reader, so the page never shows values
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
- **The popups' rank** under the cameras and calls was not tried in a car.
- **The empty task that keeps the iDrive's queue awake**, four times a second from the start of the head unit, was not
  tried in a car with NBTmonitor.
- **The gearbox values** were not compared with those of ISTA.
- **The moving pictures** were not tried on a head unit. It is not known how smoothly it redraws them.
- **The regeneration status** `0x5372` and the meaning of its bit 0 are not confirmed on a car.
- **The page's texts as wide strings** showed right in an emulator; they were not tried on a head unit.
- **The regeneration popup** was seen in an emulator, not on a head unit: its coming up by itself was tried only with
  the test harness on a PC. Neither is it known that the engine speed reaches the app while its page was never opened;
  without it nothing is looked at.
- **The reader's requests for its lists** are 10 ms apart (30 ms before), so that values come sooner. The control unit
  was not asked this fast on a car.
- **The values of the Engine, Turbo, Injection and Battery pages** come from the B47 data descriptions and were not
  compared with another tool.
- **The oil temperature from `428E`** was not tried on a car: that the unit answers it and that it matches the cluster.
- **The N47's switch** was not read on a car.
- **The pressures from the stability control** (`22 DC98` to `DC9B`) were read on one F15 only. `dpf-reader.log` names
  the unit that was asked and keeps the reply whole.
- **Six cylinders** were not tried on a car: neither on a head unit nor the answers of an N57 to
  `22 5595` and `22 5596`.
- **The identifiers are from the BMW data descriptions, not from a car.** Whether your control unit answers them is only
  known once it has. Check `/fs/ram3/dpf-reader.log` after opening the page: it names, for each value, the identifier
  that gave the first reading and the ones the control unit refused. `nbt_dpf start build=32` shows which reader ran.
- **Interrupted** is a status word in the data descriptions, not a counter: the page shows yes for anything but 0. An
  N47 sent 0, then 32768 with the same number of regenerations. What its bits stand for is not known.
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
| `xdrive.hpp` | what the page and the reader say about the xDrive switch |
| `panel/` | the image generator, the pictures of the pages and the checks of the generated layout |
| `dids.cfg` | the table of values the reader asks for |

Licensing: [LICENSE.md](LICENSE.md). The diagnostic programs contain the PolyForm Noncommercial MOST client, so the app is
for noncommercial use.
