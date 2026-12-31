# Ebbur Studio

Make your own games for the Sega Genesis (Mega Drive) on a Windows PC. No coding needed.

You draw levels, place heroes, enemies and machines, choose sounds and music, and press **Play** to
try the game at once. The result is a normal ROM file (`.bin`) that is made for emulators and flash
cartridges.

**Status:** work in progress. Games are tested in an emulator so far, not on a real console.

![Building a fast level in the Easy editor](docs/pictures/editor-easy.png)

## Pictures

Games that come with the program as starting points, running in the emulator:

| ![Fast runner game](docs/pictures/fast-runner.png) | ![Platformer game](docs/pictures/platformer.png) | ![Run and gun game](docs/pictures/run-and-gun.png) |
|:---:|:---:|:---:|
| Fast runner | Platformer | Run and gun |
| ![Long arms game](docs/pictures/long-arms.png) | ![Adventure game](docs/pictures/adventure.png) | ![Fighting game](docs/pictures/fighting.png) |
| Long arms | Adventure | Fighting |
| ![Side-scrolling shooter game](docs/pictures/space-shooter.png) | ![3D racing game](docs/pictures/racing-3d.png) | ![Gem duel game](docs/pictures/gem-duel.png) |
| Side-scrolling shooter | 3D racing | Gem duel |

The editor with everything turned on (**Advanced**):

| ![The Levels tab](docs/pictures/editor-levels.png) | ![The Sprites tab](docs/pictures/editor-sprites.png) | ![The Music tab](docs/pictures/editor-music.png) |
|:---:|:---:|:---:|
| Levels | Sprites and animation | Music |

## What it does

- **19 starting points:** platform, explorer (find abilities that open the way), knight (strike, dig and bounce), long arms (grab, climb and swing round stars), fast runner, run and gun, adventure, street brawler, one-on-one fighting, two kinds of space shooter, world map, two kinds of racing, sports, puzzle, a duel in falling gems against six rivals, a summer fair with six minigames and an empty project.
- **Level editor:** ready building blocks with slopes, loops, islands and tunnels. Shapes can be dragged, stretched, mirrored and moved after they are placed. Give the same shape another look with over 100 ground textures.
- **Ready-made levels:** 29 layouts under "+ New" with ground, obstacles and a goal in place, in the look you choose. Everything can be changed afterwards.
- **Things to place:** heroes, enemies, bosses, platforms, springs, cannons, doors, shops, things to collect and much more. Change how each one looks, moves and sounds.
- **Several heroes:** let the player choose who to play as.
- **Collecting:** make your own things to collect and decide what each one gives.
- **Shapes and boss fights:** 31 ready shapes for fast levels, a workshop for your own, and boss fights you choose ready-made or build move by move, with a button to try them at once.
- **Rules without code:** "when this happens, do that", for doors, messages, bosses and endings.
- **Rooms and map:** join levels into one big world with a map that fills in as you explore.
- **Adventure extras:** tools that open the way (axe, glove, raft), ledges to jump down, and day and night with creatures that only come out at night.
- **Backgrounds in depth:** several layers that move at different speeds.
- **Drawing, sound and music** tools built in, with import of pictures and FM instruments (`.tfi`, `.vgi`).
- **Battles** with a team, turn by turn: fighters, moves, wild creatures to catch, and leaders that challenge the player. People and creatures can fight side by side, wear weapons and armour, and do moves together. Mazes with several floors are made for you.
- **Saving:** after every level, or anywhere with the rule action **Save the game**.
- **PC games:** save the game as one Windows program (`.exe`) as well as a ROM.
- **Own code** if you want it: add C code or change the engine for one project.

## Start

1. You need Windows and [Python](https://www.python.org/downloads/) 3.9 or newer (tick "Add python.exe to PATH").
2. Start `Ebbur Studio.bat`. It offers to install Pillow, a free picture library, if it is missing.
3. Pick a game type, change it, press **Play**.

Everything else that is needed to build games is included.

## ROM or PC game

- **Build ROM** makes a `.bin` file for emulators and flash cartridges.
- **Save as PC game** makes one `.exe` that anyone with Windows can start. No emulator is needed. Esc opens a menu for picture size, full screen, sound and keys. Controllers work, and saved games are kept beside the program.

You may share or sell your game if the art and music in it allow that. Everything made for Ebbur Studio, and every ready-made pack, is listed under Credits with its licence. Give credit where the licence asks for it, and include the SGDK licence text. Steam needs your own developer account and a fee for each game. Windows may warn about a new program that isn't signed.

## Two ways to work

- **Easy** (the start mode): pick a thing from the shelf and draw it straight into the level. Press **Play**, press Esc, keep drawing. **Random level** makes a new level to start from.
- **Advanced**: tabs for levels, tiles, sprites, objects, rules, sound, music and code.

Both work on the same project. Switch whenever you like.

**Fast runner** has ten worlds in one game, with slopes, loops, water, bosses and a ring road race. **Street brawler** has holds, knees, throws, a blow all around, a running attack and enemies that come from behind.

## Parts for fast and jumping levels

- **Machines:** fans, cannons, tubes, buttons, one-way gates, crushers, traps, seesaws, flippers, bars to hang from and air bubbles.
- **Platforms** can go back and forth, swing, circle, sink, leave when stood on, or carry you along like a belt.
- **Things to carry and throw,** and animals to ride. A stone rolls to rest, a jar breaks and a top slides on.
- **Switches:** one kind flips red and blue blocks, another changes things for a while, such as blocks into coins.
- **Secret ways out** open hidden points on a map. The hero can also have a spin jump and a pocket for a spare thing.
- **Powers:** shield, star, fast shoes, a random one, or your own: choose how the hero looks, what it gives and how long it lasts. The hero can also have a super form.
- **Enemies** can leap from pits, dive, blow up or hold a guard in front.
- **Game tab:** air under water, a life for 100 coins, more points for enemies in a row, a bonus at the end of a level, and a second player.

## Changing a level (Levels tab)

- **+ / - columns and rows** at the selected area makes room or removes it in the middle. Everything after it moves along.
- **Make a row** repeats the selected thing with even spacing.
- **Replace** swaps one tile or object for another, in the whole level or the selected area.
- **Arrow keys** move the selected thing or area.
- The status bar counts the tiles used. A level can have 1000 different ones.

## Pages, menus and the title (Scenes tab)
- **Pages**: a picture, a text and music, page after page. Use them before the title, as "How to play", or in the middle of a level with the rule action "Show pages with pictures".
- **Menus**: your own rows, each with its own list of actions. Show one with the rule action "Show a menu", or put its rows in the pause menu.
- **Title**: picture, the names and order of the rows, and options for difficulty, lives and a sound test.
- Pictures come from the library or from a PNG or JPG of your own. The preview shows the page as it looks in the game.

## The status display (Screen tab)
Every kind of game has its own display: hearts and coins in a platformer, bars in a fighting game, goals and a clock in sports, place and speed in a race.
Platform games draw it straight on the picture, without a black bar.
- **Levels** tab, "Status bar": automatic, one of the ready ones, "No black bar", or "My own design".
- **Screen** tab: make your own. Add words, score, coins, time, lives, hearts, bars, keys, your own counters, boss strength and more, then drag them where you want them. The arrow keys move a piece one step.
- A design holds up to 16 pieces and 72 letters, because the console can only show a limited number of small pictures at once.
- Races, sports, maps and one-on-one fights keep their fixed displays.

## Test mode

Press **Play**, then **Test mode** (or Q). It shows hit boxes, solid parts, the path of the hero, names, slope angles, position and speed on top of the running game. It works in the editor's play window, not in the separate window.

| Key | Does |
| --- | --- |
| Q | test mode on or off |
| P | pause |
| N | next picture |
| O | slow |
| R (hold) | rewind |
| 1 | save this spot |
| 2 | back to the saved spot |

## Use your own things

- **Pictures:** import PNG files as blocks, characters, enemies, objects or backgrounds. Colours are fitted to the console, and the editor guesses what the picture is.
- **Whole sprite sheets and GIFs:** the program finds the pictures in a sheet and suggests which ones are standing, walking and so on. You choose what the thing does.
- **Mine:** draw or import something once, choose what it does, and keep it for all your games.
- **Living backgrounds:** give a decoration a depth, and it moves with the background: birds, clouds, signs far away.
- **Packs:** put your own things, blocks and backgrounds in one file with your name on it, and open packs made by others. The makers are named in the game's credits.
- **Depth:** paint how fast each part of a background moves, and see it move while you paint.
- **Size:** the meter at the bottom shows how much of the 4 MB your game uses, and what takes the room. Only what the game uses goes in.
- **Levels from [LDtk](https://ldtk.io):** New level, then **Import from LDtk...**. Choose the `.ldtk` file together with its tile pictures.
- **Code (optional):** the Code tab takes your own C code and ready-made `.c`, `.h` and `.s` files. You can also change the engine itself for one project, and restore the original at any time. SGDK resource files (`.res`) are not supported.

Only import pictures, sounds and code that you are allowed to use.

## Credits

### Graphics

#### Original art by Ebbur69

Nearly everything in the fast runner mode is original and made for Ebbur Studio by **Ebbur69**, partly with the help of AI picture tools:

- The robot shark, the bull car, the bull calf and the missile
- The heroes Pango the pangolin and Kiki the bird
- The drill knight and his foes: the shield beetle, the hopping lamp and the Stove Baron, with their blocks
- The bubble tank, neon signs, lamp post, eye plate, and the birds, bat, butterfly and fireflies in the sky
- The robots, the bosses, the capsule and the birds it sets free
- The gold rings, pods, springs, bumpers, signs, platforms and other machines
- The nine worlds with their ground, loops, wall reliefs, plants and backgrounds: coast, neon city, grotto, works, sky, frost, hills, ruins and foundry
- The zebra kicker, crystal crawler, cyclops walker, samurai mech, angler ship, imp watcher, crab sentinel and fly raider, and the night fox, bramble hound and fire stag
- Eighteen more tile sets: meadow, ice, graveyard, jungle, canyon, lava, castle, temple, cave, space base, neon city, factory, village, dungeon, world map, race tracks and warehouse
- Eighteen more backgrounds: chalk cliffs, fir ridges, chapel hill, northern lights, ringed planet, waterfall jungle, mesas, old giants, castle on the lake, power works, teal towers, specimen hall, reef, bridge at sunset, gable town, cypress swamp, crystal world and shop street

You may use them in your own games.

#### Free packs

28 of the figures and things (such as the rabbit, the owl, the coin and the key) started from these packs and were then drawn anew by Ebbur69.
The packs are [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Thank you!

| Pack | Artist | Licence |
| --- | --- | --- |
| [Gothicvania Church](https://opengameart.org/content/gothicvania-church-pack) | ansimuz (Luis Zuno) | CC0 1.0 |
| [Gothicvania Patreon collection](https://opengameart.org/content/gothicvania-patreons-collection) | ansimuz (Luis Zuno) | CC0 1.0 |
| [Gothicvania Swamp](https://opengameart.org/content/gotthicvania-swamp) | ansimuz (Luis Zuno) | CC0 1.0 |
| [Sunny Land](https://opengameart.org/content/sunny-land-2d-pixel-art-pack) | ansimuz (Luis Zuno) | CC0 1.0 |
| [SunnyLand Woods](https://opengameart.org/content/sunnyland-woods) | ansimuz (Luis Zuno) | CC0 1.0 |
| [Top-down adventure assets](https://opengameart.org/content/top-down-adventure-assets) | ansimuz (Luis Zuno) | CC0 1.0 |
| [Zelda-like tilesets and sprites](https://opengameart.org/content/zelda-like-tilesets-and-sprites) | ArMM1998 | CC0 1.0 |

### Pictures made for Ebbur Studio

The worlds, robots, bosses, heroes and many objects were drawn for this project, many of them with help from Google's image AI, and the robot shark and the bull car come from AI-made sheets.

### Sound

- [16Bit-FM-Music-Station](https://github.com/NeoSoundFonts/16Bit-FM-Music-Station) by NeoSoundFonts (CC0 1.0): 37 of the FM instruments.

### Tools and knowledge

- [SGDK](https://github.com/Stephane-D/SGDK) by Stephane Dallongeville and contributors (MIT): compiler and console library.
- [Genesis Plus GX](https://github.com/ekeeke/Genesis-Plus-GX) by Charles MacDonald, Eke-Eke and contributors: the preview player. Not for commercial use. It is not part of the games you make.
- [Sonic Physics Guide](https://info.sonicretro.org/Sonic_Physics_Guide) by the Sonic Retro contributors: the numbers behind fast running, slopes and loops. No text, pictures or code from it are included.
- Ideas for the test mode: [sonic-gens-hud](https://github.com/flamewing/sonic-gens-hud) by Marzo Junior, the [TASVideos forum](https://tasvideos.org/Forum/Topics/8827), and the [overlay scripts](https://info.sonicretro.org/SPG:Overlay_Scripts) by LapperDev and MercurySilver. No code from them is included.
- Ideas for level structure, parts and editor tools: the [Sonic Retro](https://info.sonicretro.org) hacking guide and level maps, [s2disasm](https://github.com/sonicretro/s2disasm) and [SonLVL](https://github.com/sonicretro/SonLVL). No code, art, music or levels from them are included.
- [mdtools](https://github.com/sikthehedgehog/mdtools) by Javier Degirolmo: description of the `.tfi` instrument format. No code from it is included.
- [LDtk](https://github.com/deepnight/ldtk) by Sébastien Bénard (MIT): its level files can be imported, and some editor tools were inspired by it. No code or art from it is included.

## Licence

Ebbur Studio is free. Its own code has the [MIT licence](LICENSE). The graphics may be used in your own games. The programs in the `tools` folder have their own licences, and the preview emulator may not be sold.

Full terms: [LICENSES.txt](LICENSES.txt). "Sega Genesis" and "Mega Drive" are trademarks of Sega. This project is not connected to Sega.
