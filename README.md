# Deep Pockets

Everything you own in GTA VI, on one screen: weapons, clothes, items, Loadouts and your collection, for Jason and for Lucia.

![The Weapons tab](docs/img/weapons.jpg)

- **Only what's yours.** Every gun, every piece of clothing, every item you own or have found. Nothing else is shown.
- **No trip to the trunk.** Carry a gun, put it away, change clothes or use an item where you stand, on foot or in a parked car.
- **A real picture of everything.** Every cap, shirt, ring, snack and note, made from your own copy of the game, on your own PC.
- **See it on you.** In Clothes the camera stands in front of your character and moves to the hat, the watch or the shoes you pick.
- **Dress the other one.** When Jason or Lucia is with you, pick them at the top right: the camera turns to them, and you change their
  clothes or put a Loadout on them without switching.
- **The world stands still** while the screen is open, clock included, and your controller only works the screen. One switch in the
  settings lets the world go on.
- **Quick row:** hold **N** (or **RB + up**) anywhere in the game to put on a Loadout without opening the screen.
- **Loadouts.** Clothes and guns saved together, as many as you like, put on in one press.
- **Give and take.** Hand Zombix or cigarettes to the other one and back. It tells you what each of them can hold.
- **Search, sort, filters, colours, favourites, drag and drop, double click, Undo.**
- **Guns on your back stay unseen**, for you and for the police. You can switch that off.
- **The game's own look:** its icons, its names, its language.

| | |
|---|---|
| ![Clothes](docs/img/clothes.jpg) | ![Loadouts](docs/img/loadouts.jpg) |
| ![Items](docs/img/items.jpg) | ![The quick row](docs/img/quick.jpg) |

## What you need
Deep Pockets is a plugin. It doesn't start by itself.

| | |
|---|---|
| **GTA VI, Xbox Series version 1.0.2.1** | On any other version the mod switches itself off and says so in the log. |
| **A PC layer that runs it** | Tested on AMER 5.2.5, a build of [larp](https://github.com/larpcity/larp). Others that run ViceHook may work, but weren't tested. |
| **[ViceHook](https://github.com/0x000NULL/vicehook)** (free) | The loader that starts the mod. Tested with 0.3.4. |

**Already using [Kerosene](https://github.com/ACDevkit/Kerosene)? Then you have ViceHook.** Kerosene itself isn't needed, but the two work side by side.

For offline story mode only.

## Install
1. **Close the game.**
2. **Get ViceHook, the loader.** Look for `ViceHook.dll` in your layer's `mods` folder. If it's there, go to step 3. If not:

   **[⬇ Download ViceHook](https://github.com/0x000NULL/vicehook/releases/latest)** (take `ViceHook-...-windows-x64.zip`), unzip it and run `install.bat`.
3. **Get Deep Pockets:**

   **[⬇ Download Deep Pockets](https://github.com/tv7/DeepPockets/releases/latest)** and unzip it.
4. **From the zip's `mods` folder, copy `DeepPockets.asi` and the `DeepPockets` folder** into your `mods` folder, right next to `ViceHook.dll`:

   ```
   your larp or AMER folder
   ├─ bin
   │  └─ larp.exe
   └─ mods
      ├─ ViceHook.dll                    the loader
      ├─ DeepPockets.asi                 this mod
      └─ DeepPockets
         └─ DeepPocketsPictures.exe      makes the pictures
   ```
5. **Start the game** and load your save. Tap **N**, or press **RB + down** on a controller.

**Coming from One Wheel?** This mod takes its place. Delete `OneWheel.asi`, but leave `OneWheel.ini` for the first start: your Loadouts move over.

**Update:** close the game and replace `DeepPockets.asi` and the `DeepPockets` folder. Your Loadouts and favourites stay.
**Remove:** close the game and delete `DeepPockets.asi`, `DeepPockets.ini` and the `DeepPockets` folder.

## It doesn't work?
Open `ViceHook.log` in the `mods` folder and look for `DeepPockets`.

| What you see | What to do |
|---|---|
| There is no `ViceHook.log` | ViceHook isn't running. Repeat step 2. |
| The log doesn't mention DeepPockets | `DeepPockets.asi` is in another folder than `ViceHook.dll`. |
| `[DeepPockets] off: ...` | Your game isn't version 1.0.2.1. |
| `[DeepPockets] ready`, but N does nothing | It waits during cutscenes, arrests and loading screens. Click once in the game window. |
| Plain icons instead of pictures | Look for `no new pictures:` in the log. It says what is missing, most often `DeepPocketsPictures.exe` in `mods/DeepPockets`. |

## Keys
| | Keyboard and mouse | Controller |
|---|---|---|
| Open, close | Tap **N** | **RB + down**, **B** |
| Quick row of Loadouts | Hold **N**, let go to put one on | **RB + up**, then **A** |
| Another tab | **Q** **E**, or **1** to **5** | **LB** **RB** |
| Another filter | **[** **]** | **LT** **RT** |
| Move | Arrow keys or **WASD** | D-pad or left stick |
| Do it: carry, wear, use | **Enter** or double click | **A** |
| Second action: put away, give | **X** | **X** |
| More actions | **M** or right click | Hold **A** |
| Favourite | **F** | **Y** |
| Undo | **U** | Press the left stick |
| Search | **/** and type | Press the right stick, then pick it |
| Jason or Lucia | **C**, or click them at the top right | **View** |
| Turn your character | Drag with the mouse | Right stick |
| Rename a Loadout | **R** | **Y** |
| Change what's in a Loadout | **X**, or click a place in it | **X** |

With the mouse you can also drag: a gun onto a place, a thing off you, an item onto Lucia, a shirt onto a Loadout.

The cog at the top right holds the settings: size of the cards, names on them, hiding guns on your back, whether the world stands still while it's open, button pictures.

## Good to know
- **Nothing gets lost.** A gun you put away goes to your storage with its bullets and attachments. Undo takes back a change.
  Only **Use** and **Drop** are final, and Drop says so before you do it.
- What you wear and which handguns you carry come back when you load your save. Long guns go back to your storage on a load: the game does that itself.
- **The pictures.** The game has no picture of each piece of clothing, food or note. So the first time you open the screen,
  `DeepPocketsPictures.exe` reads the models and textures of the things you own from your own game folder and draws them, quietly,
  in the background. They appear within a minute and are kept in `mods/DeepPockets/pictures`. The download contains no picture
  or model of the game: only the program and a list of numbers that says which model belongs to which item.
  It finds the game through AMER's `game-dir.txt`. If yours is elsewhere, put a `game-dir.txt` with the game folder in `mods/DeepPockets`.
- In the water you can look at everything, but changing clothes or guns waits until you're out. The screen closes for cutscenes,
  arrests and loading screens, and stays closed until they are over.
- Some pieces don't go together, by the game's own rules. Then the mod takes the other one off, or tells you.
- You can look at the other person's things, but you change clothes and guns only for the one you play.
- A hint of the game itself can shine through at the bottom right while you hold a special tool.
- Everything is kept in `DeepPockets.ini` beside the mod. The game's files are never touched.

## Found something wrong?
[Open an issue](https://github.com/tv7/DeepPockets/issues/new) and say what you pressed, keyboard or controller, and what happened. A screenshot and
`ViceHook.log` from the `mods` folder help a lot.

## Build
Visual Studio 2022, then `sh build.sh` in Git Bash. It also runs the tests. The picture maker: Rust, then `cargo build --release` in `pictures`.
How it works inside: [docs/design.md](docs/design.md). Why it looks like this: [docs/research.md](docs/research.md).

## Credits and licence
MIT, see [LICENSE](LICENSE). Built on ViceHook, and with parts of Kerosene and a method from VISE:
[THIRD_PARTY.md](THIRD_PARTY.md). Contains no game files. Not connected to Rockstar Games or Take-Two.
