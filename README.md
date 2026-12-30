<h1 align="center"><img src="docs/img/logo.png" alt="Deep Pockets" width="640"></h1>

Everything you own in GTA VI, on one screen: weapons, clothes, items, Loadouts and your collection, for Jason and for Lucia.

**[⬇ Download](https://github.com/tv7/DeepPockets/releases/latest)** · **[Install in 5 steps](#install)** · **[Wiki](https://github.com/tv7/DeepPockets/wiki)** · **[Report a problem](https://github.com/tv7/DeepPockets/issues/new)**

![The Weapons tab](docs/img/weapons.jpg)

- **Only what's yours.** Every gun, piece of clothing and item you own or have found. Nothing else.
- **No trip to the trunk.** Carry a gun, put it away, change clothes or use an item where you stand.
- **A real picture of everything**, watch faces included, made from your own copy of the game on your own PC.
- **See it on you.** In Clothes the camera moves to the hat, the watch or the shoes you pick.
- **Jason and Lucia, one press apart.** When the other one is with you, dress them too, without switching.
- **Loadouts.** Clothes and guns saved together, put on in one press. Hold **N** anywhere in the game for the quick row.
- **Safe.** While it's open your controller only works the screen. It won't open, and closes at once, while you swim, fall,
  climb or drive, and when you get hurt.
- **Search, sort, filters, colours, favourites, drag and drop, Undo.** Guns on your back stay out of sight.
- **The game's own look:** its icons, its names, its language.

| | |
|---|---|
| ![Clothes: the camera on the watch you pick](docs/img/clothes.jpg) | ![Loadouts](docs/img/loadouts.jpg) |
| ![Items](docs/img/items.jpg) | ![The quick row, without opening the screen](docs/img/quick.jpg) |

## What you need
| | |
|---|---|
| **GTA VI, Xbox Series version 1.0.2.1** | On any other version the mod switches itself off and says so in the log. |
| **A PC layer that runs it** | Tested on AMER 5.2.5 (a build of [larp](https://github.com/larpcity/larp)) and [VODKA](https://github.com/skuza-oss/vodka) 0.8.1; 1.7.1 also on Vodka Continued 1.1.4 with its Native renderer. |
| **A loader** (free) | On AMER, larp and Vodka Continued: [ViceHook](https://github.com/0x000NULL/vicehook), tested with 0.38.0, 0.10.0 and 0.3.4. Already using [Kerosene](https://github.com/ACDevkit/Kerosene)? Then you have it. On VODKA: [VISE](https://github.com/letilav0/VISE), tested with 0.9.0. |

For offline story mode only.

## Install on AMER or larp
1. **Close the game.**
2. **Look for `ViceHook.dll`** in your layer's `mods` folder. Not there? **[Download ViceHook](https://github.com/0x000NULL/vicehook/releases/latest)**
   (`ViceHook-...-windows-x64.zip`), unzip it and run `install.bat`.
3. **[Download Deep Pockets](https://github.com/tv7/DeepPockets/releases/latest)** and unzip it.
4. **Copy what's in the zip's `mods` folder** (`DeepPockets.asi` and the `DeepPockets` folder) into your `mods` folder, next to `ViceHook.dll`:
   ```
   mods
   ├─ ViceHook.dll                    the loader
   ├─ DeepPockets.asi                 this mod
   └─ DeepPockets
      └─ DeepPocketsPictures.exe      makes the pictures
   ```
5. **Start the game**, load your save and tap **N** (controller: **RB + down**).

## Install on VODKA
1. **Close the game.**
2. **Get VISE.** In the VODKA launcher, open **Mods → VISE** and install it there. Or [download VISE](https://github.com/letilav0/VISE/releases/latest)
   (`VISE-Runner-Bundle-...-windows-x64.zip`), unzip it and run `Install-VISE.cmd`.
3. **[Download Deep Pockets](https://github.com/tv7/DeepPockets/releases/latest)** and unzip it.
4. **Copy what's in the zip's `mods` folder** (`DeepPockets.asi` and the `DeepPockets` folder) into VISE's **`plugins`** folder, next to `vodka.exe`.
   Not into VODKA's own `mods` folder:
   ```
   your VODKA folder
   ├─ vodka.exe
   ├─ ViceHook.dll                    VISE's bridge for ViceHook mods
   ├─ vise_core.dll                   VISE
   └─ plugins
      ├─ DeepPockets.asi              this mod
      └─ DeepPockets
         └─ DeepPocketsPictures.exe   makes the pictures
   ```
5. **Start the game** with **Play**, load your save and tap **N** (controller: **RB + down**).

**Vodka Continued:** put `ViceHook.dll`, `DeepPockets.asi` and the `DeepPockets` folder into the `mods` folder next to
`vodka-continued.exe`. It loads them by itself; the log is `mods\ViceHook.log`.

The first time you open it, the pictures of everything you own are made in the background: about 15 seconds.

**Update:** close the game and copy the new files over the old ones. Your Loadouts, favourites and pictures stay.
**Remove:** delete `DeepPockets.asi`, `DeepPockets.ini` and the `DeepPockets` folder.

## Controllers
Xbox and PlayStation controllers (DualShock 4, DualSense) both work. While the screen is open it has the controller to itself:
the camera and your character stay still. With a PlayStation controller the hints show its buttons (✕ ○ □ △, L1, R1).

- **AMER:** turn on PlayStation controller support in the AMER launcher (`dualsense = 1` in `launcher-config.ini`). With it off,
  the game doesn't see a PlayStation controller at all.
- **VODKA:** nothing to set.
- Connect the controller, in the mode you want to use, before you start the game.

## Keys
| | Keyboard and mouse | Controller |
|---|---|---|
| Open, close | Tap **N** | **RB + down**, **B** |
| Quick row of Loadouts | Hold **N**, let go to put one on | **RB + up**, then **A** |
| Another tab | **Q** **E**, or **1** to **5** | **LB** **RB** |
| Jason or Lucia | **C**, or click them | **View** |
| Do it: carry, wear, use | **Enter** or double click | **A** |
| Second action, more actions | **X**, **M** or right click | **X**, hold **A** |
| Third action (take it from Lucia) | **T** | Hold **X** |
| Favourite, Undo, Search | **F**, **U**, **/** | **Y**, left stick, right stick |

On a PlayStation controller: R1 for RB, ○ for B, ✕ for A, □ for X, △ for Y, Share for View.
All keys, the settings and the mouse: **[Controls on the wiki](https://github.com/tv7/DeepPockets/wiki/Controls)**.

### Your own keys
Every key and button above can be changed, so it doesn't clash with another mod:
- **In the game:** the cog at the top right → **Keys** or **Controller buttons**. Pick one and press the new key. If another
  action has it, the two swap.
- **Before starting the game:** open `DeepPockets.ini` next to the mod. If it has a line `key open N`, change the N, for example
  to `key open F7`; if not, add that line. `pad hold LB` opens it with LB + down. More on the wiki: **[Your own keys](https://github.com/tv7/DeepPockets/wiki/Controls#your-own-keys)**.

The arrows, Enter, Space, Esc, Backspace and Tab always keep their job, and the d-pad always moves.

## It doesn't work?
Open the log and look for `DeepPockets`: `ViceHook.log` in the `mods` folder, or on VODKA `vise.log` next to `vodka.exe`.

| What you see | What to do |
|---|---|
| There is no `ViceHook.log` (or `vise.log`) | The loader isn't running. Repeat step 2. |
| The log doesn't mention DeepPockets | `DeepPockets.asi` is in the wrong folder: next to `ViceHook.dll`, or on VODKA in `plugins`. |
| `[DeepPockets] off: ...` | Your game isn't version 1.0.2.1. |
| `[DeepPockets] ready`, but N does nothing | Click once in the game window. It also waits during cutscenes, arrests and loading screens. |
| Plain icons instead of pictures | Look for `no new pictures:` in the log: it says what's missing. |

More on the **[Troubleshooting](https://github.com/tv7/DeepPockets/wiki/Troubleshooting)** page. Still stuck?
**[Open an issue](https://github.com/tv7/DeepPockets/issues/new)**: say what you pressed and what happened, and add the log.

## For developers
Visual Studio 2022, then `sh build.sh` in Git Bash (it runs the tests too). The picture maker is Rust: `cargo build --release` in `pictures`.
How it works: [docs/design.md](docs/design.md) and the **[For developers](https://github.com/tv7/DeepPockets/wiki/For-developers)** page.

## Credits and licence
MIT, see [LICENSE](LICENSE). Built on ViceHook, with parts of Kerosene and a method from VISE: [THIRD_PARTY.md](THIRD_PARTY.md).
Contains no game files. Not connected to Rockstar Games or Take-Two.
Logo: [docs/img/logo.png](docs/img/logo.png), with a square [icon](docs/img/icon.png) and a [share picture](docs/img/social.png).
