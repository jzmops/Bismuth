# Fake FPS

<cr>This does not make the game run faster. It only changes the number on screen.</c>

Draws a fake `FPS: <number>` in a corner, with the number you set. It only shows
while you are playing a level - not in the main menu and not in the editor. Every
so often the number drops for a moment and then goes back, like a real FPS counter.
Bigger drops are rarer, and you can set how far it can drop, how often, how long
and how irregular the whole thing is.

Set the number absurdly high and it stops pretending to be subtle: the counter
keeps dropping frames. Most of the time a sliver of the number falls away so the
last digits churn, and now and then it takes a bigger dive and the whole number
moves - it keeps its place and its size, but never reads the same.

## Settings

The settings are grouped by what they change, and only one of the two number
modes is ever in charge:

- **Range off** - while Lowest FPS is 0, or not below Highest FPS, the counter
  uses **Fake FPS**. Then the **Frame drops** and **Digits go wild** settings
  below apply to it.
- **Range on** - while Lowest FPS is below Highest FPS, the counter picks a random
  number between them and ignores **Fake FPS** and the **Frame drops** settings;
  the next number is a fresh pick, so it never settles.

### Counter

- **Show fake FPS** - turns the whole thing on or off. The counter only shows
  inside a level.

### Number

- **Fake FPS** - the number after `FPS:`. 480, 10000 and 2 billion all work.
  Used only while the range is off.

### Range

- **Lowest / Highest FPS** - a range the number wanders through. Set `240` and
  `300` and the counter picks a random number between them a few times a second,
  like a real counter that can't hold a steady frame rate, and it stays inside
  those two numbers the whole time. The range is on only while the lowest is below
  the highest; set both to `0`, or make them equal, to turn it off.

### Frame drops

These only apply while the range is off - a range does its own churn.

- **Frame drops** - the dips. Turn it off for a number that never moves.
- **Seconds between drops** - how often those dips happen. Smaller is more often,
  bigger is rarer. `5.5` is the default.
- **Drop length** - how long each dip lasts. `0.2` is a quick blink, `1` is a slow
  stutter.
- **Drop randomness** - how irregular it all is, in percent. `0` makes every gap
  and every dip exactly the same length, `100` lets them wander a lot. `25` is the
  default.
- **Biggest drop** - the most frames one dip can take off, from `1` to `10`. Every
  drop up to it can happen, and the bigger it is the rarer it is: `1` happens most
  of the time, `10` almost never. `2` is the default.

### Digits go wild

These only apply while the range is off - a range is always wild.

- **Digits go wild** - what a huge number looks like: it keeps dropping frames,
  so the digits churn instead of sitting still. Turn it off for a calm number at
  any size.
- **Go wild above** - the number where that starts. `10000` is absurdly large;
  `0` makes every number go wild.

### Look

- **Text size** - how big the counter is. `1` is the size it starts at.
- **Opacity** - how see-through the counter is, in percent. `100` is fully solid,
  `0` is invisible.
- **Horizontal / Vertical position** - where the counter sits, as a percent of the
  screen from the left and from the top. `1.5` / `1.5` is the top-left corner.
- **Font** - which of the game's fonts to draw it with, or...
- **Custom font file** - any `.fnt` font file, used instead of the font above.

## Eclipse Menu

If [Eclipse](https://geode-sdk.org/mods/eclipse.eclipse-menu) is installed, a
**Fake FPS** tab shows up in its menu with the counter's settings - the same
ones, with the same names, descriptions and limits as Geode's settings page -
so they can be changed from there instead of leaving the game. Changing a
setting in either place updates the other. Eclipse has no dropdown, so **Font** is a **Next font**
button that steps through the game's fonts, with the one in use shown above it.
**Custom font file** still has to be picked in Geode's settings, and wins over
the button when it is set. Nothing is added when Eclipse is not installed.

## About the Aller font

Geometry Dash draws its own FPS digits from a picture (`fps_images.png`), not from
a bitmap font, so there is no `Aller.fnt` in the game that this mod could load.
Geometry Dash does use the Aller typeface for its own text, though. To get exactly
that look here, make an Aller bitmap font with
[BMFont](https://angelcode.com/products/bmfont/) from the Aller font file, then
pick the resulting `.fnt` in **Custom font file**. A size of 64 and the default
character set (`32-126,8226`) matches the game's fonts.
