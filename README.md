# NBTmonitor · HUCraft

**Diagnoză live pentru BMW diesel, direct pe ecranul original iDrive 4 (NBT).**
Fără tabletă și fără adaptor OBD lăsat în mașină: paginile apar în **MENU → Vehicle information → NBTmonitor**.

![Tur prin paginile NBTmonitor](docs/images/tour.gif)

TikTok: [@hucraftro](https://www.tiktok.com/@hucraftro)

## Ce face

NBTmonitor adaugă în unitatea mașinii pagini de diagnoză. Valorile se citesc din calculatoarele mașinii cât timp pagina
e pe ecran. Nu scrie setări în calculatoare și nu pornește regenerarea. Singurul lucru pe care îl șterge sunt codurile
de eroare ale motorului, și numai după confirmare. Ca să citească, pregătește o listă temporară de valori în
calculatorul motorului și, dacă toate valorile sunt refuzate, cere pentru scurt timp sesiunea de diagnoză extinsă.

| Pagină | Ce arată |
|---|---|
| **Welcome** | mașina văzută de sus: uși, capotă, portbagaj, lumini, semnalizare, plafonieră și presiunea în roți |
| **DPF** | funingine, cenușă, kilometri de la regenerare, temperatură și presiune pe filtru, încărcare, regenerare |
| **Statistics** | numărul de regenerări, regenerări întrerupte, timp și motorină de la ultima, funingine măsurată și calculată |
| **Engine** | temperatura, presiunea și nivelul uleiului, lichidul de răcire, motorina, turația |
| **Turbo** | presiunea turbo și ținta ei, turația turbinei, masa de aer, temperaturile de admisie |
| **Injection** | corecțiile pe cilindri, cantitatea injectată, consumul, presiunea pe rampă |
| **Battery** | nivelul de încărcare, tensiunea, curentul, temperatura, alternatorul |
| **Gearbox** | presiunile și timpii de umplere ai ambreiajelor A–E (cutie automată cu 8 trepte) |
| **Fault codes** | codurile de eroare ale motorului, cu descriere și stare, și ștergerea lor |

## Paginile

Imaginile sunt randate din fișierele aplicației, cu valori de exemplu. Nu sunt fotografii de pe o mașină.

### Welcome

Mașina de pe ecran reacționează la mașina ta.

![Welcome](docs/images/screens/welcome.png)

| Farurile aprinse | Uși, capotă și portbagaj deschise |
|---|---|
| ![Lumini](docs/images/screens/welcome-lights.png) | ![Uși deschise](docs/images/screens/welcome-open.png) |

### Filtrul de particule (DPF)

Fagurele din filtru se umple după încărcare și își schimbă culoarea. În timpul regenerării pulsează.

![DPF](docs/images/screens/dpf.png)

| În regenerare | Statistics |
|---|---|
| ![Regenerare](docs/images/screens/dpf-regeneration.png) | ![Statistics](docs/images/screens/statistics.png) |

### Motor, turbo, injecție, baterie

| Engine | Turbo |
|---|---|
| ![Engine](docs/images/screens/engine.png) | ![Turbo](docs/images/screens/turbo.png) |

| Injection | Battery |
|---|---|
| ![Injection](docs/images/screens/injection.png) | ![Battery](docs/images/screens/battery.png) |

### Cutia de viteze și codurile de eroare

| Gearbox | Fault codes |
|---|---|
| ![Gearbox](docs/images/screens/gearbox.png) | ![Fault codes](docs/images/screens/faults.png) |

## Cum se folosește

- Alegi pagina cu butoanele din stânga, cu rotița iDrive.
- Pe **DPF**, apeși încă o dată pe butonul lui pentru **Statistics**.
- Valorile apar în câteva secunde. Un `--` înseamnă că valoarea nu există sau calculatorul nu o dă.
- Ștergerea codurilor: pe **Fault codes** apeși din nou pe buton până apare coșul (dacă sunt mai multe coduri, întâi
  trec paginile), mai apeși o dată și ești întrebat, iar următoarea apăsare confirmă.

## Compatibilitate

- **Doar pentru NBT (iDrive 4).** Nu pentru CIC (iDrive 3), NBT Evo (iDrive 5 și 6) sau EntryNav.
- Folosit pe un **BMW F10 cu motor B47**. Motorul N47 e prevăzut în cod, dar nu a fost încercat.
- Nu toate valorile au fost comparate cu un tester (ISTA).
- Ștergerea codurilor de eroare nu a fost încă încercată pe mașină.

Detalii despre fiecare valoare, de unde vine și ce nu este verificat: [apps/dpf/README.md](apps/dpf/README.md)
(în engleză).

## Ce îți trebuie

- Mașină cu unitatea NBT și acces SSH de root pe ea.
- Cablu ENET în portul OBD, contactul pus.
- PC cu Windows, [Python 3](https://www.python.org/) cu Pillow și [Node.js 22](https://nodejs.org/) sau mai nou.
- QNX SDP 6.5 și folderul `local/hmi-libs` cu `libAppFramework.A.so` și `libCoreFramework.A.so` de pe unitate.

## Build și instalare

Descarcă proiectul (butonul **Code → Download ZIP**), dezarhivează-l și dă comenzile din folderul lui.

```bash
npm ci
```

```bash
python tools/build/build.py
```

```bash
npm start
```

În installer: **Conectează**, **Instalează**, apoi **Repornește NBT**. La prima pornire a paginii nu lua contactul
timp de 2 minute. După **Dezinstalează**, repornește unitatea și conectează-te din nou ca să se șteargă fișierele.

Ca să ai installerul într-un singur fișier `build/installer/NBTmonitor-Installer.exe` (după build):

```bash
npm run dist
```

## Dacă ceva nu merge

Apasă **Salvează logurile** în installer **înainte** de a reporni unitatea; la repornire logurile se șterg.

## Avertisment

Proiect independent și experimental, fără legătură cu BMW AG sau Harman. Nu are nicio garanție: rulează în iDrive-ul
mașinii și poate provoca reporniri, pierderea unor funcții sau, în cel mai rău caz, o unitate care trebuie reparată.
Îl instalezi și îl folosești pe riscul tău. Nu umbla la el în timp ce conduci.

## Licență

NBTmonitor și installerul: © 2026 HUCraft. Condițiile și componentele folosite sunt în [LICENSE.md](LICENSE.md).
Programul nu poate fi vândut; dacă îl dai mai departe, dă și codul sursă, cu tot cu fișierele de licență.
