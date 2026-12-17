# What Deep Pockets builds on

- **Kerosene** (MIT, `third_party/kerosene/LICENSE`): dressing a character in place (`metaped.cpp`), the list of
  garments (`catalog.inc`) and of weapons (`weapon_names.inc`), used unchanged. Reading the wardrobe and asking the game to load
  a picture (`src/art.cpp`) follow its way.
- **VISE** (MIT, `third_party/vise/LICENSE`): the way a word's text is swapped behind its code, and how the game
  names its pictures. No VISE file is included.
- **Kerosene** also documents the save's item tree and the gun shop's numbers; the tables in `src/data` were made from its data
  (`tools/make_tables.py`).
- **ViceHook** (`third_party/vicehook/LICENSE`, `NOTICE.md`): the plugin kit, and the loader this mod runs in.

Deep Pockets contains no file, picture or text from the game. It shows pictures and words your own game already has.
GTA VI is a trademark of Take-Two Interactive. This mod has nothing to do with Rockstar Games or Take-Two.
