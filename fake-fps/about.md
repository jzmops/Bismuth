# Fake FPS

<cr>This does not make the game run faster. It only changes the number on screen.</c>

Draws a fake `FPS: <number>` in a corner, with the number you set. It only shows
while you are playing a level - not in the main menu and not in the editor. Every
so often the number drops by a frame or two for a moment and then goes back, like a
real FPS counter.

## Settings

- **Fake FPS** - the number after `FPS:`. 480, 10000 and 2 billion all work.
- **Frame drops** - the 1-2 frame dips. Turn it off for a number that never
  moves.
- **Seconds between drops** - how often those dips happen. Smaller is more often,
  bigger is rarer. `5.5` is the default.
- **Drop length** - how long each dip lasts. `0.2` is a quick blink, `1` is a slow
  stutter.
- **Text size** - how big the counter is. `1` is the size it starts at.
- **Horizontal / Vertical position** - where the counter sits, as a percent of the
  screen from the left and from the top. `1.5` / `1.5` is the top-left corner.
- **Font** - which of the game's fonts to draw it with, or...
- **Custom font file** - any `.fnt` font file, used instead of the font above.

## About the Aller font

Geometry Dash draws its own FPS digits from a picture (`fps_images.png`), not from
a bitmap font, so there is no `Aller.fnt` in the game that this mod could load.
Geometry Dash does use the Aller typeface for its own text, though. To get exactly
that look here, make an Aller bitmap font with
[BMFont](https://angelcode.com/products/bmfont/) from the Aller font file, then
pick the resulting `.fnt` in **Custom font file**. A size of 64 and the default
character set (`32-126,8226`) matches the game's fonts.
