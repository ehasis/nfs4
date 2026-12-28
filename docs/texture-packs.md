# High-resolution texture packs

The built-in video driver can draw your images in the place of the game's textures. This guide goes from the game's textures to a
finished pack. It is written for a person and for an AI agent working alone: every step has a command and a way to
know that it worked.

What comes out of the game stays private: the original textures, and images made from them, are derived from the game's art. Keep
them out of this repository and do not publish them. The work folder used here, `build/textures`, is not in git.

- [1. Using a pack](#1-using-a-pack)
- [2. The whole procedure](#2-the-whole-procedure)
- [3. Knowing the textures](#3-knowing-the-textures)
- [4. The recipe: choosing how each image is made](#4-the-recipe-choosing-how-each-image-is-made)
- [5. Which method for which texture](#5-which-method-for-which-texture)
- [6. Rules an image must follow](#6-rules-an-image-must-follow)
- [7. Checking and looking](#7-checking-and-looking)
- [8. When it is done](#8-when-it-is-done)
- [9. What goes wrong](#9-what-goes-wrong)
- [10. The format of a pack](#10-the-format-of-a-pack)

## 1. Using a pack

Make a folder for the packs, `TexturePacks` in the game folder for instance, and tell it in `nfs4.ini`:

```ini
[SDL]
TexturePacks=TexturePacks
```

Each folder in it is a pack, and all of them are used. They load in alphabetical order (capital letters do not count) and **the
last one with a texture wins**, as in the `.d` folders of Linux. A number in front of the name gives the order:

```
TexturePacks/
    10_tracks_hd/
    50_uk_hd/           over 10_tracks_hd
    90_cars_hd/         over the two
```

Inside, a pack may have its images in folders, as in the game's `Data`:

```
90_cars_hd/
    Cars/FF50/body.e3d577d4d2e57b7f.png
    Cars/FF50/dash.62f0af9e9a792c29.png
    Cars/TRAFFIC/BUS/body.<hash>.png
    Tracks/UK/<hash>.png
    Tracks/Shared/<hash>.png        in more than one track
```

To turn a pack off, take it out of there or put a point in front of its name (`.90_cars_hd`). The same goes for a folder in it:
`Cars/.FF50` turns that car off. In the game, **Alt+T** switches between the packs and the
original textures, and **Alt+R** reads `nfs4.ini` and the packs again, so an image can be edited with the game open. When
the game started with no pack, the first one shows from the next screen or race on.

| Key of `[SDL]` | Meaning |
|---|---|
| `TexturePacks` | the folder of the packs; a relative path starts at the game folder. It may also be the folder of a single pack. Empty or `none`: no packs, and the picture is exactly the usual one |
| `TextureCacheMB` | memory of the video card for the images (default 1024). Beyond it, the ones not drawn for the longest time go |
| `TextureDump` | a folder: write the game's textures there while playing |
| `TextureDumpTag` | the name of that session (default: date and time) |

Images are read in the background: in the first moments of a race the original may show until its image arrives. The
log (`nfs4_sdl.log`) says how many images each pack has, why an image was refused, how long they took and the memory they use.

`SDL3THRASH_<KEY>` in the environment does the same as each key (`SDL3THRASH_TEXTURE_PACKS`, `SDL3THRASH_TEXTURE_CACHE_MB`, `SDL3THRASH_TEXTURE_DUMP`,
`SDL3THRASH_TEXTURE_DUMP_TAG`). `SDL3THRASH_TEXTURE_WAIT=1` waits for each image before drawing, so two runs give the same frames.

## 2. The whole procedure

Requirements: the headless build (`HEADLESS=1 FAST=1 bash tools/build.sh`), `game_dir` in `local.cfg` and Python 3. No
Python package is needed. The commands run from the root of the repository. They never open a window and never write in
the game folder.

```bash
# 1. the textures of a track, by day and by night (about 20 s)
python -I tools/texpack.py extract --track Uk --variant "" --variant night

# 2. what is there: a table, and a picture to look at
python -I tools/texpack.py list --limit 40
python -I tools/texpack.py sheet --limit 72 --out build/textures/sheet.png

# 3. a first recipe that needs no other program: everything enlarged 4 times
cat > build/textures/recipe.ini <<'EOF'
[pack]
name = uk_hd
scale = 4

[all]
match = area>=1
method = copy
EOF

# 4. make the images, check them, write build/textures/packs/uk_hd
python -I tools/texpack.py build

# 5. the same frames without and with the pack, side by side: build/textures/compare/both-<tick>.png
python -I tools/texpack.py compare --tick 700 --tick 1500 -- --track Uk --camera chase
```

Do this once with `copy` before anything else: it proves the path from end to end. Then replace `copy` by better methods,
group by group (section 4), run steps 4 and 5 again, look at the pictures, and repeat. `build` makes again only what changed.

To install the pack, copy `build/textures/packs/<name>` to `<game folder>/TexturePacks/<NN>_<name>`, with the number of its
place in the order. A game older than the folders in a pack (spec A17) shows none of its images: update it too.
**An agent asks the person before writing in the game folder.** To see it without installing:

```bash
SDL3THRASH_TEXTURE_PACKS="$PWD/build/textures/packs/uk_hd" \
    python -I tools/headless_run.py --sdl -- --race --track Uk        # opens the game: ask first
```

## 3. Knowing the textures

A texture has no name in the driver. Its identity is its **hash**, computed from the size and the pixels: the same picture has the
same hash in every race and on every computer. The dump writes `dump/original/<hash>.png`, and `textures.json` tells, for each:

| Field | Meaning |
|---|---|
| `w`, `h` | size in texels, up to 256 |
| `alpha` | `opaque`; `cutout`: each texel is there or not (trees, fences); `blend`: translucent (smoke, glass, clouds) |
| `paint` | the image of a car before its paint (section 6) |
| `scene`, `flat` | drawn in the 3D world; drawn over it (HUD, map, sky, flares) |
| `repeat_u`, `repeat_v` | the game repeats it horizontally, vertically |
| `tile_u`, `tile_v` | the opposite edges meet: repeated, or alike in the original. The new image must keep them alike |
| `area` | pixels drawn with it, over all the races: how much it matters |
| `tags` | the races where it was: `Uk`, `Uk-night` |
| `places` | its folders in `Data` and its name there: `Cars/FF50`, `dash`; `Tracks/UK`. `build` makes the folders of the pack from them |
| `tile`, `animated` | pieces of the images of menus and loading screens, and movies: not for packs, always left out |

`list` and `sheet` take tests, all of which must hold: `list scene=yes alpha=cutout w>=64 tag=Uk*`. The keys are the ones above
and `hash`, and `manual` (yes when there is an image in `manual/`); `=` and `!=` accept `*`; `>=` and `<=` go with `w`, `h` and `area`; yes or no for the others. `--unseen` includes
the textures loaded and never drawn, and `--json` prints everything.

**Look at the pictures.** The hash says nothing about what a texture shows. `sheet` puts many in one picture with the hash
under each (transparent places are purple), and `dump/original/<hash>.png` is the texture itself.

More material:

- `--track` and `--variant` repeat; a variant is `night`, `weather`, `night+weather`, `mirror` or `reverse`. Night and rain
  use other textures for the sky and some of the scenery: 29 of about 550 in Uk at night.
- `--car NAME` puts that car in every place of the grid. `nfs4_sdl --list` names tracks and cars.
- `--camera incar` extracts the instruments of the car of the race.
- **All the cars at once:** `python -I tools/texpack.py --work build/textures-cars cars` takes the pictures from the files of the
  cars, in a few seconds, without running the game and only reading its folder. The tag says what each one is: `file-P911`,
  `file-P911-dash` (instruments), `file-P911-upgrade2` (career), `file-PBMW-fran` (police of a country), `file-TRAFFIC-BUS`. It
  also makes the forms the game derives from a picture, which have hashes of their own:
  - `-plain`: a police car driven by the game. It is not painted, so its alpha is plain transparency; the traffic has only this form;
  - `-driver1` to `-driver8`: the cars of the opponents, with the clothes of the driver in one of eight colors. Everything
    else is the same picture, so make one image and change only those texels.
- Sessions add up: extract another track into the same work folder, or use `--work build/textures-cars` for another one.
- To collect while playing, set `TextureDump` to `<work>/dump` and run `texpack.py index` afterwards. Such a session does not know
  its track: what is only there goes to the folder `Shared` of the pack. `extract` of the same track, or `cars`, tells the place.

## 4. The recipe: choosing how each image is made

`recipe.ini` in the work folder has the pack, the methods and the groups. A `;` after a blank starts a comment.

```ini
[pack]
name = uk_hd
scale = 4                   ; times the original; a group can have its own
max = 2048                  ; no image larger than this (at most 4096)
;dds = ...                  ; optional: turn the PNGs into DDS (below)

[method.photo]              ; any program that takes an image and leaves a larger one
type = command
run = C:/tools/realesrgan/realesrgan-ncnn-vulkan.exe -i {indir} -o {outdir} -s 4 -n realesrgan-x4plus

[method.lanczos]
type = command
run = magick {in} -filter Lanczos -resize 400% {out}
jobs = 4                    ; several at the same time

[method.vector]             ; drawings in svg/<hash>.svg
type = svg
run = C:/tools/resvg.exe -w {w} -h {h} {in} {out}

[signs]                     ; the first group that takes a texture has it: the special ones come first
hash = 0123456789abcdef, 0123456789abcdee
method = vector

[repainted]
hash = 0123456789abcded
method = manual             ; manual/<hash>.png or .dds, made by whatever you like
keep_alpha = no

[smoke]
match = scene=yes alpha=blend paint=no
method = copy

[world]
match = scene=yes
method = photo
lodbias = -0.5

[same]                      ; these use the image of the first one
0123456789abcdef = 0123456789abcdea
```

The programs above are examples: use what you have, and see its own help for the options.

**The methods**

| Method | The image comes from | Alpha |
|---|---|---|
| a `command` | the program: it gets a PNG and leaves a larger PNG | made by `texpack.py` from the original |
| a `svg` | `svg/<hash>.svg`, turned into a PNG by the program | the drawing's; `keep_alpha = no`: the original's |
| `manual` | `manual/<hash>.png` or `.dds`: an editor, an image model, an agent, a photo | the image's; `keep_alpha = no`: the original's |
| `copy` | the original, enlarged smoothly | from the original |
| `skip` | nothing: the texture stays the original | |

- **Places in `run`:** `{in}` and `{out}` for one image, or `{indir}` and `{outdir}` for a folder at a time (faster: a model is
  loaded once), `{scale}`, and for drawings `{w}` and `{h}`. There is no shell: quote a path with blanks, and write `/` in
  paths, on Windows too.
- **What a command receives:** the colors only, opaque, with the transparent places filled from their neighbors and a border of
  16 texels (`pad`) around it, which comes from the other side where the edges meet. The border is cut off afterwards and the
  original alpha is put back, enlarged. That is why upscalers may be used that know nothing of alpha or of repetition. If
  the program enlarges more than asked, the result is reduced.
- **`match_color`:** the colors go back to those of the original, by large areas: upscalers and models make images darker or
  shift them. `yes` for a command, `no` for the others unless the group says it; use it with the images of a model.
- **`resize = yes`:** only for `manual`, whose images otherwise stay as they are: takes them to the size of `scale`, so a pack has
  them all alike (`scale = 4`: 1024x1024 for a car). The files in `manual/` do not change. In the paint of a car each texel
  keeps a whole class of color, never a mixture. `build` warns when the images of a group have several sizes.
- **Keys of a group:** `match` or `hash`, `method`, `scale`, `pad`, `keep_alpha`, `match_color`, `resize`, and the settings that go to the
  pack: `alpha`, `filter`, `lodbias`, `color` (section 10).
- **`dds`:** a program that turns `{in}` into `{out}` or leaves `<hash>.dds` in `{outdir}`, for example
  `texconv -f BC7_UNORM -y -l -o {outdir} {in}`. BC7 takes a quarter of the memory of a PNG and loads faster; use it for packs
  with many images of 1024 or more. The images of cars stay PNG.

## 5. Which method for which texture

There is no best method for all of them. Make the same few textures with two or three methods (a recipe and a pack name for
each, `build --recipe other.ini`), compare them in the game and keep the best for each kind.

| Texture | What matters | A good start |
|---|---|---|
| asphalt, grass, earth, walls | it repeats: no seam, no bright spot that shows as a pattern; same average color | a photographic upscaler; an image model with a prompt for a seamless texture |
| trees, bushes | the outline and the leaves; the alpha of the original is only 64 or 128 texels wide | a photographic upscaler; painted by hand or by a model with its own alpha (`manual`) |
| fences, railings, poles | straight, thin lines | a drawing, with its own alpha |
| signs, plates, letters | the text must stay readable and be the same words. Upscalers invent letters | a drawing (`svg`), or `manual` |
| sky, clouds, hills far away | no noise, no bands; the hills continue from one texture to the next | a soft upscaler, or `copy` |
| smoke, flares, glow, shadows | soft shapes: details spoil them | `copy` |
| HUD, dials, icons, fonts | sharp edges, and every mark in the same place: the game cuts pieces out of these images by position | a drawing over the original; an upscaler for line art |
| cars | the places of the paint, and every part in its place (section 6) | an upscaler for photographs or line art; retouching by hand |

What was learned with one track (Uk), comparing a classic enlargement, Real-ESRGAN, drawings and an image model:

- An image model that takes a reference image was the best for asphalt, trees, hills, signs and cars: it kept every part in its place
  and made real detail. It is also slow and limited: spend it on the textures with the largest `area`.
- Real-ESRGAN is a good base for everything else: bricks, hedges, trunks, metal. It wipes the grain off asphalt and concrete, spoils
  small letters, and may draw a pattern of dots on plain surfaces.
- A drawing is exact for signs and fences, and looks new and clean next to photographs.
- **One good image serves its family.** The grain of one generated asphalt, taken as a gray high-pass image that tiles
  (the image minus its blur, plus 50% gray), goes over the other pieces of asphalt with a command, and all of them match:
  `run = magick {in} -filter Mitchell -resize 1600% -blur 0x5 ( -size 1536x1536 tile:C:/path/grain.png ) -compose LinearLight -composite {out}`
  with `scale = 16` (1536 is 64 texels and two borders of 16, times 16). Neighbors made in different ways show: do a whole
  family together.

For an image model or an agent that paints the image:

1. Give it the original enlarged (`made/<hash>.png` from `copy` is the right size) and say what it is, seen from where.
2. Ask for the same layout: nothing moves, nothing new. The game puts each part of the picture on a certain polygon.
3. Ask for the light of the original and no shadows of its own. Name the average color if it drifts.
4. For a texture with `tile_u` or `tile_v`, ask for a seamless one, and check the seam.
5. For a cut-out, give it the original over plain magenta, ask for the same background, and turn the magenta into alpha.
6. Save it as `manual/<hash>.png`, with the shape of the original (1:1 for a square one). With an opaque result
   for a texture with transparency, use `keep_alpha = no`.

## 6. Rules an image must follow

- **Shape:** the same proportion as the original, at least its size, at most 4096. Any multiple works; powers of two are
  best (4 or 8 times). A 64x64 texture seldom gains anything above 1024.
- **Layout:** everything in the same place. The game stretches the image over the same polygons.
- **Cut-outs** (`alpha = cutout`): alpha 0 or 255, with an edge one or two texels wide. The color under the transparent texels
  should continue the picture (not black or white), or it shows as a halo.
- **Edges that meet** (`tile_u`, `tile_v`): the left edge continues the right one, the top one the bottom one.
- **Color:** the average of the original. The game lights and fogs the texture; a brighter image looks out of place.
- **The paint of the cars** (`paint = yes`): one image serves every color. The alpha is not transparency, it says which paint
  each texel takes:

  | Alpha | Texel |
  |---|---|
  | 255 | not painted: shown as it is |
  | 196 to 254 | first color, the body |
  | 128 to 195 | second color |
  | 64 to 127 | third color |
  | 1 to 63 | fourth color |
  | 0 | transparent |

  In the painted places the **blue** channel is the brightness of the paint, and red and green are ignored: keep these places
  gray. Never let a program resize or smooth this alpha: a value in between is another color. `command` and `copy` take care
  of it; for a `manual` image use `keep_alpha = no`, or paint the alpha without soft edges.

## 7. Checking and looking

`build` checks every image (`check` does only that). An **ERROR** leaves the image out of the pack; a **warning** needs a look.

| Message | What to do |
|---|---|
| not the shape of the original / smaller | make it again with the right size |
| the transparency of the original is gone | the program or the model dropped the alpha: `keep_alpha = no` |
| it has transparency and the original does not | save it opaque |
| the alpha tells the places of the paint, and N% of them changed | `keep_alpha = no` |
| the outline changed | compare with the original; intended when a tree was repainted |
| red, green, blue is +N on average | `match_color = yes` in the group |
| a seam | another method, or a larger `pad`; or repair the edges |
| DDS without mip levels | make them in the converter |

Then look at it in the game, because no check sees a wrong letter or an ugly pattern:

```bash
python -I tools/texpack.py sheet --made --limit 72 --out build/textures/made.png
python -I tools/texpack.py compare --tick 700 -- --track Uk --camera chase
python -I tools/texpack.py compare --tick 560 -- --track Uk --node 300 --camera near --night
```

`compare` runs the same race twice, so the two halves of `both-<tick>.png` differ only by the pack. `--node N` starts at a
place of the track, `--camera` is incar, bumper, chase, near, high or low, and `--scale 3` makes the picture larger. The race starts at
tick 512, after the lights. If it says "no difference", the pack has no texture of that place. Look at the picture in
full size: near the camera, far away (does it shimmer or repeat?), and at the edges of trees.

To find the texture of something seen in the game, look for it in `sheet` with the tests that fit (a road is `scene=yes
alpha=opaque tile_v=yes`). When in doubt, put a plain red image in `manual/<hash>.png` and see what turns red.

## 8. When it is done

- `build` ends with 0 left out, and every warning was looked at and is either corrected or intended.
- `compare` at three places at least, one of them at night if the pack has night textures: no seams, no halos around trees,
  the same words on the signs, no texture that stands out from its neighbors.
- Every texture of the group shows up in `sheet --made` and looks like its original.
- For cars, `compare` in two colors: `-- --track Uk --car P911 --color 0`, then `--color 3`.
- The recipe is kept with the pack's work folder: with it the pack can be made again.

## 9. What goes wrong

- **Nothing changes in the game:** `TexturePacks` is the folder where the packs are, not the name of a pack; look for `textures:` in the log.
- **A texture stays original:** it is not in the dump of that race. Extract with that track, time of day or car. The
  driver's log names the images it refused.
- **`failed`, see the log:** read `build/textures/logs/<tag>.log`; usually the headless build is missing or
  `local.cfg` has no `game_dir`.
- **A command fails:** the message has its last lines. Run it by hand on an image of `dump/original`.
- **It stutters or the memory runs out:** lower `scale` or `max`, or use DDS. A 2048x2048 PNG takes 21 MB on the card, in BC7 5 MB.
- **The trees have dark or bright halos:** the color under the transparent texels; with `manual` images set
  `alpha = cutout` in the group and the driver extends the color over the edge. MSAA (`MSAA=4` in `[SDL]`) makes the edges soft.
- **Far away it shimmers:** a positive `lodbias` (0.5) or softer images; too blurred, a negative one (-0.5).

## 10. The format of a pack

A pack is a folder with images. One named `<hash>.png` or `<hash>.dds`, with the 16 digits in lower case, takes the place of that
texture; with both, the DDS is used. A name for people may come before, with a point: `dash.62f0af9e9a792c29.png`. Nothing else is
needed: to add, change or remove a texture, do it to its file.

The images may be in the folder of the pack or in any folder in it, up to 8 deep. The names of the folders mean nothing to the game,
which only looks at the hash; `texpack.py build` makes these:

| Folder | What goes there |
|---|---|
| `Cars/<car>`, `Cars/TRAFFIC/<vehicle>` | what `texpack.py cars` found in that `car.viv`: `body`, `dash`, `upgrade1` to `upgrade3`, `driver1` to `driver8`, `plain`, `fran`... A picture that is the same in several cars is only in the first one |
| `Tracks/<track>` | what `extract` saw in that track only |
| `Tracks/Shared` | what it saw in several tracks |
| `Cars/Shared`, `Shared` | the paint of a car, and the rest, of no known place |

A folder with a point in front is left out. When a pack has the same texture twice, the last path in alphabetical order is used, and the
log says so. A folder is itself a pack when it has an image or `pack.ini` right in it; otherwise each folder in it is a pack.

`pack.ini` is optional, for what the name of a file cannot tell: one image for several textures, options, images with other
names. It is only read in the folder of the pack itself. `texpack.py` writes it only when the recipe asks for one of these. The
images it does not mention are still used.

```ini
[pack]                      ; free: name, author...
name = uk_hd

[uk road]                   ; one section per image; the name is yours
hash = 65b85f46e3cced25, 6c3bca96fa8c7e73   ; every texture it is for
file = uk/road.dds          ; PNG or DDS (BC1, BC3, BC7), inside the folder of the pack
alpha = auto                ; auto (as the original), cutout or blend
filter = auto               ; auto, smooth (the same today) or blocks (visible texels up close)
lodbias = -0.5              ; -8 to 8: below 0 sharper far away, above 0 softer
color = 1.0 0.95 0.9        ; times red, green, blue
```

Only `hash` is required. Without `file`, each texture of the section has the image with its own hash, in any folder, so a section can be
only options. A path that leaves the folder of the pack is refused. On Linux the case of the file names matters.

**The hash** is FNV-1a of 64 bits, over the width and the height (32 bits each, little-endian) and the pixels from the top left as
bytes blue, green, red, alpha:

```python
def texture_hash(w, h, bgra):
    q = 0xcbf29ce484222325
    for b in w.to_bytes(4, 'little') + h.to_bytes(4, 'little') + bytes(bgra):
        q = (q ^ b) * 0x100000001b3 & 0xffffffffffffffff
    return '%016x' % q
```

The code is `src/platform/sdl_texpack.c` (packs, images, dump), `src/platform/sdl_video.c` (what is drawn) and
`tools/texpack.py`; the decisions are in [history.md](history.md), A15 and A17.
