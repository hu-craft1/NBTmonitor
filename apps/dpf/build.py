# SPDX-License-Identifier: GPL-3.0-only
# build the DPF page and its QNX programs, and the two of NBTxDrive
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / "build/dpf"
sys.path.insert(0, str(ROOT / "tools/build"))
sys.path.insert(0, str(ROOT / "platform/sport-page/panel"))
sys.path.insert(0, str(HERE / "panel"))
sys.path.insert(0, str(HERE))
import fault_texts
from packs import packs, NAME
import qnx_toolchain as qnx
from elf_symbols import HMI_LIBS, dynamic_symbols
from idrive_page import build_library, write_symbols

# the check and the switch of NBTxDrive: built from its sources as they are, under its own license
XDRIVE = ROOT / "third_party/nbtxdrive"
XDRIVE_PROGRAMS = ("nbt_xdrive_check", "nbt_xdrive_switch")
PROGRAMS = ("nbt_sport", "nbt_dpf", *XDRIVE_PROGRAMS)
# what a text with any letter needs from the framework libraries; without it the page writes plain strings
WIDE_TEXT = {"_ZN3bmw9PluginApp11updateModelEjRKNS_11BasicStringItEE", "_ZN3bmw11BasicStringItEC1EPKt",
             "_ZN3bmw11BasicStringItED1Ev"}


def text_flags(libraries):
    offered = set()
    for name in HMI_LIBS:
        offered |= dynamic_symbols((libraries / name).read_bytes())[1]
    if WIDE_TEXT <= offered:
        print("Page texts: written with all their letters")
        return ["-DIDRIVE_WIDE_TEXT"]
    print("Page texts: no wide text in the framework libraries, so letters such as a-breve lose their marks")
    return []


# your own lists of fault code names, if you have them: fault-texts.tsv in English, the others named after it
def fault_lists():
    found = {}
    for language in fault_texts.LANGUAGES:
        path = ROOT / "local" / ("fault-texts.tsv" if language == "en" else f"fault-texts-{language}.tsv")
        if path.is_file():
            found[language] = path
    return found


def page(args, stage):
    shared = ROOT / "platform/sport-page"
    files = ("page.cpp", "visit.cpp", "draw.cpp", "subscriptions.cpp", "tick.cpp", "settings.cpp", "watching.cpp")
    sources = [HERE / "page/entry.cpp", *(shared / f for f in files)]
    library = stage / f"lib{NAME}.so"
    flags, include, lists = [], stage / "include", fault_lists()
    if lists:
        table = include / "apps/dpf/page/fault_texts.inc"
        table.parent.mkdir(parents=True)
        for language, (count, cut) in fault_texts.write(lists, table).items():
            print(f"Fault texts: {count} engine codes from local/{lists[language].name}, {cut} of them cut with ...")
        flags = ["-I", include, "-DDPF_FAULT_TEXTS"]
    else:
        print("Fault texts: no local/fault-texts*.tsv, only the short built-in names")
    nm, providers = build_library(args, library, sources, flags + text_flags(args.fw))
    shutil.rmtree(include, ignore_errors=True)  # in the library now: not a file of the head unit
    write_symbols(library, nm, providers, stage / "symbols.txt")
    packs(args, stage)
    shutil.copyfile(HERE / f"page/{NAME}.manifest", stage / f"{NAME}.manifest")


def dpf_program(binary):
    most = ROOT / "platform/most-dsi"
    reader = HERE / "reader"
    sources = [reader / "main.cpp", reader / "transport.cpp", most / "dsi_client.cpp", most / "most/client.cpp"]
    command = [qnx.tool("qcc"), *qnx.CXX_FLAGS, "-I" + most.as_posix(), "-I" + ROOT.as_posix(),
               *(path.as_posix() for path in sources), "-o", binary.as_posix(), "-lm", "-lsocket"]
    subprocess.run(command, cwd=binary.parent, check=True)


# with the options NBTxDrive builds them with, each a program of its own
def xdrive_programs(stage, folder):
    source, include = XDRIVE / "src/diagnostics", folder / "xdrive"
    include.mkdir(exist_ok=True)
    version = (XDRIVE / "installer/version.txt").read_text(encoding="ascii").strip()
    (include / "build_version.hpp").write_text(f'#define NBTXDRIVE_VERSION "{version}"\n', encoding="ascii")
    flags = [qnx.tool("qcc"), "-V4.4.2,gcc_ntox86", "-lang-c++", "-Os", "-Wall", "-Wextra", "-s",
             "-DNBTXDRIVE_USE_BUILD_VERSION=1", "-I" + include.as_posix(), "-I" + (source / "ref").as_posix()]
    shared = [(source / "ref" / name).as_posix() for name in ("most/client.cpp", "dsi_client.cpp")]
    for name in XDRIVE_PROGRAMS:
        command = [*flags, (source / f"{name}.cpp").as_posix(), *shared, "-o", (stage / name).as_posix()]
        subprocess.run(command, cwd=include, check=True)
    shutil.rmtree(include)


def package(stage, folder):
    payload = folder / "payload"
    payload.mkdir(exist_ok=True)
    with ZipFile(folder / f"{NAME}.zip", "w") as archive:
        for path in sorted(stage.iterdir()):
            picked = path.name.endswith("-6.zip") or path.name.startswith(("car-", "nofilter-", "n57-", "xdrive",
                                                                           "nbt_xdrive_"))
            if path.name != "symbols.txt" and not picked:  # what the setup picks from is not in the plain archive
                info = ZipInfo(f"{NAME}/" + path.name)
                info.create_system = 3
                info.external_attr = (0o100755 if path.name in PROGRAMS else 0o100644) << 16
                archive.writestr(info, path.read_bytes(), compress_type=ZIP_DEFLATED)
            path.replace(payload / path.name)


def main():
    parser = argparse.ArgumentParser()
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--hu", type=Path, help="root of the extracted NBT filesystem")
    source.add_argument("--fw", type=Path, default=ROOT / "local/hmi-libs", help="two Classic framework libraries")
    parser.add_argument("--factory-flag", action="store_true", help="keep the head unit's own flag on the toolbar button")
    args = parser.parse_args()
    args.sdp = qnx.sdp_root()
    args.fw = (args.hu / "opt/hmi/lib" if args.hu else args.fw).resolve()
    qnx.use_toolchain()
    folder = OUT / "page"
    folder.mkdir(exist_ok=True, parents=True)
    os.environ["TMP"] = os.environ["TEMP"] = str(folder)
    reader = [ROOT / "platform/sport-reader/build.py", "--files", HERE / "reader/files.cpp", "--out", OUT / "reader"]
    subprocess.run([sys.executable, "-B", *reader], cwd=ROOT, check=True)
    with tempfile.TemporaryDirectory(dir=folder) as temp:
        stage = Path(temp)
        page(args, stage)
        shutil.copyfile(OUT / "reader/nbt_sport", stage / "nbt_sport")
        dpf_program(stage / "nbt_dpf")
        xdrive_programs(stage, folder)
        shutil.copyfile(HERE / "dids.cfg", stage / "dids.cfg")
        package(stage, folder)
    print(folder / f"{NAME}.zip")


if __name__ == "__main__":
    main()
