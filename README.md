# NBTmonitor · HUCraft

Diagnoză live pentru un diesel BMW, pe unitatea originală NBT (iDrive 4):
**MENU → Vehicle information → NBTmonitor**. Pagini: Welcome, filtrul de particule (DPF), motor, turbo, injecție,
baterie, cutie de viteze și coduri de eroare.

![Welcome](docs/images/welcome.png)
![DPF](docs/images/dpf-monitor.png)
![Gearbox](docs/images/gearbox.png)

Ce arată fiecare pagină, de unde vine fiecare valoare și ce nu este încă verificat:
[apps/dpf/README.md](apps/dpf/README.md) (în engleză).

> **Doar pentru NBT (iDrive 4).** Nu pentru CIC (iDrive 3), NBT Evo (iDrive 5 și 6) sau EntryNav. Programul doar
> citește; singurul lucru pe care îl poate schimba este ștergerea codurilor de eroare ale motorului, după confirmare.

## Ce îți trebuie

- Mașină cu unitatea NBT și acces SSH de root pe ea.
- Cablu ENET în portul OBD, contactul pus.
- PC cu Windows, [Python 3](https://www.python.org/) cu Pillow și [Node.js 22](https://nodejs.org/) sau mai nou.
- QNX SDP 6.5 și folderul `local/hmi-libs` cu `libAppFramework.A.so` și `libCoreFramework.A.so` de pe unitate.

## Build și instalare

Toate comenzile se dau din folderul proiectului.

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

Dacă dai programul altcuiva, dă-i și codul sursă, cu tot cu fișierele de licență; nu poate fi vândut
(vezi [LICENSE.md](LICENSE.md)).

## Avertisment

Proiect independent și experimental, fără legătură cu BMW AG sau Harman. Nu are nicio garanție: rulează în iDrive-ul
mașinii și poate provoca reporniri, pierderea unor funcții sau, în cel mai rău caz, o unitate care trebuie reparată.
Îl instalezi și îl folosești pe riscul tău. Nu umbla la el în timp ce conduci.
