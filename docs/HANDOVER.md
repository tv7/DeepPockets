# Deep Pockets: where it stands (2026-12-30)

1.7.1 is released (Vodka Continued's native renderer, whole-look Loadouts; 1.7.0: own keys; 1.6.0: VODKA, PlayStation controllers): github.com/tv7/DeepPockets. It takes the place of One Wheel. Everything in the README was tried in the game.

**Build and try:** `sh build.sh`; the picture maker: `cargo build --release` in `pictures`. On the author's PC `lab/dp.sh` builds,
installs and reloads it in the running game (`lab/` isn't in the repo). The recipes are made with `lab/recipe-src` (see HOW.txt there).
**Rules:** show only what Jason or Lucia own or have found. Never touch the game's own files. Never put pictures or models of the
game in this repo: the picture maker makes them on each player's PC from their own game.

## Tried in the game
All tabs, filters, sorting, search, favourites, colours, settings; keyboard, mouse (drag, double click, right click), controller; wear,
take off, undo, Loadouts (save, change, copy, rename, delete), carry and put away guns, use, give, take, drop; Jason and Lucia; on
foot, on a motorbike, in a car; crouching; pausing with the screen open; cold start; clothes and handguns after a restart.
1.1.0: a first start with no pictures at all (134 made in 16 s while playing, shown as they come, no stutter); Collection pictures;
swimming (screen opens, changes say "Not while swimming"); police shooting at you with the screen open; a loading screen.
1.2.0: the world stands still (SET_TIME_SCALE 0: GET_FRAME_TIME reads 0.0003; it runs again while a change is made, and the
camera glides on the real clock); dressing Jason beside Lucia (one piece, a Loadout, both undone): the other one's ped
(`_GET_PERSCHAR_PED_INDEX`) has an inventory of its own, so the same dressing works on it; smaller cards leave room on the left.
The other one is often a companion who follows you: taking that ped away (`_FORCE_DESPAWN_PERSCHAR`) makes the game send a text
("Where you at?") and spawn them again. Deep Pockets never spawns or removes them: it only dresses them when they are there.
1.3.0: the controller is the screen's alone (`padblock.cpp`: larp reads pads through SDL3's `SDL_GetGamepadButton`/`Axis`, which
start with a jump already, and Xbox pads through its import of `XInputGetState`; calls from ViceHook still see the real pad).
Tried with a virtual pad: right stick turns the camera with the screen shut, not with it open; the d-pad still walks the cards.
The clock stops too (`PAUSE_CLOCK`, unless a mission had stopped it). **Never `SET_GAME_PAUSED`:** it stops every plugin's script,
ours too, so nothing can un-pause it again (the game had to be restarted). Another window over the game: nothing is drawn,
because ViceHook hides the words then. Jason and Lucia stay at the top left (preferred in testing), with C or View beside them.
1.4.0: the world goes on again (stopping it looked rough in play: as it had to run for each change; the cinematic camera ignored it).
The time scale and the clock are left alone; `tidy()` still un-pauses a clock that 1.3 stopped. The controller stays the screen's.
Safety instead (`game::danger`): the screen won't open, and closes at once, while swimming, falling (or parachuting, ragdoll),
climbing, in a car above 2 m/s, or when health drops. The quick row is allowed in the water and while climbing, not falling or
driving. Tried: health 140 -> 125 closes it ("Closed: you are hurt"); in the water N says "Not while swimming", and the quick row
put Loadout 2 on while swimming. No slow motion for the quick row either: it should be quick.
1.5.0: watch faces. A watch's face is printed in its colour map, but the model's own face points at a plain spot: the game
shows the face on the glass (the only shader named 0x1F747353, watches only). The picture maker lays the printed face onto
that glass (`face()` in pictures/src/draw.rs) with two hands at ten past ten (not on the digital ones). Where each face sits
is in tools/watch_faces.py (run it on recipes.json.gz after making the recipes again): found from the blue of each mask, the
rest from the sister model with the same layout, all 23 checked by eye. Pictures made before are removed at the first start
(photos.cpp `renew`, pictures/edition.txt = 2) and made again; a picture the game has open can't be removed, so it waits for
the next start. A first start (no pictures folder) only writes the mark: tried from empty, 136 pictures in 13 s at the first open, watch faces included.

## Not tried
- A real arrest: an officer told to arrest Jason (TASK_ARREST_PED) shot at him instead, and Kerosene's Never Wanted is on in the
  author's game. The arrest check (`IS_PLAYER_BEING_ARRESTED`) is in, as in 1.0.0.
- A mission cutscene: none could be started from a script. `_IS_CUTSCENE_PLAYING` reads 1 in the opening scene after a load, and
  then the screen stays shut.
- Another PC layer than AMER.

## Not in it, on purpose
- Giving guns to the other one, and car trunks as separate places: a put-away gun goes to the storage.
- A notice when a mission changed your guns.
- Some cards have no model of their own in the game (STAKS cards without a model, some memberships): plain card or icon.


## Logo (2026-12-18)
- `docs/img/logo.png` (1280 wide, README and wiki), `icon.png` (512 square, DP mark only), `social.png` (1280x640, repo share picture).
- Made from a ChatGPT drawing; the suitcase handles were removed and the resolution raised with FLUX.2 Klein 4B on the local PC (ComfyUI). The 2560 px master and the scripts are in `lab/art/dp4/` (not in git).
- 2026-12-18: tested on official ViceHook 0.10.0 (with ViceMenu and Kerosene 0.11.1 beside it): loads, all tabs, Lucia, quick row work. Log in lab/vh010/.

## VODKA (2026-12-19)
- Runs on VODKA 0.8.1 through VISE 0.9.0's ViceHook bridge (VISE's `ViceHook.dll`, loads `plugins/DeepPockets.asi`; log in
  `vise.log` beside `vodka.exe`). Test copy: Downloads/vodka-0.8.1/app, started by its `start-gta6.cmd` (VODKA's AppData saves,
  `LARP_LAZY_PIPELINES=1`, else 102k shaders first). Backup of VODKA data: G:/GameSaveBackups/VODKA-data-2026-12-19-before-0.8.1-dp-test.
- Two changes: the picture maker finds the game from the file the game was mapped from (or VODKA's launcher-config.json);
  SDL 3.4 starts its calls with `jmp [rip+x]` (its own table), so `padblock` swaps that pointer; `vise_core.dll` may read the real pad.
- Tried there: open, all tabs, 126 pictures in 17 s, wear/take off/undo with the camera, Loadouts, right stick kept from the game
  while open (0 vs ~55k pixels changed), d-pad still walks the cards.
- Not yet: the same build on AMER again (the old `E9` path is unchanged), PlayStation pads under VODKA (its own HID reader, not
  SDL, by default: those aren't kept from the game), Lucia and the quick row there.

## Controllers and the mouse (1.6.0, 2026-12-19)
- **Every pad:** `gipad`/`gistub` put a stub in the game's own GameInput reading table (vtable slot 22, GetGamepadState), as
  Kerosene's `pads.cpp` does. It filters for a time window renewed every frame (lapses by itself 0.4 s after), and Deep Pockets
  reads the real pad below it, so a PlayStation pad the layer reads itself (its HID reader; ViceHook doesn't see it) works too.
  Tried with the owner's GameSir Cyclone 2 in Xbox and DS4 mode, on AMER and VODKA. Kerosene's own stub chains on top: fine.
- **PlayStation names:** `gipad::sony()` looks for a Sony HID device (VID 054C) every 3 s; the hints show ✕ ○ □ △, L1, Share/Create.
- **AMER and PlayStation:** `dualsense = 0` in `G:/amer/launcher-config.ini` made the game ignore a DS4 completely; it's 1 now.
- **The mouse:** larp and VODKA turn the camera themselves with raw mouse counts (GetRawInputData, the exe's import). padblock
  zeroes the movement of those reports while the screen is open. Blocking WM_MOUSEMOVE in the low-level hook did nothing.
- **Known, left as is (owner's choice):** on AMER, if the game got the focus back without a click (Alt+Tab), Windows' pointer
  shows next to ours while the screen is open: AMER hides it only once a click captures the mouse, and the screen eats clicks.
- **Items:** an item's actions get their keys by their order: Enter/A, X/X, T/hold X (Take from Lucia had none).

## Own keys (1.7.0, 2026-12-19)
- `src/keys.cpp` (tested): every action's key and button, ini lines `key <id> <name>` / `pad <id> <name>`, swaps so two never
  share one. Inside the mod a key is read by what it means (`keys::meaning`: the action's usual key as its code), so the
  menu's switch statements are unchanged; a key whose action moved elsewhere does nothing. Buttons the same (`meaningPad`);
  the open combo (`hold`, `open`, `quick`) is read from the raw buttons.
- Settings > Keys / Controller buttons (`keysPage`, `takeBinding`): pick, then the next key or button; Esc, a click or
  10 s leaves it. Arrows, Enter, Space, Esc, Backspace, Tab can't be chosen (they always work); the d-pad not on the screen.
- Tried on AMER and VODKA: ini `key open F7`, swapping in the page, hold LB, reset. Owner tried with the Cyclone 2 on VODKA.

## Next time (open points, 2026-12-19)
- **aVIary** (mod manager, github.com/CrumbleCode/aVIary-registry, `mods/deep-pockets.json`) lists the mod; its hourly bot
  adds new GitHub releases for a curator. Its rules install to `{mods}/`, which on VODKA is `vodka.exe`'s own `mods` folder, but
  VISE loads ViceHook mods from `plugins`: through aVIary it likely doesn't start on VODKA. Owner decided (2026-12-19)
  not to raise it: GitHub is the main download for players. Don't bring it up again unless asked.
- Player replies: a player used N for Leonida Map; told to use `key open F7` (1.7.0).
- Test installs: AMER at G:/amer (mods/DeepPockets.ini has the usual keys), VODKA 0.8.1 at Downloads/vodka-0.8.1/app
  (start with the scratch vstart.ps1 or start-gta6.cmd; plugins/ has DeepPockets 1.7.0).


## Vodka Continued 1.1.4, native renderer (1.7.1, 2026-12-30)
- Its `larp.exe` is the same game build with a bigger image (0B073000, not 0B06D000), so `metaped.cpp` said "needs game build
  1.0.2.1" and no clothes worked. The size check is gone, as in Kerosene 0.15.5; the ped pool's address is checked by an
  instruction that reads it instead. All 17 routines were compared with the running game: the same.
- Mouse and Xbox pads are read in `hustler_game.dll` beside the exe: `padblock` looks there too (`layerSlot`), and also covers
  `GetRawInputBuffer`.
- No GameInput there: `gipad` filters the game's own pad objects (table slot 2, after the update at +0x7A4150). Kerosene puts its
  filter there once and gives up if another mod's is in first, so ours goes in only while something is kept from the game,
  never in the first 10 s, and comes out again.
- ViceHook 0.38 reads PlayStation pads itself. Its reading and the game's, put together, made a quick tap two presses
  (R1 skipped a tab): `gistub::OneReader` follows one of them at a time. Owner tried it with the Cyclone 2 in DS4 mode.
- Not tried with 1.7.1: Vodka Continued's Legacy renderer, AMER, VODKA.
- Loadouts keep the whole body (`Loadout::look`, ini line `looks`) when it wears pieces the wardrobe doesn't list as worn
  (put on by Kerosene); `act::dressAs` puts it back in rounds: missing pieces first, then the extra ones off.
- Changing clothes works there (owner, in game). Installed and reloaded live beside Kerosene 0.15.5 on ViceHook 0.3.4. Then restarted on ViceHook 0.38.0: no issues (owner).
