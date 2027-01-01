/* The guide (F1), and the line of tips at the top of every page. Words between ** are bold. Lines that open
   with "#" are headings, "1" numbered steps, "-" points in a list. */
const GUIDE = [
  ["Your first game", "Levels", `About ten minutes, from nothing to a game you can give away.
1 On the start page, click **Platformer** and give the game a name. You get a small finished game to change.
1 Press **▶ Play** (or F5). The arrow keys move, **Z** jumps, **X** shoots or hits. **Esc** brings you back.
1 You are in the **Easy** mode: the level, and a shelf of things. Click **Ground** on the shelf, pick a look and draw in the level. Edges and corners fix themselves. The right mouse button erases.
1 Click **Coins** and **Enemies** on the shelf and place some. Drag across the level to get a whole row of coins.
1 Click a thing you have placed. A small box opens where you make it faster, stronger or different.
1 Point at a place in the level and press **P** to start playing right there. Do it often: small changes, quick tries.
1 Check that the level has a **hero** and a **goal**, or nobody can finish it.
1 Press **+** at the top for another level. Ready-made layouts already have ground, obstacles and a goal.
1 Click the **name of the game** at the top to change the title, the number of lives and the music.
1 Press **Build ROM** for a file that runs in emulators and on flash cartridges. For a Windows program, press **Save as PC game**.
# Good to know
- Everything is saved by itself. **Ctrl+Z** takes back a mistake.
- Point at a button to read what it does, in the line at the bottom of the window.
- **Advanced** opens all the tools. It is the same game, and you can go back to **Easy** at any time.`],
  ["What can I make?", "", `Each level has its own kind of game, so one game can mix them: a map, jumping levels, a race and a boss fight.
- **Jump and run:** running, jumping, ladders, water, loops. Heroes can dash, climb walls, swing, dig or find new abilities.
- **Adventure, seen from above:** villages, caves, keys, shops, tools, day and night. Can have battles turn by turn.
- **Shooters:** sideways or upwards, with waves of enemies and a boss.
- **Street fight,** and one-on-one **duels** with special moves.
- **Races:** seen from above, or in 3D along a road.
- **Ball sports:** against the computer or a friend.
- **Puzzles:** falling gems, chain reactions, hidden pictures, and a duel against rivals.
- **World map:** points that open one after the other.
# Where to start
Pick the starting point that is closest to your idea and change it. That is much quicker than **Blank**, and you see how things are done. You can add any other kind of level later with **+ New level**.
# The limits of the console
- A level can hold 99 things and 1000 different tiles. The meters at the bottom show how much is used.
- A picture has 15 colours, and a level has room for four such palettes.
- Many wide things side by side can flicker. Spread them out.
- The whole game must fit in 4 MB. The size meter shows what takes the room.`],
  ["Levels", "Levels", `Build the levels here. Choose a tile on the left and draw, or choose an object and click where it should stand.
# Layers
Every level has a **ground** to walk on, **objects** that stand in it, and a **background** far away. The keys **1, 2, 3** change between them.
# Quick ways
- **Shift+click** fills an area. **Alt+click** picks up what is under the pointer.
- The ready pieces (slopes, loops, islands, tunnels) can be moved and stretched after they are placed. **M** mirrors them.
- Select an area to copy it, give it another texture, or swap one thing for another.
- **W** shows all levels: drag them into the right order. **Ctrl+F** finds a thing in any level.
- **+ New level** has ready-made layouts for most kinds of games.
# Texts and ways in
Click a placed sign to write what it says, or a door or cave to choose where it leads. Each one you place has its own text and its own way.
# A good level
- Show a new danger alone and safely first. Then make it harder.
- Put coins where the player should go.
- Place a **checkpoint** before the hard part.`],
  ["Tiles", "Tiles", `Tiles are the small squares, 16 × 16 pixels, that the ground is built of.
- **What it does** decides how a tile behaves: solid, a platform to jump up through, ice, ladder, water, dangerous and so on.
- **In front of the player** draws it over everybody who walks past: tall grass, pillars, leaves.
- **Side by side** shows how the tile looks next to itself. Look there for edges that don't fit.
- **Import** cuts a PNG picture into tiles.
Changing a tile changes it everywhere it is used in the game.`],
  ["Sprites", "Sprites", `Sprites are the pictures of everything that moves. A sprite is only the picture: what it does is chosen on the **Objects** page.
- Each picture in the row is a **frame**. Under it you choose which movement it belongs to: standing, walking, jumping, hurt …
- **+ Frame** copies the one you are on, so that you only draw what changes. Two to four walking frames are enough to begin with.
- Draw the figure facing **right**. The game turns it around.
- **Import** takes PNG files, a GIF or a whole sheet, finds the figures in it and suggests what they are. You can also drop the files on the window.
# Drawing for this console
- Use few, clear colours: dark, middle and light of the same colour give shape.
- A dark outline makes figures stand out from the background.`],
  ["Objects", "Objects", `An object is a thing with a picture and a job: hero, enemy, door, spring, coin, platform …
- **What it is** chooses the job. The text below it says what it does, and the settings change with the kind.
- Changing an object changes every copy in all levels. Press **Copy** first if you want another version.
- **What happens** lets you add something when it is touched, hit or beaten, without leaving the page.
- **Mine** keeps a thing for all your games.
# Bosses
Make an object that is a **Boss**. Its **moves** are done in order, over and over: jump, charge, shoot, call for help. Take a ready fight first and change it. Try it at once with the button beside the moves.`],
  ["Rules", "Rules", `Rules make things happen without code. Each has a **when** and one or more **then**.
# Ready rules
1 Press **Ready rules** in the easy editor, or **+ Ready rule** on the **Rules** page.
1 Choose one: a door that opens when the enemies are beaten, a person who wants a thing, a reward, danger in the air.
1 Answer the questions and press **Add the rule**. You can change it afterwards like any other rule.
# Examples
- When **every enemy is beaten**, **remove** the door.
- When **the player touches** the king, **ask a question**.
- When **none are left of** the slimes, **make hidden ones appear:** the bridge.
- When **this many seconds have passed**, **change the music**.
- When **the player beats** the last boss, **win the game**.
# Hidden things
Tick **Hidden** on a thing you have placed, and it waits until a rule makes it appear.
# Your own numbers
Make a number for anything the game should remember: friends saved, fuel, how angry the king is. Rules can change it and look at it, and the **Screen** page can show it.`],
  ["Battles", "Battles", `Battles turn by turn with a team, for adventures seen from above.
1 Tick **This game has turn-based battles**.
1 Make some **moves**: a hit, a fire ball, something that heals.
1 Make **creatures and people**, and give each of them moves.
1 Choose who is in **the team** from the beginning.
1 Put tall grass in a level, or give an enemy fighters on the **Objects** page. Touching it starts the battle.
The starting point **Adventure** and the action **Start a battle** on the **Rules** page are good places to look for more.`],
  ["Screen", "Screen", `What the player sees on top of the game: score, lives, hearts, time, your own words.
- Every kind of level already has a display that fits. You only need this page for your own.
- Press **+ New design**, start from a finished one and drag the pieces. The arrow keys move a piece one step.
- Then choose it on the **Levels** page: **Status bar**, **My own design**.
- Leave one letter free along the edges, since televisions can hide them.`],
  ["Scenes", "Scenes", `Everything around the levels.
- **Pages** show a picture and a text, one after the other: the story, how to play, the ending.
- **Menus** have rows that you name yourself, and each row can do anything a rule can do.
- **Title** is the first thing the player sees: the picture, the rows and the options.
A rule can show pages or a menu in the middle of a level. Pictures can come from the library or from a PNG or JPG of your own.`],
  ["Sound", "Sound", `Short sounds: jumps, hits, coins.
- The buttons under **Give me an idea** make a new sound at every click. Click until you hear a good one, then change it a little.
- **Tone** can also be an FM instrument, or a **recorded sound**: your voice, or a sound file. Recordings take much more room than the others.
- Choose where each sound is used on the **Game** and **Objects** pages.`],
  ["Music", "Music", `A song has **parts** that are played in the order you choose. Each part has a melody, a harmony, a bass and drums.
- Click to add a note, drag to make it longer, click it again to remove it.
- Choose a scale, and the notes that fit are lighter. Then hardly anything sounds wrong.
- Start with drums and bass, and put the melody on top.
- Copy a part and change the end of it: the song gets longer without getting dull.
Choose the song for a level on the **Levels** page, and the title music on the **Game** page.`],
  ["Game", "Game", `What is true for the whole game: title, letters, lives, how kind the jumps are, a second player, saving and the usual sounds.
- **Jump late** and **Jump early** make a jumping game feel fair. Leave them on.
- **Save the game** keeps the player's place, and the title gets a **Continue** row.
- **A second player can join** lets a friend play along with the second controller, or the keyboard.`],
  ["Code", "Code", `Only if you want to. Everything else works without it.
- Write your own C code, or add files of C and 68000 assembly.
- The words above the box can be clicked to put them in the code.
- You can change the engine itself for this one game, and always restore the original.
# Is it fast?
Yes. All games become machine code for the 68000 when they are built, whether you write code or not. The heaviest parts of the engine are written by hand in assembly.`],
  ["Test and fix", "", `Press **▶ Play**, then **Test mode** (or **Q**).
- It shows hit boxes, solid parts and the path of the hero.
- **P** pauses, **N** goes one picture ahead, **O** is slow motion. Hold **R** to go back in time.
- **1** saves the spot, **2** goes back to it.
# Something is wrong?
- **Problem: click to read** at the bottom says why the game can't be built.
- **Tips** at the bottom lists things you may have forgotten, such as a level without a goal.
- A thing doesn't show: is it marked **Hidden**, or behind a tile that is drawn in front?
- Nothing happens with a rule: is it for the right level and the right object?
- Too slow or flickering: use fewer moving things close to each other.`],
  ["Save and share", "", `- The **project** is saved by itself in the projects folder. Copy that file now and then to keep it safe.
- **Build ROM** makes a .bin file for emulators and flash cartridges. The project is inside it, so the ROM can be opened here again. Anyone you give the ROM to can open it too.
- **Save as PC game** makes one .exe for Windows that needs no emulator. Nobody can open your project from it. Windows may warn about a program from an unknown maker.
- **Packs** are files with your own things and backgrounds, for others to use in their games.
Only share pictures, music and sounds that you have made yourself or may pass on.`],
  ["Keys", "", `# Everywhere
- **F1** this guide · **F5** play · **Esc** stop playing
- **Ctrl+Z** undo · **Ctrl+Y** redo · **Ctrl+S** save now
# While playing
- **Arrows** move · **Z** is A · **X** is B · **C** is C · **Enter** is Start
- Player 2: **W A S D** move · **F G H** are A, B and C · **T** is Start
- **Q** test mode
# Building levels
- **Space** or the middle button moves the view · **Home** goes to the player · **Page Up** and **Page Down** zoom
- **M** mirrors a piece · **Delete** removes what is selected · **W** shows all levels
- In **Easy**: **E** eraser · **P** play from the pointer
- In **Advanced**: **B** draw · **R** box · **G** fill · **S** select · **E** erase · **I** pick · **1 2 3** layers · **Ctrl+C**, **Ctrl+V** copy and paste · **Ctrl+F** find · **Tab** hides the sides`]];

/* what the tabs are for, and the tips: shown until they are closed */
const TAB_HELP = {Game: "Title, lives, music and other things for the whole game", Levels: "Build the levels", Tiles: "Draw the squares the ground is built of", Sprites: "Draw and animate figures and things",
  Objects: "What each thing is and does: heroes, enemies, doors, bosses", Rules: "When this happens, do that. No code", Battles: "Fights turn by turn with a team", Screen: "Score, lives and hearts on the picture",
  Scenes: "Story pages, menus and the title", Sound: "Make or record sounds", Music: "Write songs", Code: "Your own C code, if you want it"};
const TIPS = {Easy: "Pick something on the shelf and draw it in the level. The right mouse button erases. Point at a place and press **P** to play from there.",
  Game: "Settings for the whole game. Start with the title and the number of lives.", Levels: "Choose a tile or an object and draw. **Shift+click** fills an area, and the right mouse button erases.",
  Tiles: "**What it does** makes a tile solid, slippery or dangerous. A change shows everywhere the tile is used.", Sprites: "Draw it facing right. **+ Frame** copies the picture, so that you only draw what changes.",
  Objects: "A change here changes every copy in all levels. Press **Copy** first to make another version.", Rules: "Choose a **when** and a **then**, or start from **+ Ready rule**. Hidden things can be made to appear.",
  Battles: "Tick the box to begin. Then make moves, creatures and a team, in that order.", Screen: "Ready displays are already there. Make a design only if you want your own.",
  Scenes: "**Pages** tell the story, **Menus** let the player choose, **Title** comes first.", Sound: "Click an idea until you hear a good sound, then change it a little.",
  Music: "Click to add a note and drag to make it longer. Start with drums and bass.", Code: "You don't need this page. Everything else works without code."};
const bold = t => t.split("**").map((q, i) => i % 2 ? h("b", {}, q) : q);
let tipsSeen = [];
try { tipsSeen = JSON.parse(localStorage.tips || "[]"); } catch (e) { /* start again */ }
const keepTips = () => localStorage.tips = JSON.stringify(tipsSeen);

function guideText(t) {
  const out = [];
  for (const line of t.split("\n")) {
    const k = {"#": "h3", "1": "ol", "-": "ul"}[line.slice(0, 2).trim()];
    if (!k) out.push(h("p", {}, bold(line)));
    else if (k === "h3") out.push(h("h3", {}, line.slice(2)));
    else { if (out.at(-1)?.localName !== k) out.push(h(k, {})); out.at(-1).append(h("li", {}, bold(line.slice(2)))); }
  }
  return out;
}
function guide(name) {
  if (document.querySelector("dialog[open]")) return;
  let at = Math.max(0, GUIDE.findIndex(([t]) => t === name)), d;
  const list = h("nav", {class: "guidelist", "aria-label": "Pages of the guide"}), body = h("div", {class: "guidetext", tabIndex: 0});
  const go = tab => {
    d.done();
    if (game) stopGame();
    if (easy.on && !["Game", "Levels"].includes(tab)) { easyMode(false); toast("This page is in Advanced. Press Easy at the top to go back."); }
    TAB = tab; render();
  };
  const show = i => {
    at = i; const [title, tab, words] = GUIDE[i];
    list.replaceChildren(...GUIDE.map(([t], n) => btn(t, () => show(n), {class: "item" + (n === i ? " on" : ""), "aria-current": n === i ? "page" : undefined})));
    body.replaceChildren(h("h2", {}, title), ...guideText(words), h("div", {class: "row"}, P && tab ? btn("Open the page " + tab, () => go(tab)) : "", h("span", {class: "grow"}), GUIDE[i + 1] ? btn("Next: " + GUIDE[i + 1][0] + " →", () => { show(i + 1); body.focus(); }) : ""));
    body.scrollTop = 0;
    list.children[i].scrollIntoView({block: "nearest", inline: "nearest"});
  };
  d = dialog("Guide", h("div", {class: "guide"}, list, body), [["Show all tips again", () => { tipsSeen = []; keepTips(); drawTip(); toast("The tips are back at the top of each page."); }], ["Close", null, "go"]]);
  d.classList.add("guidebox"); show(at);
}
function drawTip() {
  const box = document.getElementById("tip"), key = easy.on ? TAB === "Levels" ? "Easy" : TAB : TAB, hide = !P || game || !TIPS[key] || tipsSeen.includes(key);
  box.replaceChildren(...hide ? [] : [h("span", {class: "grow"}, h("b", {}, "Tip "), bold(TIPS[key])),
    btn("Read more", () => guide(key === "Easy" ? "Your first game" : key), {class: "small"}), btn("Got it", () => { tipsSeen.push(key); keepTips(); drawTip(); }, {class: "small", help: "Hides this tip. You can get the tips back in the guide."})]);
}
addEventListener("keydown", e => { if (e.key === "F1") { e.preventDefault(); guide(P ? easy.on ? "" : TAB : ""); } });
