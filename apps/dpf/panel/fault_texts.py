# SPDX-License-Identifier: GPL-3.0-only
# the names of fault codes from a list of your own, shortened to one row each, as a table for the page library
# the list is a text file with tabs between unit, code and text; it is not part of this repository
import re

import labels
from preview import head_unit_font

ENGINE = "12"         # the unit whose codes the page reads
PREFIX = "000000   "  # the code before a name
SPARE = 14            # the head unit's letters are not exactly the ones measured here
CHARS = 70            # a row of the page holds 79 bytes: the code, then the name
KEPT = 12             # letters of a part's name that a cut leaves at least
TRAILING = " ,:;.-/(&"  # not left standing before ...

# used in this order on a name that is too long, until it fits: the plainest ones first
SHORTER = (
    ("above upper limit", "high"), ("below lower limit", "low"), ("implausibly high", "high"),
    ("implausibly low", "low"), ("DDE internal hardware", "DDE hardware"), ("DDE internal", "DDE"),
    ("CAN message services", "CAN services"), ("CAN message", "CAN"), ("short to ground", "short gnd"),
    ("short to B+", "short +"), ("open or short", "open/short"), ("short circuit", "short"),
    ("open circuit", "open"), ("output stage", "driver"), ("NOx sensor before cat", "NOx pre-cat"),
    ("NOx sensor after cat", "NOx post-cat"), ("Lambda sensor after cat", "Lambda post-cat"),
    ("Exhaust temp sensor", "Exh. temp"), ("Turbo actuator (VNT)", "VNT"), ("Low-pressure", "LP"),
    ("High-pressure", "HP"), (", control", ""), (", signal:", ":"), ("Swirl flap actuator", "Swirl flap"),
    ("Throttle actuator", "Throttle"), ("calculated wrongly", "wrong"), ("oxygen", "O2"),
    ("electrical or mechanical fault or overheated", "faulty or hot"), ("temperature", "temp"),
    ("pressure sensor", "press. sens."), ("pressure", "press."), ("sensor", "sens."),
    ("accelerator pedal", "pedal"), ("switched off from bus", "off bus"), ("cannot be", "not"),
    ("too high", "high"), ("too low", "low"), ("control unit", "ECU"), ("control", "ctrl"), ("actuator", "act."),
    ("regeneration", "regen"), ("exhaust", "exh."), ("internal", "int."), ("message", "msg"),
    ("voltage", "volt."), ("communication", "comm."), ("position", "pos."), ("cylinder", "cyl."),
    ("correction", "corr."), ("monitoring", "check"), ("maximum", "max."), ("minimum", "min."),
    ("injector", "inj."), ("catalyst", "cat"), ("calculated", "calc."), ("combustion", "comb."),
    ("starter-alternator", "starter-alt."), ("mechanically", "mech."), ("electrically", "electr."),
    ("electrical", "electr."), ("mechanical", "mech."), ("deviation", "dev."), ("adaptation", "adapt."),
    ("implausible", "wrong"), ("invalid", "bad"), ("overheated", "hot"), ("solenoid ", ""), ("and", "&"),
    ("while braking", "on braking"), ("too small", "small"), ("battery", "batt."), ("turbine", "turb."),
    ("engine", "eng."), ("request", "req."), ("checksum", "CRC"), ("measured", "meas."), ("different", "diff."),
    ("difference", "diff."), ("between", "vs"), ("upstream of", "before"), ("downstream of", "after"),
    ("detection", "detect."), ("transferable", "usable"), ("temp sens.", "temp"), ("press. sens.", "press."),
    ("output", "out"), ("supply", "supp."), ("signal", "sig."), ("feedback", "fdbk"), ("limit", "lim."),
    ("characteristic", "curve"), ("plausibility", "plaus."), ("relative to", "vs"), ("compared to", "vs"),
    ("the ", ""),
)


def engine_codes(source):
    """code -> text of the engine's rows; the first row of a code counts"""
    found = {}
    for number, line in enumerate(source.read_text(encoding="utf-8-sig").splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        cells = [cell.strip() for cell in line.split("\t")]
        if len(cells) != 3 or not re.fullmatch("[0-9A-Fa-f]{6}", cells[1]):
            raise SystemExit(f"{source.name}, line {number}: not unit, code and text with tabs between them")
        if cells[0] == ENGINE and cells[2]:
            found.setdefault(int(cells[1], 16), " ".join(cells[2].split()))
    return found


def replaced(text, long, short):
    """text with every whole-word long written short, and with its capital where it had one"""
    left = "(?<![A-Za-z])" if long[0].isalpha() else ""
    right = "(?![A-Za-z])" if long[-1].isalpha() else ""

    def as_written(found):
        return short[:1].upper() + short[1:] if found.group()[0].isupper() else short

    out = re.sub(left + re.escape(long) + right, as_written, text, flags=re.I)
    return re.sub(r"(?<!\.)\.\.(?!\.)", ".", out)


def abbreviated(text, fits):
    for long, short in SHORTER:
        if fits(text):
            break
        text = replaced(text, long, short)
    return text


def ended(text, fits):
    """as many whole words as fit before ..."""
    words = text.split(" ")
    while len(words) > 1 and not fits(" ".join(words).rstrip(TRAILING) + "..."):
        words.pop()
    cut = " ".join(words).rstrip(TRAILING)
    while cut and not fits(cut + "..."):
        cut = cut[:-1]
    return cut + "..."


def cut_to_fit(text, fits):
    """what happened, after the last colon, stays whole where the part's name before it can give way"""
    part, colon, event = text.rpartition(": ")
    words = part.split(" ")
    while colon and len(words) > 1:
        words.pop()
        name = " ".join(words).rstrip(TRAILING)
        if len(name) < KEPT:
            break
        if fits(name + "...: " + event):
            return name + "...: " + event
    return ended(text, fits)


def one_row(text, fits):
    """the name as one row holds it: abbreviated, then without its remarks in brackets, and cut as a last resort"""
    if fits(text):
        return text
    short = abbreviated(text, fits)
    if not fits(short):
        short = abbreviated(re.sub(r"\s*\([^()]*\)", "", text), fits)
    if not fits(short):
        short = re.sub(r"^DDE: ", "", short)
        # a message's long name goes after what happened to it, so that the cut takes the name
        short = re.sub(r"^CAN (\S+): (.+)$", r"CAN: \2 (\1)", short)
    short = short[:1].upper() + short[1:]
    return short if fits(short) else cut_to_fit(short, fits)


def fitting():
    """says whether a name fits the row of the fault table beside its code"""
    face = head_unit_font()
    width = next(width for _, _, width in labels.COLUMNS)
    room = width - labels.INSET - face.getlength(PREFIX) - SPARE
    return lambda words: len(words) <= CHARS and face.getlength(words) <= room


def quoted(text):
    return '"%s"' % text.replace("\\", "\\\\").replace('"', '\\"').replace("?", "\\?")


def write(source, target):
    """writes the table the page library includes, sorted by code; says how many codes and how many are cut"""
    fits = fitting()
    rows, cut = [], 0
    for code, text in sorted(engine_codes(source).items()):
        name = one_row(text, fits)
        cut += "..." in name and "..." not in text
        rows.append("    {0x%06X, %s},\n" % (code, quoted(name)))
    if not rows:
        raise SystemExit(f"{source.name} has no codes of the engine (unit {ENGINE})")
    head = "// written by fault_texts.py from the list in local/\nstatic const FaultName fault_texts[] = {\n"
    target.write_text(head + "".join(rows) + "};\n", encoding="utf-8")
    return len(rows), cut
