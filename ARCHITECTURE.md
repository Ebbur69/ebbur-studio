# Architecture

## Flow
Browser UI (`app/ui`) ⇄ local HTTP server (`app/main.py`, `/api/<name>`) → project JSON → `app/builder.py generate()` → `build/data.c`
→ GCC + SGDK 2.11 (`tools/sgdk`) with `engine/` → ROM → played in the editor (Genesis Plus GX over a websocket), saved as `.bin`, or as `.exe`.

## Folders
| Path | What |
|---|---|
| `app/*.py` | Server and build steps. Standard library + Pillow only. |
| `app/ui/*.js` | Editor. `core.js` helpers, project, undo; `levels.js`, `terrain.js`, `blocks.js`, `rooms.js` levels; `things.js` objects and rules; `battles.js`; `pixels.js` drawing; `import.js` PNG, GIF and sheets; `guess.js` what an imported picture is; `depth.js` background depth; `size.js` size meter; `mine.js` the user's own library; `packs.js` packs to share; `audio.js`. |
| `app/library.json.gz` | Built-in sprites, tile themes, pictures and credits. |
| `engine/` | The game engine in C, one compilation unit: `engine.c` includes the `.h` parts. |
| `pcplayer/` | The PC version: our own 68000, Z80, picture and sound code (`core.h`), and the Windows side (`win.c`). `build.bat` → `tools/pcplayer.exe`. |
| `projects/`, `roms/`, `build*/` | The user's own files and build output; not in git. |

## Project JSON
`palettes, tiles (16×16, 256 hex digits, 0 = see-through), sprites, objects, levels, rules, sounds, songs, settings`, optional `battle`, `code`.
Limits: 16000 tiles, 250 sprites, 250 objects, 99 levels, 250 rules, 200 sounds, 50 songs, 99 things per level, 1398 tile patterns per level.

Optional `by` = `{pack, author, license}` on sprites, tiles, pictures and objects: it came from a pack and is shown in the credits.
Packs are JSON files; everything in one goes through `packs.clean()` (own code is taken out, damaged files are refused).
`parts.py` decides what the game uses. A new way to refer to a figure, sound or picture must be added there, or it is left out of the ROM.

## Lists that must match (add only at the end)
- Object kinds: `builder.KINDS` = `enum` in `engine.h` = `things.js KINDS`. Actions: `builder.ACTS` = `engine.h` = `ui/rules.js ACT`.
- Tile types: `builder.TYPES` = `TT_*`. Animation tags: `builder.TAGS` = `AN_*` = `pixels.js`.

## PC game file
`[pcplayer.exe with icon][colours, only with flag 2][ROM][title, 128 bytes UTF-8][flags u32][ROM size u32]["GMPC0001"]`. Saved games: `<name>.sav`, settings `<name>.cfg`, beside the program or in `%APPDATA%\<title>`.
Flags (`flags()` in `app/pcgame.py`, from the project's `settings.pcFree` and `settings.pcColors`): 1 = fast processor and no sprite limits, 2 = full colours, 4 = exactly like the console, 0 = made before there was a choice.
Full colours: `app/fullcolor.py` notes each picture's own colours while the ROM is built (`builder.build(..., full=Full())`), and `pcplayer/full.h` uses them when drawing. The ROM is the same.
`windows.h` and `core.h` never meet; `console.h` lies between them.

## Status display
`app/hud.py` picks a display for each level (`l.hud`: "" automatic, a classic bar, "clear", or "own" with `l.hudNo` into `P.huds`).
Classic bars use the window plane with a black background (16 lines). Clear and own displays are sprites (`engine/hudown.h`), so the level uses all 224 lines;
they take 72 patterns from the level's budget (1326 left instead of 1398). A new piece: `PIECES` in `app/hud.py`, drawing in `hudown.h`, name and help in `app/ui/hud.js`.

## Pages, menus and the title
`app/scenes.py` writes the tables, `engine/scenes.h` shows them, `app/ui/scenes.js` is the Scenes tab. Everything is optional; without it a game is as before.
`P.scenes`: pages with `picture, text, move, fit, place, crawl, time` (0 = wait for a button). `P.menus`: `text, picture, leave` and up to 8 rows with `text` and `do` (rule actions).
`settings.heroColors` (on in new games, missing in old ones): when a level needs more than four palettes, the player's colours count most (`Palettes` in levelgfx.py). In duels, fighters wider than 64 pixels keep a larger distance (`enemyBrawl`).
`settings.intro` and `settings.pauseMenu` are numbers in those lists; `settings.titleMenu` holds `picture, move, logo, rows, options, level` (`level`: whose background is behind the title when there is no picture). "start" is always among the rows.
Rule actions `scene`, `menu` and `title`. `harm()` in engine.c halves or doubles what the player loses, also in battles; not in one-against-one fights.
The preview in scenes.js uses the same rows and widths as scenes.h: change both. `actionTools()` in things.js makes the action fields for rules and menus.

A boss with "Lose" pictures shows them in turn when beaten and stays on the last one; a beaten fighter lies down with the last one (`beaten` in engine.c).
A shot with "Attack" pictures shows them where it hits (`shotEnds` in engine.c); without them it just disappears.
Small pictures (shots, explosion, things to take) share a row of colours with each other or with a figure in the library, so that they do not take colours from the figures. Keep it so for new ones.

## Explorer, knight and living backgrounds
All of it is off until an object asks for it.
- `engine/explore.h`: things in the bag with a `trick` (X_, `builder.ITEM_POWERS`) give abilities; tanks and refills are collectibles (G_); doors look at the shot or the bag (LOCK_).
- `engine/blade.h`: `blade` on the hero gives the strike and the strike downwards, `treasure` leaves a quarter of the coins where the hero was beaten. Both are bits in the player's `trick`.
  The treasure looks like the first plain collectible in the game. Blocks with `dig` only break for the blade.
- `engine/carry.h`: things to carry (`carry`: `lands, force, lift, damage, drop`; `Actor.brain` is C_REST, C_HELD, C_THROWN, C_SLIDES) and animals to ride (`mount`: `saddle`, own speed, jump and shot; `trickPlayer` returns the animal's ObjDef while it is ridden). Who holds or rides what is in `air`, so it is swapped with player two.
- `engine/tricks.h`: `spinjump` (8) and `pocket` (16) are bits in the hero's `trick`; `swap` blocks change places when a button `does` "flip"; "timed" turns `drop` into `other` for `lasts` seconds. A goal with `secret` leads to its own `to`, and sets `found` so that the `enter` with `secret` to the same level opens on the map. `found` and `pocket` are saved.
- `engine/arms.h`: `longarms` (32) in the hero's `trick`. B throws the hands the way the arrows point (`ARM_LONG` pixels); they fetch things, pull the hero to foes and crates, hang on ground and spin round bars, and letting go of a bar makes a comet. The hero's `plan` is the shot picture + 1: seven frames of 16x16 (three open hands, a piece of arm, three closed hands). The builder drops a picture that does not fit, and `giveHands` in `terrain.js` puts in the ready one. With eleven frames the arms are smooth rods (level and upright in one, then three slopes), and they go behind the hero when they point up. Animations: Reach and Swing. Reach with eight frames has one for each way (`armReach`): ground side, ground up, air side, air up, down, slant down, pulled along, pulled up. The camera follows the bar while the hero spins. Look for things in `list`, since `nearList` holds only foes. Template: `app/reach.py`.
- `engine/deep.h`: a decoration's `depth` (`builder.DEPTHS`, sixteenths of the level's speed). Behind the level it needs priority for the level's tiles and the other sprites.
- Templates: `app/explorer.py`, `app/knight.py` (blocks to dig are written as rows of letters; level 0 is the map, `ROWS`).

## The user's own library ("Mine")
`app/mine.py` keeps one JSON file for each thing in `projects/my things/`; `packThing()` in mine.js gathers pictures, colours, sounds and dropped things into a kit.

## Redrawn pictures
A background is 208 lines high and the last row of tiles is repeated down to line 256 (seen in tall levels and vertical shooters): keep that row calm.
Waterfalls: a picture's `falls` are boxes `[x, y, width, height]`. `app/falls.py` makes eight frames of the water inside them (the picture itself is never changed), and `fallWater` in engine.c loads the next frame every fourth picture. `app/ui/falls.js` makes the same frames for the depth painter: change both.
The title without a picture of its own shows a level's background with its strips: `g_levels[g_levelCount]` is an extra entry with that picture unswapped (`alike` would show when nothing is in front), moved down to the edge of the screen (`behind_title`).
When a piece of scenery in the library is drawn anew, add its old tiles (marks from `renew.mark`) to `app/oldpieces.json.gz`: saved games then get the new one when they are opened.
Rebuilt figures keep their id, group and speed. Ebbur69's own sheets are drawn larger than the old ones (rabbit 48x48), so the box is set anew: feet at the bottom of the picture,
about the size it had, so games play much the same. Figures that share a level share colours (rabbit, skunk, heart; dragon, owl, boar, coin, gem, and the things: door, sign, crate, platforms, key, chest, cherry, acorn). The ids are the old names:
`fox` = Rabbit, `frog` = Little dragon, `opossum` = Skunk, `eagle` = Owl, `ant` = Horned beetle, `gator` = Winged boar, `squirrel` = Mouse.
Adventure extras (`engine/adventure.h`, template level in `app/island.py`):
- `opener` on a breakable or pushable object names the item it needs. Tile kinds "Ledge" and "Water you sail on"; the raft is an item power.
- Level `light`: always day, clock, evening or night. The clock is `more.spare[0]`, 256 steps to a day (dusk from 104, night 124-231, dawn from 232); `dayTime` in the settings is its length in seconds. The night colours are worked out from the level's palettes, so no extra pictures are needed. To put back the sky colour, use `palBuf[0]`, never `lv->sky`.
- `when` on a placed thing: day or night. A thing that also waits for a rule stays hidden until both are true.
- Start rules with `first` run once in a game (`been[]`, the first 16 levels in `more.spare[1..2]`).

The adventure's figures, townsfolk and things (24) are our own, with one shared set of 15 colours, so any of them fit in the same palette. Heroes and enemies come from Ebbur69's sheet, 40x32 (otter and deer 32x32); townsfolk are 16x24.
`rpghero` = Red panda hero, `mole` = Otter, `knight` = Panda knight, `archer` = Deer archer, `orc` = Lizard raider, `orcsoldier` = Lizard guard, `mage` = Frog mage, `redmage` = Raven mage, `faune` = Lynx ranger,
`slime` = Pumpkin blob, `spider` = Crystal spider (40x24, and `bomb`: from Ebbur69's second sheet; the rest of that sheet matched what was already in), `villager` = Dog, `woman` = Sheep, `oldwoman` = Turtle, `sage` = Goat, `captain` = Bear, `girl` = Mouse, `miner` = Mole.
Saved games keep the pictures they were made with.

## Shapes, bosses, goals and own numbers
- A shape is a short recipe (`app/shapespec.py`: ground, holes, loops, things). `app/speedshapes.py` draws it in a theme; ready ones are in `app/readyshapes.py`. The editor asks for a picture with `/api/shape` and keeps it (`shapeBlock`).
  Loops: `app/rings.py` draws six straight strips (128x34) from colour roles and `loops.ring` (`app/loops.py`) bends one round the hole; a loop step picks it with `ring`. New ones go last in `NAMES`, and in `RINGS` in `shapemaker.js`.
  A loop step with `rock` is cut out of a rock that is one with the ground (`loops.rocks`: flat top to stand on, thinner halfway down, neighbours grow together); without it the ring stands on posts, as in shapes saved before.
  The twelve plain looks keep a thin ring: `app/oldrings.py` fills its tiles with rock above and dark wall below. Such a tile has `outline`, its picture without the rock, and the builder takes the collision from that.
  Shape tiles have a role ending in `~`, so changing the look of a level redraws them.
- Power-ups of your own are things of the kind `power` with `gift: "own"`. `app/ownpowers.py` lists the keys and writes `g_powers`; the thing's `plan` is its row there. `engine/ownpower.h` gives the hero a changed copy of the object while it lasts (`ownPower`), swaps the picture, and ends it in `ownOver` (time, hit, life lost, new room). Use `gravP`, not `grav`, for what the player falls with.
- Level layouts under "+ New": `app/layouts.py` (side view and the rest) and `app/layoutmaps.py` (seen from above) make a small project with one level, sent by `/api/layouts`. `buildLayout` in `app/ui/layouts.js` takes that level into the game and keeps the hero the game already has. New layouts go last in their game type; looks per type are in `LOOKS` and `LAYOUT_LOOKS`.
- Placed shapes: `l.shapes` (editor only, the ROM is the same without it) remembers each shape, block or box, with the ground it covered (`under`) and what it put there (`put`). `placed.js` takes it up and lays it again (`changePlaced`);
  `stretch.js` has the handles and makes a new recipe for the new size. `baseOf` is the ground line that stays level while stretching. Levels without `l.shapes` work as before; a random level drops it.
  Coins and other things: `had` lists those that stood there before the shape; all others on it belong to it and follow it (`holdThings`, last shape first).
- Slopes in the engine: a slope may stand on a solid tile, so `moveY` starts from the slope above when the feet are in one, and `moveX` looks 8 pixels up before it calls something a wall.
- Boss moves: `builder.STEPS` = `B_` in `engine.h` = `MOVES` in `app/ui/bosses.js`, run by `engine/bossmoves.h`. A step can have a condition (strength, distance); `plan` on the object holds warnings and mixed order.
- Goals: a level's `goalObj`, `goalLeft` and `goalText` keep the goal shut until enough is collected or beaten. A button with `again` works as a switch.
- Own numbers: `engine/numbers.h`, tests in `builder.TESTS`. Rules live in `app/ui/rules.js`; `ACT` = `builder.ACTS` = `A_`, `WHEN` = `builder.TRIGS` = `T_`.
- Ready rules: `app/ui/recipes.js`, one row per recipe in `RECIPES` (group, title, text, questions, a function that gives the rules). They become ordinary rules. `T_CLEARED` (`cleared`) is true when no enemy is left: hidden and harmless ones do not count, see `foesLeft()` in `engine.c`.
- "Change a copy" is `app/ui/change.js`.

## Minigames and puzzles
- A level's `twist` (rules, `aim`, `mini`, start text) is packed by `app/twists.py` and played by `engine/minigame.h`; `app/ui/modes.js` edits it. Without it nothing changes. "Beat them all" skips harmless animals (`HARMLESS` in `engine.h`), since nobody can beat those.
- `A_PLAY` remembers the place, starts the level and returns there; the triggers `won` and `lost` have the level in `n`, -1 = any. Deleting a minigame also deletes the rules about it (`remap` in `core.js`).
- Mode `puzzle`: one screen with a board of tiles marked `bit` (`app/puzzles.py` draws them, `app/ui/puzzle.js` lays the board). The level's `puzzle` holds kind, size and rival. `engine/puzzle.h` has the falling gems and what all three share, `engine/puzzles.h` the atoms and the hidden picture.
- Duels in falling gems: `engine/duel.h` has the computer's ways of playing (`style`), and four rules, each a bit in `flags`: stones on their way are shown, the same gems for both, a bonus for an empty board, figures that show how it goes. A feeling (`ZM_`) picks the first movement the figure has in a row of `zPose`, for example Angry, else Attack or Stand; a rival with Stand, Attack, Hurt, Cheer, Panic, Gasp, Lose and Angry shows them all. Pictures whose palette has black as number 14 and white as 15 keep their exact colours in a full level. All are off unless the level asks. `app/ui/duel.js` is the panel, `app/gemduel.py` the template with six rivals.
- Falling gems, help and endless: `engine/helpers.h` finds the best place for the pair (`hint`, a little per frame), counts levels in the endless game (`endless`) and lets the first three enemies on the map help (`helpers`). Their work is `jobs` in the project (`sweep`, `paint`, `break`), two bits each in `Puzzle.help`. `endless` and `helpers` only work without an opponent. `app/ui/helpers.js` is the panel, `app/gemgarden.py` the template.
- `app/funfair.py` is the Summer Fair template.

## Battle extras
`battle` may hold `beside`, `rest`, `worn`, `shopHelp`, `gear` (`slot`: weapon, armour, charm) and `combos` (`who`: 2–3 creatures, `m`: move); a creature may be `hero`. Missing = off, as before. `engine/party.h` has the team, rest, wear and their save (`PARTY_AT` 2176, own checksum); `engine/together.h` the pages and combos.
`maze.make()` returns one level per floor; `to` counts from the first of them and -2 is the level that leads there, renumbered by `ui/maze.js`. Doors, chests and guards are the maze's own copies of objects, so rules about the originals are not disturbed. An `enter` object with `flat` is drawn under everybody (trick 2).

## Speed of the engine
- `engine/pace.h` starts every turn of the main loop (`paceStart`). When the last picture took too long it takes two steps before the next one.
- `engine/fast.h`: the busiest pieces. `putBig` puts up large figures in assembler, and `actorAt` is a table of where each actor lies. The size of an actor is fixed there (`ACTOR_SIZE`); the build stops if the struct changes without it. The compiler flags are in `OPT_FLAGS` (`app/toolchain.py`).
- `app/ui/guide.js`: the guide (`GUIDE`, one chapter per page), the tips at the top (`TIPS`, closed ones are kept in `localStorage.tips`) and the help on the tabs (`TAB_HELP`). Change the text there when a page changes.
- Assembler inside C that writes to memory must be `asm volatile`. Without it the compiler removes the block when nobody uses its results, and says nothing.
- `updateActors` has short ways for what there is much of: things that wait to be taken, scattered coins, and blocks that wait for a hit. A new kind of behaviour for those must be added there too.
- `swapPlayers` (two players share the player's code) is slow: test first whether the partner is near.
