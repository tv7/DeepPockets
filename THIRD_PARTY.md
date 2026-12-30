# What Deep Pockets builds on

- **Kerosene** (MIT, `third_party/kerosene/LICENSE`): dressing a character in place (`metaped.cpp`), the list of
  garments (`catalog.inc`) and of weapons (`weapon_names.inc`). The lists are unchanged; in `metaped.cpp`
  only the check of the game build differs, after Kerosene 0.15.5. Reading the wardrobe and asking the game to load
  a picture (`src/art.cpp`) follow its way.
- **VISE** (MIT, `third_party/vise/LICENSE`): the way a word's text is swapped behind its code, and how the game
  names its pictures. No VISE file is included.
- **Kerosene** also showed how to keep the controller from the game for every pad and every way the layer reads it: a stub in
  the game's own pad input (GameInput) and finding its import when larp has moved the import table (`src/gistub.cpp`,
  `src/gipad.cpp` follow its `pads.cpp`), and how a native layer hands the game its pads (`tests/pads/native_stub.c`).
- **Kerosene** also documents the save's item tree and the gun shop's numbers; the tables in `src/data` were made from its data
  (`tools/make_tables.py`).
- **ViceHook** (`third_party/vicehook/LICENSE`, `NOTICE.md`): the plugin kit, and the loader this mod runs in.
- **vicerpf** (MIT, `third_party/vicerpf/LICENSE`): the picture maker reads the game's archives with `vicerpf-core`, and its
  model reader (`pictures/src/model.rs`) is taken from vicerpf's, cut down to the parts needed. The archive keys are read from
  your own game's executable, as vicerpf does; none are included.
- **bcpack-rs** (MIT or Apache-2.0, `third_party/bcpack-rs/`): reads the game's textures. Its notices for bcdec and gta6x are in
  `third_party/bcpack-rs/THIRD_PARTY_NOTICES.md`.
- The picture maker's other Rust crates (anyhow, png, rayon, serde, flate2 and what they use) are MIT or Apache-2.0; `pictures/Cargo.lock` lists them.

Deep Pockets contains no file, picture, model or text from the game. It shows pictures and words your own game already has, and
makes the other pictures on your PC from your own game files. `recipes.json.gz` holds only numbers: which model, texture and
colour belong to an item.
GTA VI is a trademark of Take-Two Interactive. This mod has nothing to do with Rockstar Games or Take-Two.
