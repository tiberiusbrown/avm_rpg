# actors16 people: physical descriptions

Rows 0-15, 32-37, 41-43, and 46-51 of `actors16.png` are the people. This file describes each row so that
per-NPC face portraits (`dialog_show(NPC_ID, ...)`) can match the sprite in
sex, hair colour and style, and head covering. Rows 16-31, 44 (manticore), and 45
(gargoyle) are creatures and are not covered here, except row 31, the hooded figure,
who has a portrait.
The battle sprites on rows 38, 39, and 40 are the dragon, stone giant, and King Slime.
Each row has idle and two moving frames for north, east, south, and west, in that order.
The dragon's 2×2 battle unit uses `bosses32.png` in place of the small row. Frames
0 and 1 face west and east with raised wings. Frames 2 and 3 show the northbound
stone giant from behind. Frames 4 and 5 face west and east with folded wings.
All four dragon poses have an opaque black outline against the ritual circle.
The two 16×16 flame frames in `breath16.png` alternate along the burning row.

## How to read this

The sheet is 1-bit, so colour is never stored. Hair colours below are readings of
tone, using this ramp (darkest to lightest):

| Sprite tone | Read as |
| --- | --- |
| Solid black, a few white glints | black |
| Dense checker | dark brown |
| Diagonal hatching | medium brown |
| Mostly white with a few dark specks | blond to white |
| Mostly white with sparse diagonal strokes | silver-gray |

The world is mostly black, so black at the edge of a sprite is invisible and only
the white shapes read. Black inside a white shape (eyes, a hat band, a parting)
does show. Each white shape keeps a black border so the sprite stays legible over
busy tiles such as grass.

Frame coordinates use y = 0 at the top of the 16 px frame; "S frame" is the
south-facing idle frame (column 6).

## Shared anatomy

- **Head:** a round 12 x 10 px silhouette in every row's south frame. Hair, bands
  and brows are drawn inside it. Exceptions are the pointed hood (row 3) and the
  hat brim (row 12), which change the outline. Long hair extends past the head in
  the north and side frames.
- **Face:** two vertical dark eyes, one pixel wide and two tall. No nose is drawn.
  Rows 4 and 7 add an eyepatch and a moustache, and row 11 is the only one with a
  mouth. Small outlined ears sit at eye height on each side, except under the
  hood and the hat.
- **Skin:** plain white in every row. No skin-tone variation is encoded.
- **Age and expression:** not encoded. Every face is neutral except row 11, which
  smiles.
- **Two body templates.** Rows 0-7 have **short hair** and a **short belted tunic**
  with the legs visible below. Rows 8-15 have **long hair** and a **dress** with a
  flared hem. Long hair falls past the shoulders to about mid-back, and it is
  visible from the back and side as texture that continues below the head.
  These two templates are what make rows 0-7 read as male and rows 8-15 as female.
- **Head coverings:** row 3 a white pointed hood, rows 5 and 32 a white headband, rows 12
  and 33 a wide-brimmed hat and row 14 a polka-dot kerchief. Row 7 is bald.
- **Profiles:** west frames mirror east frames exactly, so an asymmetric feature
  such as the eyepatch on row 4 appears on the near eye in both profiles.

## Summary

| Row | Sex | Hair | Head covering | Distinguishing detail | Used by |
| --- | --- | --- | --- | --- | --- |
| 0 | male | medium brown, short, fringe | none | none | player (`NPC_ALDEN`) |
| 1 | male | black, short, heavy fringe | none | none | Hamlin (`NPC_HAMLIN`) |
| 2 | male | white, short | none | thick dark brows | Corwin (`NPC_CORWIN`), Piers (`NPC_PIERS`), Pettifer (`NPC_PETTIFER`) without his hat |
| 3 | male | hidden by the hood | white pointed hood | strap or lacing marks | Tobin (`NPC_TOBIN`) |
| 4 | male | black, short, heavy fringe | none | black eyepatch with strap; pin at the collar | Fenn (`NPC_FENN`), Voss (`NPC_VOSS`) |
| 5 | male | medium brown, short | white headband | none | Garrick (`NPC_GARRICK`) |
| 6 | male | dark brown, short, ruffled | none | strap or lacing marks | Rook (`NPC_ROOK`), Hale (`NPC_HALE`), Ulf (`NPC_ULF`) |
| 7 | male | bald; black hair ring at the back | none | black moustache; wide dark sash | Bram (`NPC_BRAM`) |
| 8 | female | medium brown, long, centre parting | none | none | Eliza (`NPC_ELIZA`) |
| 9 | female | black, long, centre parting | none | none | Brenna (`NPC_BRENNA`) |
| 10 | female | pale blond, long (assigned) | none | thick dark brows | Tilda (`NPC_TILDA`) |
| 11 | female | medium brown, long, straight strands | none | smile; collar and hip marks | Willa (`NPC_WILLA`) |
| 12 | female | black, long | wide-brimmed hat | none | Isolde (`NPC_ISOLDE`) |
| 13 | female | dark brown, long, ruffled | none | collar and hip marks | Petra (`NPC_PETRA`) |
| 14 | female | medium brown, long | polka-dot kerchief | dark waist sash | Maren (`NPC_MAREN`), Greta (`NPC_GRETA`) |
| 15 | female | silver-gray, long, centre parting | none | no brows | Odile (`NPC_ODILE`), Edda (`NPC_EDDA`), Agnes (`NPC_AGNES`) |
| 32 | female | dark brown, long, ruffled | white headband | none | Nessa (`NPC_NESSA`) |
| 33 | male | medium brown, short | wide-brimmed hat | satchel strap | Jory (`NPC_JORY`) |
| 34 | male | hidden by the hood | white pointed hood | rope belt with a hanging end | Perrin, Colm, Odo, Hugh, Wilfrid |
| 35 | male | hidden by the hood | white pointed hood | scapular seams down the robe | Hollis, Linus, Fabian, Bede, Jerome |
| 36 | male | white beard; the rest hidden | white pointed hood | long beard and moustache | Oswin, Ambrose, Simeon, Anselm |
| 37 | male | hidden by the hood | white pointed hood | mantle over the shoulders | Wendel, Benet, Matthias, Gilbert |
| 41 | female | medium brown, long, centre parting, two braided pigtails | none | pigtails beside the head | Tessa (`NPC_TESSA`) |
| 42 | male | hidden by the hood | white pointed hood | mantle over the shoulders, a black diagonal strap and bag marks | Cuthbert (`NPC_CUTHBERT`) |
| 43 | female | dark brown, long, ruffled, below the helmet | plain white helmet over a dark brow line | long hair and a dress, as on row 32 | Maud (`NPC_MAUD`) |
| 46 | male | white, short, below the hat | tall white top hat with a wide brim | none | Pettifer (`NPC_PETTIFER`) in cutscenes and in battle |
| 47 | female | long, below the hat | the same top hat | none | Rosalind, in the cutscene of the old act |
| 48 | male | none, below the helmet of hair | none | none, a very big nose | Sir Bertram (`NPC_BERTRAM`), in his seamed coat |
| 49 | male | as row 48 | none | as row 48 | Sir Bertram in his shirt, after the Beast |
| 50 | female | short, tied back | none | none, the same nose | Linnet (`NPC_LINNET`) |
| 51 | female | hidden | gray hood | none, the same nose | Linnet in cutscenes, before anyone knows her |
| 52 | female | white, in a bun on top | none | a basket in front of her | Bess (`NPC_BESS`) |
| 53 | male | none | none | none, a straight moustache | Osbert (`NPC_OSBERT`) |
| 54 | male | hidden | white hood, black inside | cloak, two white eyes | Osbert in the Burglar's Cloak, in cutscenes and in battle, and Alden in it for a moment |
| 55 | female | hidden | none | a black shape with a white rim | Bess by night, in the scene of the visit |

## Rows

### Row 0: the traveler

Used by the player and Alden's (`NPC_ALDEN`) party slot.

- **Sex:** male.
- **Hair:** medium brown, cropped close around the head, with a straight-cut fringe
  across the forehead.
- **Head covering:** none.
- **Clothing:** plain white tunic, dark belt, dark outline. No markings.
- **Basis:** hatched hair on top and back; solid dark fringe line on pixel row 4
  of the S frame.

### Row 1: black short hair

Used by Hamlin (`NPC_HAMLIN`).

- **Sex:** male.
- **Hair:** black, short, falling over the forehead in a heavy fringe, with a small
  tip at the centre. The back of the head is solid black with two white glints.
- **Head covering:** none.
- **Clothing:** plain tunic and belt.
- **Basis:** S frame rows 1-4 solid black with white glints.

### Row 2: white short hair

Used by Corwin (`NPC_CORWIN`) and Piers (`NPC_PIERS`).

- **Sex:** male.
- **Hair:** white (reads as white or silver), short and smooth with two dark specks.
- **Head covering:** none. The dome is smooth with no brim or hood edge, so it
  reads as hair and not a cap.
- **Face:** thick dark eyebrows, drawn as a broken bar on pixel row 4.
- **Clothing:** plain tunic and belt.
- **Basis:** white head on rows 1-3 of the S frame; dark bar on row 4.

### Row 3: hooded ranger

Used by Tobin (`NPC_TOBIN`).

- **Sex:** male.
- **Hair:** hidden. The hood covers the whole head, so no hair colour is shown.
- **Head covering:** a white hood with a pointed top. From behind it has a centre
  seam. From the front a dark band runs across the brow and the face sits in a
  framed opening. In profile the hood is a cone over the head that overhangs the
  brow, with a dark rim between the cloth and the face and the cloth continuing
  behind the cheek.
- **Clothing:** tunic and belt, with a dark mark at the collar and another at the
  hem, the same from front and back. They read as a strap or tunic lacing.
- **Basis:** S frame rows 0-4 form the pointed hood; N frame has a vertical seam
  on pixel column 7; E frame rows 0-4 form the cone, row 5 is the shadow under it,
  and a rim runs down pixel column 8.

### Row 4: eyepatch

Used by Fenn (`NPC_FENN`) and Voss (`NPC_VOSS`).

- **Sex:** male.
- **Hair:** black, short, heavy fringe, drawn as in row 1.
- **Head covering:** none.
- **Face:** a black eyepatch over the character's right eye (the viewer's left in
  the S frame), with a strap running diagonally up across the forehead to the hair.
- **Clothing:** plain tunic and belt, plus one dark mark at the collar centre. It
  reads as a pin, button or pendant on the front only.
- **Basis:** patch is a 2 x 2 block at pixels (5-6, 7-8) of the S frame; strap
  steps up from it to the fringe.

### Row 5: headband

Used by Garrick (`NPC_GARRICK`).

- **Sex:** male.
- **Hair:** medium brown, short; hatched on the crown and at the back.
- **Head covering:** a white headband around the head at forehead height, with a
  dark lower edge. It is visible from every direction.
- **Clothing:** plain tunic and belt.
- **Basis:** white band on pixel row 3 and dark edge on row 4, with hatching above
  and below it in the N frame.

### Row 6: dark brown ruffled hair

Used by Rook (`NPC_ROOK`), Hale (`NPC_HALE`) and Ulf (`NPC_ULF`).

- **Sex:** male.
- **Hair:** dark brown, short, with a dense ruffled or slightly curly texture and a
  dark band across the brow.
- **Head covering:** none.
- **Clothing:** tunic and belt, with the same collar and hem marks as row 3.
- **Basis:** checker texture over the whole head; dark inset band on row 4.

### Row 7: bald with a moustache

Used by Bram (`NPC_BRAM`).

- **Sex:** male.
- **Hair:** none on top; the crown is a smooth white dome. A ring of black hair
  circles the back of the head at ear level, visible from behind and the sides.
- **Head covering:** none.
- **Face:** a black moustache bar under the eyes.
- **Clothing:** tunic with a double-thickness dark sash at the waist, noticeably
  heavier than the single belt on the other rows.
- **Basis:** white dome on rows 1-4 of the S frame; black band on rows 5-7 of the
  N frame; moustache on row 8.

### Row 8: brown, long, plain dress

Used by Eliza (`NPC_ELIZA`).

- **Sex:** female.
- **Hair:** medium brown, long, falling past the shoulders to mid-back, with a
  fringe split by a centre parting.
- **Head covering:** none.
- **Clothing:** plain white dress with a flared hem. No markings.
- **Basis:** hatched hair continuing below the head in the N and side frames; white
  parting pixel in the fringe line.

### Row 9: black, long, plain dress

Used by Brenna (`NPC_BRENNA`).

- **Sex:** female.
- **Hair:** black, long to mid-back, with bangs and a centre parting.
- **Head covering:** none.
- **Clothing:** plain dress with a flared hem.
- **Basis:** solid black crown and hair continuing below the head.

### Row 10: pale blond, long

Used by Tilda (`NPC_TILDA`).

- **Sex:** female.
- **Hair:** pale blond or white, long to mid-back and smooth, with a few dark
  specks. **Assigned** blond; the sprite is only white with specks.
- **Head covering:** none (same smooth-dome reading as row 2).
- **Face:** thick dark eyebrows.
- **Clothing:** plain dress with a flared hem.
- **Basis:** white head with dark bar on pixel row 4 of the S frame.

### Row 11: brown, long, straight strands

Used by Willa (`NPC_WILLA`).

- **Sex:** female.
- **Hair:** medium brown, long, with a straight fringe and no parting. It is drawn
  as vertical strands where row 8 has diagonal hatching.
- **Head covering:** none.
- **Face:** a small smile, two dark pixels under the face. It is the only row with
  a mouth.
- **Clothing:** dress with a flared hem, with one dark mark at the collar and one at
  the hip. They read as a pin and a pouch or pocket.
- **Basis:** vertical stripes on the crown and back of the head; smile at pixels
  (7-8, 9) of the S frame.

### Row 12: black, long, wide-brimmed hat

Used by Isolde (`NPC_ISOLDE`).

- **Sex:** female.
- **Hair:** black, long to mid-back. It is covered on top; the long hair shows below
  the brim from behind and the sides.
- **Head covering:** a wide-brimmed hat. The crown is a white dome with a black band
  at its base, and a white brim flares out past the head on both sides. The brim
  hides the forehead, and the eyes show just below it.
- **Clothing:** plain dress with a flared hem.
- **Basis:** crown on pixel rows 0-3, band on row 4, brim on row 5.

### Row 13: dark brown ruffled, long

Used by Petra (`NPC_PETRA`).

- **Sex:** female.
- **Hair:** dark brown, long, with the same ruffled or slightly curly texture as
  row 6.
- **Head covering:** none.
- **Clothing:** dress with a flared hem, with the collar and hip marks as row 11.
- **Basis:** checker texture over the whole head, continuing below it.

### Row 14: brown, long, kerchief

Used by Maren (`NPC_MAREN`) and Greta (`NPC_GRETA`).

- **Sex:** female.
- **Hair:** medium brown, long. It is covered on top; the hatched hair shows below
  the kerchief from behind and the sides.
- **Head covering:** a white kerchief with scattered black dots, tied with a black
  band across the forehead. It reads the same from every direction.
- **Clothing:** dress with a dark sash at the waist, above where the skirt flares.
- **Basis:** dotted white on pixel rows 1-3, black band on row 4; the sash is one
  extra dark row on the body.

### Row 15: silver-gray, long, parted

Used by Odile (`NPC_ODILE`) and Edda (`NPC_EDDA`).

- **Sex:** female.
- **Hair:** silver-gray (white with a few sparse dark diagonal strokes), long to
  mid-back, parted down the centre by a dark line over the crown.
- **Head covering:** none.
- **Face:** no eyebrows. A short dark hairline, two pixels, crops in from each side
  of the forehead and leaves the centre open.
- **Clothing:** plain dress with a flared hem.
- **Basis:** parting on pixel column 7; hairline stubs on row 4 of the S frame at
  columns 4-5 and 10-11.

### Row 31: hooded figure

Used by the Hooded Figure (`NPC_HOODED_FIGURE`) in the opening cutscene.

- **Sex:** male.
- **Hair:** hidden by the hood.
- **Head covering:** a white pointed hood around a black opening.
- **Face:** lost in the shadow of the hood, with two white eyes.
- **Clothing:** a long white robe with a dark mark on the chest.
- **Basis:** S frame rows 0-3 form the pointed hood, rows 3-7 the black opening with two
  white pixels for eyes, and the rows below the robe.

### Row 32: dark brown, long, headband

Used by Nessa (`NPC_NESSA`).

- **Sex:** female.
- **Hair:** dark brown, long and ruffled, drawn as in row 13.
- **Head covering:** a white headband at forehead height with a dark lower edge, as on
  row 5, over the long hair.
- **Clothing:** the dress of row 13.
- **Basis:** row 13 with a white band on pixel row 3 and a dark edge on row 4.

### Row 33: explorer's hat

Used by Jory (`NPC_JORY`).

- **Sex:** male.
- **Hair:** medium brown, short; mostly hidden under the hat.
- **Head covering:** a wide-brimmed hat, drawn as on row 12.
- **Clothing:** the short belted tunic of row 0, with a satchel strap across the chest and
  back.
- **Basis:** the hat and brim of row 12 over the body of row 0.

### Rows 34-37: monks of the abbey

Used by the brothers of the abbey (`NPC_OSWIN`, `NPC_PERRIN`, `NPC_HOLLIS`, `NPC_WENDEL`,
`NPC_COLM`, `NPC_AMBROSE`, `NPC_LINUS` and `NPC_BENET`).

- **Sex:** male.
- **Hair:** hidden by the hood.
- **Head covering:** the white pointed hood of row 31.
- **Face:** lit, under a dark shadow at the top of the hood, with two dark eyes. Never the
  black opening and white eyes of row 31.
- **Clothing:** the long white robe of row 31, without its chest mark.
- **Basis:** row 31 with a wider hood opening that holds a face. Row 34 adds a rope belt,
  row 35 two seams of a scapular, row 36 an elder's moustache and long beard with narrowed
  eyes, and row 37 the edge of a mantle across the shoulders and a banded hem. Seen from
  behind, all four show the hood's rounded lower edge across the shoulders. The walking
  poses sink one pixel, as row 31's do.

### Row 41: brown, long, braided pigtails

Used by Tessa (`NPC_TESSA`).

- **Sex:** female.
- **Hair:** medium brown, long, with a centre parting as on row 8, and two short braided
  pigtails that hang beside the head.
- **Head covering:** none.
- **Clothing:** the plain dress of row 8.
- **Basis:** row 8 with a zigzag braid of white pixels outlined in black on each side of the
  head on pixel rows 3-7 of the front and back frames (one pixel lower in the walking poses).
  The side frames are row 8's.

### Row 42: the infirmarian's hood

Used by Cuthbert (`NPC_CUTHBERT`).

- **Sex:** male.
- **Hair:** hidden by the hood.
- **Head covering:** the white pointed hood of row 37.
- **Clothing:** row 37's robe and mantle, with a black diagonal strap across the chest and black
  marks lower down for the bag of willow bark and bandages that he carries.
- **Basis:** row 37 with the strap and the bag marks drawn over it, five to nine pixels on each
  frame.

### Row 43: the gatehouse guard's helmet

Used by Maud (`NPC_MAUD`).

- **Sex:** female. The long hair and the dress are the female body template, so the helmet does
  not make her read as one of the men of rows 0-7.
- **Hair:** dark brown, long and ruffled, as on row 32. It shows below the helmet at the sides and
  falls past the shoulders from the back and side.
- **Head covering:** a plain white helmet, solid from the top of the head to the brow, over the
  dark brow line that row 32's headband leaves.
- **Clothing:** the dress of row 32.
- **Basis:** row 32 with its hair and headband above pixel row 4 replaced by a solid white dome on
  pixel rows 1-3 of every frame.

### Row 46: the showman's top hat

Used by Pettifer (`NPC_PETTIFER`) in cutscenes and in battle, while he has the hat.

- **Sex:** male.
- **Hair:** white and short, as on row 2, below the hat.
- **Head covering:** a tall, plain white top hat whose brim is as wide as the frame allows.
- **Clothing:** row 2's.
- **Basis:** row 2 with the hat in place of the top of the head. In his cell, he is row 2.

### Row 47: Rosalind in the hat

Used by the assistant in the cutscene of the old act (`CUTSCENE_ROSE_ACT`). She has no NPC identity
and does not speak.

- **Sex:** female.
- **Hair:** long, below the hat.
- **Head covering:** the top hat of row 46.
- **Clothing:** row 15's dress, because she is Agnes, thirty years younger.
- **Basis:** row 15 with the hat of row 46.

### Rows 48 and 49: Sir Bertram

Used by Sir Bertram (`NPC_BERTRAM`), on the boards and at the inn.

- **Sex:** male.
- **Nose:** the largest in the game. It sticks out past the face in profile.
- **Clothing:** on row 48, a coat with seams all over it, and four long ones across the back. On row 49,
  a plain shirt.

### Rows 50 and 51: Linnet

Used by Linnet (`NPC_LINNET`), Sir Bertram's sister.

- **Sex:** female.
- **Nose:** her brother's.
- **Head covering:** none on row 50. On row 51, a gray hood that hides the hair and shades the face.

### Rows 52 and 55: Bess

Used by Bess (`NPC_BESS`), and by `CUTSCENE_BURGLAR_VISIT` before anyone knows her.

- **Sex:** female.
- **Hair:** white, parted in the middle, in a bun that stands up from the head in every direction.
- **Face:** the plain front face of the other women, with two dark eyes.
- **Clothing:** a plain white dress. She carries a wicker basket in front of her with both hands. From
  the front it is as wide as she is, from the side it sticks out ahead, and from behind it is hidden.
- **Row 55** has a bun and a basket too, all in black with a white rim, so that somebody who has met her
  can guess.

### Rows 53 and 54: Osbert

Used by Osbert (`NPC_OSBERT`), and by `ENEMY_OSBERT` in his cloak.

- **Sex:** male.
- **Hair:** none, with a straight moustache.
- **Clothing:** on row 53, a wide white coat. On row 54, the cloak: a white hood with nothing in it but two
  eyes.
