# NPC face authoring guide

This guide tells agents and artists how to draw the dialog portraits in `faces32.png`. It
collects the project owner's direction for faces, with the measurements that came out of it.
Read [actors16_descriptions.md](actors16_descriptions.md) first: it says what each face must
match in its NPC's sprite.

## Files

- `assets/images/faces32.png`: the portrait sheet, described below.
- `assets/images/faces32.json`: dialog portrait assignments in NPC ID order.
- `assets/images/actors16.png`: the overworld sprites. A face follows its NPC's sprite.
- `assets/images/actors16_descriptions.md`: the sex, hair and head covering of every person
  row. It is the reference a face is drawn from.
- `src/npc_ids.h`: the `NPC_ID` values, in whose order `faces32.json` assigns portraits.

## Status

The generator reads the sheet into `FACE_SPRITES` and `FACE_PRESENT` in `generated/sprites.cpp`,
and `src/dialog_overlay.cpp` draws the face of the NPC that speaks. Each sheet row has four
portraits. Several speakers may share one. To assign a portrait to a speaker,
put its zero-based `[row, pair]` in `faces32.json` at the speaker's NPC ID. A `null` entry,
an all-black pair, or an ID beyond the assignment list uses the plain name panel.

## In the dialog

The face is a tab above the left end of the dialog panel, with the name panel beside it. The
panel is 31 pixels tall with four lines of text, and the text keeps the full width, so long and
multi-page text paginates as before. The frame is drawn at the top of the screen, so all 32 rows
show, and one black row separates it from the panel. While the speaker types, the mouth
alternates between the two columns every five letters, and it is closed whenever the panel waits
for input or eases in or out.

## Sheet format

| Property | Value |
| --- | --- |
| Frame size | 32x32 |
| Columns | Four pairs of 32-pixel columns. The left frame in each pair has the mouth closed and the right frame has it open. |
| Rows | A row's position means nothing: `faces32.json` assigns each portrait. Keep the sheet compact: a new portrait takes the first empty pair, and a row is added only when none is left. |
| Size | 256 pixels wide; 32 for each row |
| Pixels | Opaque black or opaque white only |
| Background | Opaque black everywhere. Never transparent. |

Use `null` for `NPC_NONE` and for any unused NPC IDs between assignments.
Fill any unused slots on the sheet with opaque black.

Rows 0-15 happen to follow the people in the same rows of `actors16.png`. That is not a rule:
put a new portrait in the first free slot, whatever sprite its speaker wears, and never leave an
empty pair between two portraits.

## Dialog assignments

- **Assign dialog portraits by NPC ID.** Two NPCs that share a sprite row can
  have different faces, and a portrait's row need not match its speaker's sprite row.
- **Match the sprite.** The face must agree with the NPC's sprite in sex, hair colour and
  style, and head covering, as written in `actors16_descriptions.md`. Hair hidden by a hood
  stays hidden.
- **Draw an original face. Never scale up the sprite's head.** The face is a complete redraw
  in the style below.
- **When a sprite changes, change the description and the face with it.** A character moved to
  another sprite takes a face that follows the new one.

| NPC ID | Name | Portrait row (pair 0 unless given) | What the face shows |
| --- | --- | --- | --- |
| 1 `NPC_ELIZA` | Eliza | 8 | Female. Long center-parted medium-brown hair, round cheeks and neckline. |
| 2 `NPC_BRAM` | Bram | 7 | Male. Bald crown, black hair at the sides, and a black moustache. |
| 3 `NPC_ALDEN` | Alden | 0 | Male. Short medium-brown hair with a straight fringe, round cheeks and a plain V-neck collar. |
| 8 `NPC_HOODED_FIGURE` | Hooded Figure | 16 | A pointed white hood with a drooping tip. The upper face is in shadow, with two glinting eyes; the nose, mouth, gaunt cheeks and chin are lit. Follows actor sprite row 31. |
| 10 `NPC_MAREN` | Maren | 14 | Female. A polka-dot kerchief with a diagonal fold and side ties. |
| 11 `NPC_CORWIN` | Corwin | 2 | Male. Short white hair and thick dark brows. |
| 12 `NPC_ISOLDE` | Isolde | 12 | Female. Long black hair under a white banded hat. |
| 13 `NPC_FENN` | Fenn | 4 | Male. A short black fringe and an eyepatch. |
| 14 `NPC_ODILE` | Odile | 15 | Female. Long center-parted silver hair, no brows. |
| 15 `NPC_TILDA` | Tilda | 10 | Female. Swept pale-blond hair and thick brows. |
| 16 `NPC_ROOK` | Rook | 6 | Male. Short ruffled curls and a laced tunic. |
| 17 `NPC_WILLA` | Willa | 11 | Female. Long hair with a straight fringe. |
| 18 `NPC_HAMLIN` | Hamlin | 1 | Male. A swept black fringe. |
| 19 `NPC_PETRA` | Petra | 13 | Female. Long uneven dark curls. |
| 21 `NPC_GARRICK` | Garrick | 5 | Male. A white headband, short hatched hair, an oval jaw and a folded collar. |
| 22 `NPC_BRENNA` | Brenna | 9 | Female. Long black hair with bangs and a centre parting. |
| 23 `NPC_TOBIN` | Tobin | 3 | Male. A curved white hood and cowl with a diagonal chest strap. |
| 24 `NPC_HALE` | Hale | 6 (pair 2) | Male. Dense short curls, a wide brow and top laces. |
| 25 `NPC_NESSA` | Nessa | 16 (pair 1) | Female. Long dark curls tied with a white headband. Follows actor sprite row 32. |
| 26 `NPC_JORY` | Jory | 16 (pair 2) | Male. A banded wide-brimmed hat, an angular face and a tied collar. Follows actor sprite row 33. |
| 27 `NPC_OSWIN` | Abbot Oswin | 16 (pair 3) | Male. Monk's hood; high arched brows and a long beard. Follows actor sprite row 36. |
| 28 `NPC_PERRIN` | Brother Perrin | 17 (pair 1) | Male. Monk's hood; a young face with freckles. Follows actor sprite row 34. |
| 29 `NPC_HOLLIS` | Brother Hollis | 17 (pair 3) | Male. Monk's hood; a broad face with wide brows. Follows actor sprite row 35. |
| 30 `NPC_WENDEL` | Brother Wendel | 17 (pair 0) | Male. Monk's hood; a round face with full cheeks. Follows actor sprite row 37. |
| 31 `NPC_COLM` | Brother Colm | 17 (pair 0) | The same face as Wendel's. Follows actor sprite row 34. |
| 32 `NPC_AMBROSE` | Brother Ambrose | 17 (pair 2) | Male. Monk's hood; a drooping moustache and a short, square beard. Follows actor sprite row 36. |
| 33 `NPC_LINUS` | Brother Linus | 17 (pair 1) | The same face as Perrin's. Follows actor sprite row 35. |
| 34 `NPC_BENET` | Brother Benet | 17 (pair 3) | The same face as Hollis's. Follows actor sprite row 37. |
| 35 `NPC_SIMEON` | Brother Simeon | 16 (pair 3) | The same face as Oswin's. Follows actor sprite row 36. |
| 36 `NPC_MATTHIAS` | Brother Matthias | 17 (pair 3) | The same face as Hollis's. Follows actor sprite row 37. |
| 37 `NPC_ODO` | Brother Odo | 17 (pair 1) | The same face as Perrin's. Follows actor sprite row 34. |
| 38 `NPC_GILBERT` | Brother Gilbert | 17 (pair 3) | The same face as Hollis's. Follows actor sprite row 37. |
| 39 `NPC_HUGH` | Brother Hugh | 17 (pair 0) | The same face as Wendel's. Follows actor sprite row 34. |
| 40 `NPC_FABIAN` | Brother Fabian | 17 (pair 1) | The same face as Perrin's. Follows actor sprite row 35. |
| 41 `NPC_ANSELM` | Brother Anselm | 17 (pair 2) | The same face as Ambrose's. Follows actor sprite row 36. |
| 42 `NPC_BEDE` | Brother Bede | 17 (pair 3) | The same face as Hollis's. Follows actor sprite row 35. |
| 43 `NPC_CUTHBERT` | Brother Cuthbert | 18 (pair 1) | Wendel's face with dark bags under the eyes, for the brother who has not slept for a week. His mouth is level like every other face. Follows actor sprite row 42. |
| 44 `NPC_ULF` | Ulf | 6 (pair 3) | Male. Dense short curls and a wide brow, like Rook's and Hale's. Follows actor sprite row 6. |
| 45 `NPC_VOSS` | Voss | 4 (pair 3) | Male. An eyepatch whose strap runs straight across the brow, where Fenn's runs diagonally. Follows actor sprite row 4. |
| 46 `NPC_EDDA` | Edda | 15 (pair 1) | Female. Long silver waves, long cheeks and a folded collar, like Odile's. Follows actor sprite row 15. |
| 56 `NPC_MARIT` | Marit | 9 (pair 1) | Female. Long black hair with straight blunt bangs and a folded collar. Follows actor sprite row 9. |
| 57 `NPC_NIM` | Nim | 1 (pair 3) | Male. A shaggy black fringe and an oval face, unlike Hamlin's. Follows actor sprite row 1. |
| 58 `NPC_ALYS` | Alys | 8 (pair 2) | Female. Long hatched hair tucked behind an ear and a rounded face, unlike Eliza's. Follows actor sprite row 8. |
| 59 `NPC_ORRIN` | Orrin | 7 (pair 3) | Male. Bald, with a drooping moustache and a broad chin. Follows actor sprite row 7. |
| 60 `NPC_MIRRA` | Mirra | 10 (pair 0) | Female. The pale blond girl of Tilda's portrait, who wears sprite row 10. |
| 61 `NPC_DUNN` | Dunn | 1 (pair 0) | Male. Hamlin's black fringe, for a trader who shouts prices. Follows actor sprite row 1. |
| 62 `NPC_PIERS` | Piers | 2 (pair 0) | Male. Corwin's white hair and thick brows, for a ferryman who is old enough to have outlasted the bridge. Follows actor sprite row 2. |
| 63 `NPC_TESSA` | Tessa | 18 (pair 0) | Female. Eliza's face with the long hair cut away at the sides and two braided pigtails that hang from ribbons at the temples. Follows actor sprite row 41. |
| 64 `NPC_JEROME` | Brother Jerome | 17 (pair 3) | The same face as Hollis's. Follows actor sprite row 35. |
| 65 `NPC_WILFRID` | Brother Wilfrid | 17 (pair 1) | The same face as Perrin's. Follows actor sprite row 34. |
| 66 `NPC_MAUD` | Maud | 18 (pair 2) | Female. Nessa's face and long dark curls under a plain steel helmet: a solid dome with a black ridge, and a rim band across the brow. Follows actor sprite row 43. |
| 67 `NPC_GRETA` | Greta | 14 (pair 1) | Female. Long medium-brown hair under a white kerchief with black dots, as on actor sprite row 14, which Maren also wears. A portrait of the sheet that had no speaker. |
| 70 `NPC_AGNES` | Agnes | 15 (pair 3) | Female. Long center-parted silver hair and an angular jaw. Follows actor sprite row 15. |
| 71 `NPC_PETTIFER` | Pettifer | 18 (pair 3) | Male. A tall banded top hat with a wide brim, for the showman. Follows actor sprite row 46. |
| 72 `NPC_BERTRAM` | Sir Bertram | 19 (pair 0) | Male. A very large nose, and a chin held high. Follows actor sprite row 48. |
| 73 `NPC_LINNET` | Linnet | 19 (pair 1) | Female. The same nose. Follows actor sprite row 50. |
| 74 `NPC_BESS` | Bess | 19 (pair 2) | Female. White hair swept up to a round bun, with waves beside her cheeks. Lids and lashes on wide eyes, and thin arched brows. Follows actor sprite row 52. |
| 75 `NPC_OSBERT` | Osbert | 19 (pair 3) | Male. Bald, with large ears, a straight moustache, and a flat mouth. Follows actor sprite row 53. |

The brothers of the abbey wear one habit: a rounded hood with a turned hem around the face and
a cowl over the shoulders. Their faces are fully lit and look kind and good with neutral
expressions: a level mouth, open eyes and soft, gently arched or level brows. They do not smile,
and they have no cheek arcs or eye creases that would read as a grin. None of them uses the
Hooded Figure's hood, shadowed eyes or gaunt cheeks.

## Portrait library

Coordinates start at zero. Pairs 0–3 use frame columns 0–1, 2–3, 4–5, and 6–7 of
[`faces32.png`](faces32.png) respectively. Rows 0-15 were drawn after the same rows of
[`actors16.png`](actors16.png), whose shared traits the
[actor descriptions](actors16_descriptions.md) record.

| Portrait row | Pair 0 | Pair 1 | Pair 2 | Pair 3 |
| --- | --- | --- | --- | --- |
| 0 | Alden | Hatched side sweep, round cheeks | Cropped fringe, angular face, tied collar | Blunt fringe, square face, large ears |
| 1 | Hamlin | Straight black fringe, raised collar | Swept black fringe, cheek crease | Shaggy black fringe, oval face |
| 2 | Corwin | White hair, heavy brows, deep cheek folds | Swept white hair, narrow jaw | Peaked white hair, long face |
| 3 | Curved white hood and cowl, diagonal chest strap | Curled white hood, crossed laces | Left-drooping white hood, diagonal shoulder strap | Rounded white hood with a slanted seam, square jaw, heavy brows, cheek creases |
| 4 | Fenn | Eyepatch and square jaw | Eyepatch and round cheeks | Eyepatch and lined cheeks |
| 5 | Garrick | Broad headband, sleeveless collar | Narrow headband tied on the right, long face | Headband tied on the left, pointed chin |
| 6 | Rook | Short scalloped curls, long face, shoulder strap | Dense short curls, wide brow, top laces | Cropped curls, defined ear folds, cheek creases |
| 7 | Bram | Bald with a wide handlebar moustache and curved collar | Bald with a compact straight moustache and broad sash | Bald with a drooping moustache and broad chin |
| 8 | Eliza | Long center-parted hatched hair, narrow face | Long hatched hair tucked behind an ear, rounded face | Long center-parted waves, square neckline |
| 9 | Long black hair, bangs and a centre parting | Black curtain bangs, angular cheeks | Symmetric black bangs, pointed collar | Asymmetric black bangs, narrow chin |
| 10 | Tilda | Long pale-blond waves, wide jaw | Long pale-blond curls, narrow chin | Long pale-blond side sweep, folded neckline |
| 11 | Willa | Long striped fringe, round cheeks | Long straight fringe, square collar pin, cheek creases | Short fringe over long straight hair, full cheeks |
| 12 | Isolde | Wide floppy hat, long face | Round high-crowned hat, small face | Tilted wide-brimmed hat, angular face |
| 13 | Petra | Long tight waves, square face | Long corkscrew curls, tapered chin | Broad uneven waves, lined cheeks |
| 14 | Maren | Polka-dot kerchief tied on the right, round chin | Snug polka-dot kerchief, cheek creases | Left-tied polka-dot kerchief, long face |
| 15 | Odile | Long silver waves, long cheeks, folded collar | Long symmetric silver waves, round neckline | Long center-parted silver hair, angular jaw |
| 16 | Hooded Figure | Nessa | Jory | Monk: long beard, arched brows |
| 17 | Monk: round face, full cheeks | Monk: young, freckled | Monk: moustache and square beard | Monk: broad face, wide brows |
| 18 | Tessa | Cuthbert: Wendel's face with eye bags | Maud: Nessa's face under a plain helmet | Pettifer: a tall top hat |
| 19 | Sir Bertram: a very large nose | Linnet: the same nose | Bess: a round bun, side waves, and lashes | Osbert: bald, with a straight moustache |

## Art style

The style comes from a 32x32 portrait sheet the project owner supplied as the target. It is
not stored in this repository. Emulate it:

- **Bold, simple linework.** A head-and-shoulders bust fills the frame, and the shoulders run
  off the bottom edge.
- **The edge has three layers.** A white fill (skin or cloth) has a black line around it and a
  thin white line outside the black one. The reference does this on its white shapes, so match
  it: it is what keeps a figure legible against the dark panel. Leave the contour open where
  the shoulders meet the bottom of the frame.
- **Dark masses are black inside a white line.** Hair is black with a thin white line around
  it, and white highlight strokes inside it: a parting, sheen and strand lines.
- **Keep fills clean and patterns deliberate.** Use a few connected strokes for hair
  texture and place kerchief dots at readable intervals. Keep skin and plain cloth
  in solid shapes at 32x32.
- **Shapes are natural, not mechanical.** A hood is a rounded, soft mass whose tip droops and
  curls, with curved fold lines in the cloth and a draped cowl on the shoulders. A straight-edged
  triangle looks like a tin man and is wrong. Hair falls and flares the same way.
- **Shape the crown and temples together.** Round the skull above the ears, with a gradual
  curve into the temples. Give tall hair and hood tips a black margin above them.
- **Show where short hair ends.** Keep it above or behind the ears and expose the cheeks
  below. A cheek contour that turns inward under the ear separates the head from the shoulders.
- **Keep ears compact at eye level.** Draw a short white lobe around a dark inner crease.
  Use rows 2 and 7 in pair 0 as references.
- **Features are small and plain.** Eyes are short dashes with a white catch-light, brows are
  strokes above them, and the nose is a few pixels. Keep the mouth corners level for a neutral
  expression.
- **Put a visible hairline between white hair and white skin.** When hair and face are the same
  colour, a dark line has to separate them or they merge. The row 2 face has an arc across its
  forehead.
- **Draw the chin above the neck.** Carry the black jawline from cheek to cheek and keep the
  skin below it separate in both mouth frames.
- **Judge the face on black.** The panel is black, so black at the edge of a figure is
  invisible. A feature has to show as a white shape, or as black inside a white shape.

## Uniform feature spacing

Characters share one grid for their features. Variation belongs to the character's own marks:
brows, nose length, lashes and wrinkles. It does not belong to where the eyes and mouth sit.

| Feature | Position |
| --- | --- |
| Eyes | Three pixels wide, two tall. Rows 15-16, at columns 11-13 and 18-20. The top-left pixel is white as a catch-light. |
| Brows | Rows 12-13 over the eyes. Row 9's are a thin arc and row 2's are thick. Row 3's are lost in the shadow under the hood. |
| Nose | Ends on row 18 for everyone. |
| Closed mouth | A straight line on row 21, at columns 14-17. |
| Face size | The row 9 face and the row 3 hood opening are both 16 pixels wide and 14 rows tall, from the forehead shadow to the chin. The broader row 2 head is 20 wide, with the same features inside it. |

The face does not shrink to fit its surroundings. The row 3 hood opening was enlarged to match
the row 9 face for this reason.

## Closed and open mouths

Column 1 is what the player sees while an NPC speaks, alternating with column 0.

- **The mouth does not get wider when it opens.** In the reference the opening grows taller.
  The open mouth has the closed mouth's width: four pixels.
- **The opening is three rows tall and rounded at the bottom.** The first two rows are four
  pixels wide and the last is the middle two.
- **The jaw drops.** Every row of the face below the mouth moves down by two rows, so the chin,
  the jaw line and the lower part of a hood opening all move with it. The face and the hood
  opening get two rows taller.
- **The shoulders stay put.** Only the head's jaw moves, over the neck and collar. The shoulder
  lines on each side of the jaw are the same pixels in both frames, or the shoulders dip as the
  character talks. The content test compares them in every pair of the sheet: columns 0-6 and
  25-31 from row 27 down, and columns 7 and 24 from row 28 down.
- **Nothing above the mouth changes** between the two columns: the eyes, brows, hair and the
  top of the hood stay put.

On the grid above: the closed mouth is row 21. The open mouth fills rows 21 and 22 at columns
14-17 and row 23 at columns 15-16.

## Making a face

1. Draw the bust's shapes: white skin and cloth, black hair and shadow.
2. Draw the features on the shared grid, then the character's own marks.
3. Add the black outline around every white shape, then the thin white line outside the black
   one. Hair and other black masses take just the white line.
4. Make the open frame from the closed one: shift the rows below the mouth down by two, then
   replace the mouth with the open shape and restore the closed frame's shoulders.
5. Fill every pixel that is not part of the figure with opaque black.

## Checks

- The sheet uses 32x32 frames in complete closed/open column pairs with only opaque
  black and white.
- The first assignment in `faces32.json` is `null` for `NPC_NONE`.
- In every face the eyes, nose and mouth are on the shared grid, and the closed and open mouths
  have the same width.
- Compare the closed and open frames: only the mouth and the rows below it should differ, by the
  two-row jaw drop, and the shoulders should not move.
- View the sheet on black at true size, and again enlarged. The face must read at true size.
- The face still agrees with `actors16_descriptions.md`.
- `docs/tiled_pipeline.md` describes the sheet. Keep its "NPC faces" note in step with this
  guide.
