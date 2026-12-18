# How Deep Pockets works

One plugin, two scripts: **main** draws the screen and reads your hands every frame, **worker** does what takes a moment
(changing clothes, moving guns), one job after another. The screen never waits for the game.

| File | What it does |
|---|---|
| `core` | Rules without the game: changes of clothes, Loadouts, sorting, searching, the settings file. Covered by `tests`. |
| `bag` | Reads the save's item tree: what Jason and Lucia own, carry, wear and have found. |
| `db` | Names, words and pictures of a thing, from the game's own item database, in your language. |
| `act` | Wear, carry, put away, use, give, drop. Each returns a plain sentence when the game refuses. |
| `game` | The steps in the game behind `act`. |
| `cam` | The camera in front of your character. |
| `ui`, `ui_draw`, `ui_input` | The screen. A page of 1280 x 720, whatever your screen is. |
| `art`, `steady`, `refill` | The game's own pictures, anywhere on the screen, without flicker. |
| `mouse` | Mouse and keyboard while the screen is open. A keyboard hook, because asking once a frame loses quick taps. |
| `hide` | Guns on your back unseen. |
| `photos` | Pictures of the things the game has none of: starts `DeepPocketsPictures.exe` (in `mods/DeepPockets`) with a list of the things you own, shows each PNG as it arrives. |
| `pictures/` | The picture maker, in Rust: reads archives with vicerpf-core and textures with bcpack-rs from your own game folder, draws each model itself (3 lights, a shadow, normal maps), writes 256 x 256 PNGs. `recipes.json.gz` says which model, textures and colours belong to an item: numbers only. |
| `data/` | Item kinds, gun numbers and part names, made with `tools/make_tables.py`. |

## Things we learned in the game
- **Wearing** is a flag on the item, plus dressing the body (`metaped`, from Kerosene). But after a load the game dresses Jason and
  Lucia from an outfit it keeps apart from those flags. So every change ends with `remember()`: copy the outfit of the body into an
  outfit list, store that as the character's active outfit. Without it yesterday's clothes come back.
- **Layers:** hoodie and shirt, or dress and trousers, can refuse each other. Pieces of one zone of the body go off together and
  300 ms before the new one goes on; sooner and the game still counts the old one.
- **Limits** (5 Zombix, 3 adrenaline, 40 cigarettes) come from the game per item. They are asked, not written down here.
- **Guns** move with the same list the trunk hands the game. Two long guns and two handguns is the game's limit.
- The overlay lies above the game's pictures, so a dark veil over a game picture is drawn by the game, not by the overlay.
- While the game is paused, scripts rest. The screen is simply back afterwards.
- **Pictures:** the mod writes `pictures/want.txt` (one item code a line) and starts the maker below normal priority, never two at
  once, at most every 5 s. Each thing is asked for once a session. The maker writes `X.part` and renames it, so a half picture is
  never read. The mod looks for a missing picture twice a second while the maker runs. 136 pictures: 13 s with the game running, from an empty start.
- **Stepping aside:** `ANIMSCENE::_IS_CUTSCENE_PLAYING` (true in the opening scene after a load), being arrested, dead or dying, a
  black screen, a loading screen, a switch between Jason and Lucia: the screen closes and doesn't open. Without the loading-screen
  check its words stayed over the game's loading picture.
- **Safety:** the world goes on while the screen holds the controller, so it doesn't open, and closes at once, while swimming,
  falling, climbing, in a moving car, or when health drops (`game::danger`). The quick row works in the water and while climbing.
- **The controller** is the screen's alone while it's open (`padblock`): larp reads pads through SDL3 and XInput, and those calls
  see an untouched pad; calls from ViceHook, which feeds the mod, still see the real one.
- Undo keeps what you wore as a list of pieces; when a mission dressed you in something you don't own, it keeps the look itself.
