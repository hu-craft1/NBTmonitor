# SPDX-License-Identifier: GPL-3.0-only
# shortens a made-up list of fault names to one row each, and runs the fault table with it
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "tools/build"), str(ROOT / "platform/sport-page/panel"), str(ROOT / "apps/dpf/panel")]
import fault_texts

ROWS = [("12", "000100", "Short name"),
        ("12", "000200", "Exhaust temperature sensor before DPF: short to ground"),
        ("12", "000300", "A made-up fault whose name goes on and on with nothing in it that could be written shorter"),
        ("12", "000500", "CAN message ABC_DEF_GHI_JKL_MNO_PQR_STU: missing from DSC"),
        ("12", "000600", "A made-up sensor with a long name that goes on and on before the fault: short to ground"),
        ("18", "000100", "A gearbox code, which the page does not read"),
        ("12", "000400", 'Quote " and \\ and ??='), ("12", "000100", "The first row of a code counts")]


def names(fits):
    short = {code: fault_texts.one_row(text, fits) for unit, code, text in reversed(ROWS) if unit == "12"}
    assert all(fits(name) for name in short.values()), short
    assert short["000100"] == "Short name"
    assert short["000200"].startswith("Exh. temp") and short["000200"].endswith("short gnd"), short["000200"]
    assert short["000300"].startswith("A made-up fault") and short["000300"].endswith("..."), short["000300"]
    assert short["000500"].startswith("CAN: missing from DSC"), short["000500"]
    assert short["000600"].startswith("A made-up sens.") and short["000600"].endswith("...: short gnd"), short["000600"]


def main():
    names(fault_texts.fitting())
    with tempfile.TemporaryDirectory() as temp:
        folder = Path(temp)
        source = folder / "names.tsv"
        lines = ["# unit, code, text"] + ["\t".join(row) for row in ROWS]
        source.write_text("\n".join(lines) + "\n", encoding="utf-8")
        table = folder / "apps/dpf/page/fault_texts.inc"
        table.parent.mkdir(parents=True)
        assert fault_texts.write(source, table) == (6, 3)
        program = folder / "test_fault_texts"
        subprocess.run(["g++", "-std=c++11", "-Wall", "-Wextra", "-Werror", "-I", ROOT, "-I", folder,
                        "-DDPF_FAULT_TEXTS", ROOT / "apps/dpf/page/test_fault_texts_host.cpp", "-o", program],
                       check=True)
        subprocess.run([program], check=True)
        source.write_text("12\t00\tNot a code\n", encoding="utf-8")
        try:
            fault_texts.write(source, table)
        except SystemExit as error:
            assert "line 1" in str(error)
        else:
            raise AssertionError("a damaged list was taken")


if __name__ == "__main__":
    main()
