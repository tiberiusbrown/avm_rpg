"""Compile the dialog scripts in assets/dialog into C++.

Each assets/dialog/<script>.md becomes the namespace dialog::<script>, with a function for every
`## beat` heading that shows the beat's boxes in order. A script holds only words and choices; the
quest logic that calls the functions is C++. docs/content_authoring.md describes the format.
"""

import argparse
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUTPUTS = ("dialog.h", "dialog.cpp")

# The speaker of a box without a name or portrait.
UNNAMED = "SYSTEM"
# A choice that the player backs out of with B returns this value.
CANCEL = "cancel"
OPTION_LIMIT = 254
# Editors like to type these. The dialog font has only printable ASCII.
TYPOGRAPHY = {
    "‘": "'",
    "’": "'",
    "“": '"',
    "”": '"',
    "…": "...",
    "–": "-",
    "—": "--",
    " ": " ",
}

NAME = re.compile(r"[a-z][a-z0-9_]*")
SPEAKER = re.compile(r"([A-Z][A-Z0-9_]*)(\?)?( *\(must choose\))?:(.*)")
OPTION = re.compile(r"- +([A-Za-z0-9_]+):(.*)")
KEYWORDS = set(
    "alignas alignof and and_eq asm auto bitand bitor bool break case catch char char8_t char16_t "
    "char32_t class compl concept const consteval constexpr constinit const_cast continue co_await "
    "co_return co_yield decltype default delete do double dynamic_cast else enum explicit export "
    "extern false float for friend goto if inline int long mutable namespace new noexcept not "
    "not_eq nullptr operator or or_eq private protected public register reinterpret_cast requires "
    "return short signed sizeof static static_assert static_cast struct switch template this "
    "thread_local throw true try typedef typeid typename union unsigned using virtual void "
    "volatile wchar_t while xor xor_eq".split()
)


class DialogError(ValueError):
    pass


@dataclass
class Box:
    speaker: str
    text: str
    line: int
    question: bool = False
    must_choose: bool = False
    options: list = field(default_factory=list)  # (name, label) pairs


@dataclass
class Beat:
    name: str
    line: int
    boxes: list = field(default_factory=list)

    @property
    def kind(self):
        """What the beat's function returns: nothing, a yes or no answer, or a choice."""
        last = self.boxes[-1]
        if not last.question:
            return "say"
        return "choose" if last.options else "ask"


def speakers(root=ROOT):
    """The speaker names a script may use: every NPC identity, and SYSTEM."""
    path = root / "src/npc_ids.h"
    body = re.search(r"enum NPC_ID[^{]*\{(.*?)\};", path.read_text(encoding="utf-8"), re.DOTALL)
    if not body:
        raise DialogError(f"{path}: cannot find enum NPC_ID")
    code = re.sub(r"//[^\n]*", "", body[1])
    return [name for name in re.findall(r"\bNPC_([A-Z0-9_]+)", code) if name != "NONE"] + [UNNAMED]


def plain_text(text, where):
    for typed, plain in TYPOGRAPHY.items():
        text = text.replace(typed, plain)
    text = " ".join(text.split())
    for character in text:
        if not " " <= character <= "~":
            raise DialogError(f"{where}: the font cannot show {character!r}")
    return text


def check_name(name, what, where):
    if not NAME.fullmatch(name) or name in KEYWORDS:
        raise DialogError(
            f"{where}: {what} {name!r} must be lower-case letters, digits and underscores, "
            "starting with a letter, and not a C++ keyword"
        )


def parse_script(path, known_speakers):
    """The beats of one script, in order."""
    beats = []
    for number, raw in enumerate(path.read_text(encoding="utf-8-sig").splitlines(), 1):
        where = f"{path}:{number}"
        line = raw.strip()
        if not line or line.startswith(">"):
            continue
        if line.startswith("#"):
            level = len(line) - len(line.lstrip("#"))
            title = line[level:].strip()
            if level == 1:
                continue
            if level != 2:
                raise DialogError(f"{where}: start a beat with '## name'")
            check_name(title, "beat", where)
            if any(beat.name == title for beat in beats):
                raise DialogError(f"{where}: beat {title!r} appears twice")
            beats.append(Beat(title, number))
            continue
        speaker = SPEAKER.fullmatch(line)
        option = OPTION.fullmatch(line)
        if not beats:
            raise DialogError(f"{where}: dialog belongs under a '## name' heading")
        previous = beats[-1].boxes[-1] if beats[-1].boxes else None
        if speaker:
            name, question, must_choose, text = speaker.groups()
            if name not in known_speakers:
                raise DialogError(
                    f"{where}: unknown speaker {name!r}; use one of {', '.join(known_speakers)}"
                )
            if must_choose and not question:
                raise DialogError(f"{where}: write '{name}? (must choose):'")
            if previous and previous.question:
                raise DialogError(
                    f"{where}: a question ends its beat; start a new '## name' for what follows"
                )
            box = Box(name, text.strip(), number, bool(question), bool(must_choose))
            beats[-1].boxes.append(box)
        elif line.startswith("-"):
            if not previous or not previous.question:
                raise DialogError(f"{where}: options follow a question, such as 'ELIZA?:'")
            if not option:
                raise DialogError(f"{where}: write an option as '- name: Label'")
            name, label = option[1], plain_text(option[2], where)
            check_name(name, "option", where)
            if name == CANCEL:
                raise DialogError(f"{where}: {CANCEL!r} is the value of backing out with B")
            if any(name == other for other, _ in previous.options):
                raise DialogError(f"{where}: option {name!r} appears twice")
            if not label:
                raise DialogError(f"{where}: option {name!r} has no label")
            previous.options.append((name, label))
        else:
            # A line without a speaker is most likely a box whose speaker was forgotten.
            raise DialogError(
                f"{where}: begin a box with its speaker, such as 'ELIZA:'; a box takes one line"
            )

    for beat in beats:
        where = f"{path}:{beat.line}: beat {beat.name!r}"
        if not beat.boxes:
            raise DialogError(f"{where} has no dialog")
        for box in beat.boxes:
            at = f"{path}:{box.line}"
            box.text = plain_text(box.text, at)
            if box.options and not 2 <= len(box.options) <= OPTION_LIMIT:
                raise DialogError(f"{at}: a choice needs 2 to {OPTION_LIMIT} options")
            if box.must_choose and not box.options:
                raise DialogError(f"{at}: only a choice between options can be required")
            # A choice may stand alone, after the words of an earlier box or beat.
            if not box.text and not box.options:
                raise DialogError(f"{at}: the box has no words")
    if not beats:
        raise DialogError(f"{path}: the script has no '## name' beat")
    return beats


def load_scripts(root=ROOT):
    """Every script as (name, beats), in name order."""
    known = speakers(root)
    scripts = []
    for path in sorted((root / "assets/dialog").glob("*.md")):
        check_name(path.stem, "script", path)
        scripts.append((path.stem, parse_script(path, known)))
    if not scripts:
        raise DialogError(f"{root / 'assets/dialog'}: no dialog scripts")
    return scripts


def literal(text, indent):
    """A C++ string literal, split between words into lines that fit after `indent` columns."""
    pieces, piece = [], ""
    for word in re.findall(r"[^ ]* ?", text):
        if piece and len(piece) + len(word) > 96 - indent:
            pieces.append(piece)
            piece = ""
        piece += word
    pieces.append(piece)
    quoted = ['"' + p.replace("\\", "\\\\").replace('"', '\\"') + '"' for p in pieces]
    return ("\n" + " " * indent).join(quoted)


def speaker_id(speaker):
    return "NPC_NONE" if speaker == UNNAMED else f"NPC_{speaker}"


def show(function, box, prefix):
    """A statement that begins with `prefix` and shows a box with one of the dialog functions."""
    start = f"{prefix}::{function}({speaker_id(box.speaker)}, F("
    return start + literal(box.text, len(start)) + "))"


def declaration(beat):
    if beat.kind == "say":
        return [f"DIALOG_BEAT void {beat.name}();"]
    if beat.kind == "ask":
        return [f"DIALOG_BEAT bool {beat.name}();"]
    box = beat.boxes[-1]
    values = [name.upper() for name, _ in box.options]
    if not box.must_choose:
        values.append(f"{CANCEL.upper()} = 255")
    choice = beat.name.upper()
    return [
        f"enum class {choice} : uint8_t {{ {', '.join(values)} }};",
        f"DIALOG_BEAT {choice} {beat.name}();",
    ]


def definition(beat):
    signature = declaration(beat)[-1].removeprefix("DIALOG_BEAT ").rstrip(";")
    lines = [f"{signature} {{"]
    said = beat.boxes if beat.kind == "say" else beat.boxes[:-1]
    lines += [show("dialog_show", box, "    ") + ";" for box in said]
    if beat.kind == "ask":
        lines.append(show("dialog_ask", beat.boxes[-1], "    return ") + ";")
    elif beat.kind == "choose":
        box = beat.boxes[-1]
        choice = beat.name.upper()
        if box.text:
            if box.must_choose:
                lines.append(show("dialog_show", box, "    ") + ";")
            else:
                # B on the question backs out of the choice that follows it.
                lines.append(show("dialog_show", box, "    if(!") + ")")
                lines.append(f"        return {choice}::{CANCEL.upper()};")
        for name, label in box.options:
            declare = f"    static constexpr char PROGMEM {name.upper()}_LABEL[] = "
            lines.append(declare + literal(label, len(declare)) + ";")
        labels = ", ".join(f"{name.upper()}_LABEL" for name, _ in box.options)
        lines.append("    static constexpr char const PROGMEM* const PROGMEM OPTIONS[] = {")
        lines.append(f"        {labels}}};")
        back = "false" if box.must_choose else "true"
        lines.append(
            f"    return ({choice})::dialog_options_ex({speaker_id(box.speaker)}, OPTIONS, "
            f"{len(box.options)}, {back});"
        )
    lines.append("}")
    return lines


def generate(root=ROOT):
    """The generated files by name."""
    banner = "// Generated from assets/dialog by tools/compile_dialog.py; do not edit."
    header = [
        banner,
        "#pragma once",
        "#include <stdint.h>",
        "",
        "// Each function shows the boxes of one beat in order, and blocks until the player has read",
        "// them. A beat that ends in a yes or no question returns the answer, and one that ends in",
        "// options returns the choice.",
        "",
        "// On the guest a beat is inlined into its caller, so it adds no call to the stack.",
        "#ifdef RPG_AVM",
        "#define DIALOG_BEAT __attribute__((always_inline))",
        "#else",
        "#define DIALOG_BEAT",
        "#endif",
        "",
        "namespace dialog {",
    ]
    source = [banner, '#include "dialog.h"', "", '#include "rpg.h"', "", "namespace dialog {"]
    for script, beats in load_scripts(root):
        opening = ["", f"namespace {script} {{"]
        closing = ["", f"}} // namespace {script}"]
        header += opening
        header.append("")
        for beat in beats:
            header += declaration(beat)
        header += closing
        source += opening
        for beat in beats:
            source.append("")
            source += definition(beat)
        source += closing
    header += ["", "} // namespace dialog"]
    source += ["", "} // namespace dialog"]
    return {"dialog.h": "\n".join(header) + "\n", "dialog.cpp": "\n".join(source) + "\n"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="fail when a generated file is stale")
    args = parser.parse_args()
    try:
        files = generate()
    except DialogError as error:
        sys.exit(f"error: {error}")
    for name in OUTPUTS:
        path = ROOT / "generated" / name
        current = path.read_text(encoding="utf-8") if path.exists() else None
        # An unchanged output keeps its time, so nothing that includes it recompiles.
        if current == files[name]:
            continue
        if args.check:
            sys.exit(f"error: {path} is stale; run tools/compile_dialog.py")
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(files[name], encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
