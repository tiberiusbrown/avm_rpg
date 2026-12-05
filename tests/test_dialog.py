"""The dialog compiler: the script format, the C++ it generates and the mistakes it rejects."""

import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from compile_dialog import Beat, DialogError, Text, generate, load_scripts

compiler, build = sys.argv[1], Path(sys.argv[2])
work = Path(tempfile.mkdtemp(prefix="dialog-", dir=build))
(work / "src").mkdir()
(work / "assets/dialog").mkdir(parents=True)
shutil.copy(ROOT / "src/npc_ids.h", work / "src/npc_ids.h")


def script(text, name="fixture"):
    for old in (work / "assets/dialog").glob("*.md"):
        old.unlink()
    (work / f"assets/dialog/{name}.md").write_text(text, encoding="utf-8")


# Every construct of the format.
script("""# A title

> A note, which is ignored.

# plain
A text   has extra spaces, “curly quotes” and… more.

# two_lines
West: Watchtower.\\nNorth: "Village".

## several
ELIZA:   The first box   has extra spaces.
ALDEN: A box may follow at once.

> A note between boxes.

SYSTEM: “Curly quotes”, an ellipsis… and a \\ backslash.

## question
ELIZA: A statement comes first.

ELIZA?: Yes or no?

## topics
ELIZA?: What would you like to know?

- rat: The "giant" rat
- village: The village

- leave: Never mind

## forced
HOODED_FIGURE? (must choose): Which?
- one: One
- two: Two

## bare
ALDEN?:
- stay: Stay
- go: Go
""")
((_, entries),) = load_scripts(work)
beats = [entry for entry in entries if isinstance(entry, Beat)]
assert [entry.name for entry in entries] == [
    "plain", "two_lines", "several", "question", "topics", "forced", "bare"]
texts = {entry.name: entry.text for entry in entries if isinstance(entry, Text)}
# A text is one line of plain words, and a `\\n` in it breaks the line.
assert texts == {"plain": 'A text has extra spaces, "curly quotes" and... more.',
                 "two_lines": 'West: Watchtower.\nNorth: "Village".'}
assert [beat.name for beat in beats] == ["several", "question", "topics", "forced", "bare"]
assert [beat.kind for beat in beats] == ["say", "ask", "choose", "choose", "choose"]
several = beats[0].boxes
assert [box.speaker for box in several] == ["ELIZA", "ALDEN", "SYSTEM"]
assert several[0].text == "The first box has extra spaces."
assert several[2].text == '"Curly quotes", an ellipsis... and a \\ backslash.'
assert beats[2].boxes[0].options == [
    ("rat", 'The "giant" rat'), ("village", "The village"), ("leave", "Never mind")]

files = generate(work)
header, source = files["dialog.h"], files["dialog.cpp"]
assert "namespace dialog {" in header and "namespace fixture {" in header
assert "DIALOG_BEAT void several();" in header and "DIALOG_BEAT bool question();" in header
# A text is a function in the header, so that a constant table can name it.
assert "DIALOG_BEAT constexpr char const PROGMEM* plain() {" in header
assert 'return F("A text has extra spaces, \\"curly quotes\\" and... more.");' in header
assert 'return F("West: Watchtower.\\nNorth: \\"Village\\".");' in header
assert "plain()" not in source
assert "enum class TOPICS : uint8_t { RAT, VILLAGE, LEAVE, CANCEL = 255 };" in header
assert "enum class FORCED : uint8_t { ONE, TWO };" in header
assert "::dialog_show(NPC_NONE, " in source and "::dialog_ask(NPC_ELIZA, " in source
# The text always leads to the options, which allow backing out unless an answer is required.
assert "if(!::dialog_show" not in source and "OPTIONS, 3, true)" in source
assert "FORCED::CANCEL" not in source and "dialog_options_ex(NPC_HOODED_FIGURE, OPTIONS, 2, false)" in source
# A choice without words goes straight to its options.
assert "dialog_show(NPC_ALDEN, F(\"\"))" not in source

# The generated code compiles against the game's headers, and a caller can use each result.
(work / "dialog.h").write_text(header, encoding="utf-8")
(work / "dialog.cpp").write_text(source + """
constexpr char const PROGMEM* kept = dialog::fixture::plain();

int use() {
    dialog::fixture::several();
    bool yes = dialog::fixture::question();
    auto topic = dialog::fixture::topics();
    return yes + (kept != nullptr) + (dialog::fixture::two_lines() != nullptr) +
           (topic == dialog::fixture::TOPICS::CANCEL) +
           (dialog::fixture::forced() == dialog::fixture::FORCED::TWO) +
           (dialog::fixture::bare() == dialog::fixture::BARE::GO);
}
""", encoding="utf-8")
if Path(compiler).stem.lower() in ("cl", "clang-cl"):
    command = [compiler, "/nologo", "/std:c++20", "/Zs", f"/I{work}", f"/I{ROOT / 'src'}",
               f"/I{ROOT / 'generated'}", str(work / "dialog.cpp")]
else:
    command = [compiler, "-std=c++20", "-fsyntax-only", "-Wall", "-Werror", f"-I{work}",
               f"-I{ROOT / 'src'}", f"-I{ROOT / 'generated'}", str(work / "dialog.cpp")]
result = subprocess.run(command, text=True, capture_output=True)
assert not result.returncode, result.stdout + result.stderr

# Mistakes name the file and what to fix.
MISTAKES = {
    "ELIZA: Hello.\n": "under a '## name' heading",
    "## a\n": "has no dialog",
    "## a\nELIZA: x\n## a\nELIZA: y\n": "appears twice",
    "## Bad Name\nELIZA: x\n": "must be lower-case",
    "## delete\nELIZA: x\n": "not a C++ keyword",
    "### a\nELIZA: x\n": "start a beat with '## name'",
    "## a\nELIZZA: x\n": "unknown speaker 'ELIZZA'",
    "## a\nELIZA:\n": "has no words",
    "## a\nHello there.\n": "begin a box with its speaker",
    "## a\nELIZA: A wrapped\nline.\n": "a box takes one line",
    "## a\nELIZA: x\n\nA stray paragraph.\n": "begin a box with its speaker",
    "## a\nELIZA?: x\n\nELIZA: y\n": "a question ends its beat",
    "## a\nELIZA: x\n- one: One\n- two: Two\n": "options follow a question",
    "## a\nELIZA?: x\n- one: One\n": "2 to 254 options",
    "## a\nELIZA?: x\n- One\n- two: Two\n": "write an option as",
    "## a\nELIZA?: x\n- one: One\n- one: Two\n": "'one' appears twice",
    "## a\nELIZA?: x\n- cancel: One\n- two: Two\n": "backing out",
    "## a\nELIZA?: x\n- one:\n- two: Two\n": "has no label",
    "## a\nELIZA? (must choose): x\n": "only a choice between options",
    "## a\nELIZA (must choose): x\n": "? (must choose):",
    "## a\nELIZA: café\n": "cannot show",
    "# Only a title\n": "no '## name' beat or '# name' text",
    "# a_text\nELIZA: x\n": "takes plain words",
    "# a_text\n- one: One\n": "takes plain words",
    "# a_text\nOne line.\nAnother line.\n": "a text takes one line",
    "# a_text\n": "has no words",
    "# a_text\ncafé\n": "cannot show",
    "# delete\nWords.\n": "not a C++ keyword",
    "# a_text\nWords.\n# a_text\nMore words.\n": "appears twice",
    "# a\nWords.\n## a\nELIZA: x\n": "appears twice",
    "# a_text\nWords.\n\nELIZA: x\n": "takes plain words",
}
for text, expected in MISTAKES.items():
    script(text)
    try:
        load_scripts(work)
    except DialogError as error:
        assert expected in str(error) and "fixture.md" in str(error), (text, str(error))
    else:
        raise AssertionError(f"accepted {text!r}")
script("## a\nELIZA: x\n", name="Bad-Name")
try:
    load_scripts(work)
except DialogError as error:
    assert "script 'Bad-Name'" in str(error), error
else:
    raise AssertionError("accepted a script name that is no identifier")

shutil.rmtree(work)
print("PASS dialog compiler")
