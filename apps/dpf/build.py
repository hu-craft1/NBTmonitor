# SPDX-License-Identifier: GPL-3.0-only
# build the DPF page and its two QNX programs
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
NAME = "Dpf"
sys.path.insert(0, str(ROOT / "tools/build"))
sys.path.insert(0, str(ROOT / "platform/sport-page/panel"))
sys.path.insert(0, str(HERE / "panel"))
from layout import Panel
import fault_texts
import qnx_toolchain as qnx
from idrive_page import build_images, build_library, write_symbols, LANGUAGES

PROGRAMS = ("nbt_sport", "nbt_dpf")
FAULT_TEXTS = ROOT / "local/fault-texts.tsv"  # your own list of fault code names, if you have one


def page(args, stage):
    shared = ROOT / "platform/sport-page"
    files = ("page.cpp", "visit.cpp", "subscriptions.cpp", "tick.cpp", "settings.cpp")
    sources = [HERE / "page/entry.cpp", *(shared / f for f in files)]
    library = stage / f"lib{NAME}.so"
    flags, include = [], stage / "include"
    if FAULT_TEXTS.is_file():
        table = include / "apps/dpf/page/fault_texts.inc"
        table.parent.mkdir(parents=True)
        count, cut = fault_texts.write(FAULT_TEXTS, table)
        print(f"Fault texts: {count} engine codes from local/{FAULT_TEXTS.name}, {cut} of them cut with ...")
        flags = ["-I", include, "-DDPF_FAULT_TEXTS"]
    else:
        print(f"Fault texts: no local/{FAULT_TEXTS.name}, only the short built-in names")
    nm, providers = build_library(args, library, sources, flags)
    shutil.rmtree(include, ignore_errors=True)  # in the library now: not a file of the head unit
    write_symbols(library, nm, providers, stage / "symbols.txt")
    build_images(stage / f"{NAME}_ALL_Images.zip", Panel(args.factory_flag).generate(stage / f"{NAME}.xml"))
    # the same images with six injectors: the installer copies one of the two sets to the head unit
    six = stage / "six"
    six.mkdir()
    build_images(six / f"{NAME}_ALL_Images.zip", Panel(args.factory_flag, 6).generate(six / f"{NAME}.xml"))
    (six / f"{NAME}_ALL_Images.zip").replace(stage / f"{NAME}_ALL_Images_6.zip")
    shutil.rmtree(six)
    shutil.copyfile(HERE / f"page/{NAME}.manifest", stage / f"{NAME}.manifest")
    with ZipFile(stage / f"{NAME}_ALL_Texts.zip", "w", ZIP_DEFLATED) as texts:
        for language in LANGUAGES:
            settings = "90=Animations\n91=On\n92=Off\n"  # the Option menu
            texts.writestr(language + ".txt", f"100000={language}\n1=NBTmonitor\n2=Welcome\n{settings}")


def dpf_program(binary):
    most = ROOT / "platform/most-dsi"
    reader = HERE / "reader"
    sources = [reader / "main.cpp", reader / "transport.cpp", most / "dsi_client.cpp", most / "most/client.cpp"]
    command = [qnx.tool("qcc"), *qnx.CXX_FLAGS, "-I" + most.as_posix(), "-I" + ROOT.as_posix(),
               *(path.as_posix() for path in sources), "-o", binary.as_posix(), "-lm"]
    subprocess.run(command, cwd=binary.parent, check=True)


def package(stage, folder):
    payload = folder / "payload"
    payload.mkdir(exist_ok=True)
    with ZipFile(folder / f"{NAME}.zip", "w") as archive:
        for path in sorted(stage.iterdir()):
            if path.name not in ("symbols.txt", f"{NAME}_ALL_Images_6.zip"):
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
        shutil.copyfile(HERE / "dids.cfg", stage / "dids.cfg")
        package(stage, folder)
    print(folder / f"{NAME}.zip")


if __name__ == "__main__":
    main()
