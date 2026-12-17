//! Makes the pictures of the things you own, from your own copy of the game, on your own PC.
//! Deep Pockets starts it: DeepPocketsPictures.exe GAMEFOLDER OUTFOLDER LISTFILE (one item code a line; "all" for all).
#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]
mod draw;
mod model;
mod recipe;
mod stores;
mod tex;

use anyhow::{bail, Context, Result};
use rayon::prelude::*;
use std::collections::{BTreeMap, HashMap};
use std::panic::{catch_unwind, AssertUnwindSafe};
use std::path::{Path, PathBuf};
use std::sync::{Arc, Mutex};
use vicerpf_core::{exe::Exe, hash::name64, rpf::Archive};

const SIZE: usize = 256;

struct Game {
    exe: Exe,
    dir: PathBuf,
    open: Mutex<HashMap<String, Arc<Archive>>>,
}
impl Game {
    /// `a.rpf/b/c.rpf`, each archive inside the one before it.
    fn archive(&self, path: &str) -> Result<Arc<Archive>> {
        if let Some(a) = self.open.lock().unwrap().get(path) {
            return Ok(a.clone());
        }
        let a = match path[..path.len() - 4].rfind(".rpf/") {
            None => Archive::open(&self.exe, &self.dir.join(path))?,
            Some(k) => {
                let (outer, name) = (self.archive(&path[..k + 4])?, &path[k + 5..]);
                let e = entry(&outer, name)?;
                outer.nested(&self.exe, &outer.entries[e], name)?
            }
        };
        let a = Arc::new(a);
        self.open.lock().unwrap().insert(path.into(), a.clone());
        Ok(a)
    }
    /// A file and the length of its first block.
    fn read(&self, path: &str) -> Result<(Vec<u8>, usize)> {
        let k = path.rfind(".rpf/").context("not in an archive")?;
        let a = self.archive(&path[..k + 4])?;
        let e = &a.entries[entry(&a, &path[k + 5..])?];
        Ok((a.read(&self.exe, e)?, e.virt as usize))
    }
}
fn entry(a: &Archive, name: &str) -> Result<usize> {
    let h = name64(name.rsplit_once('.').map_or(name, |n| n.0));
    a.entries.iter().position(|e| e.name == h || e.name == name64(name)).with_context(|| format!("{name} isn't in {}", a.label))
}

/// Whole or not at all: the mod may be looking.
fn save(path: &Path, px: &[u8]) -> Result<()> {
    let part = path.with_extension("part");
    {
        let mut e = png::Encoder::new(std::io::BufWriter::new(std::fs::File::create(&part)?), SIZE as u32, SIZE as u32);
        e.set_color(png::ColorType::Rgba);
        e.set_depth(png::BitDepth::Eight);
        e.write_header()?.write_image_data(px)?;
    }
    std::fs::rename(part, path)?;
    Ok(())
}

fn run() -> Result<String> {
    let a: Vec<String> = std::env::args().collect();
    let [_, game, out, list] = &a[..] else { bail!("Deep Pockets starts this program by itself.") };
    let (game, out) = (PathBuf::from(game), PathBuf::from(out));
    std::fs::create_dir_all(&out)?;
    let book = recipe::book();
    let want = std::fs::read_to_string(list).with_context(|| format!("reading {list}"))?;
    let all = want.trim() == "all";
    let names: Vec<&str> = if all { book.items.keys().map(String::as_str).collect() } else { want.lines().map(str::trim).collect() };
    // what there is no recipe for: the mod won't ask again
    let unknown: Vec<&str> = names.iter().copied().filter(|n| !n.is_empty() && !book.items.contains_key(*n)).collect();
    if !unknown.is_empty() {
        let none = out.join("none.txt");
        let mut known: std::collections::BTreeSet<String> = std::fs::read_to_string(&none).unwrap_or_default().lines().map(str::to_owned).collect();
        known.extend(unknown.iter().map(|n| n.to_string()));
        let _ = std::fs::write(&none, known.into_iter().collect::<Vec<_>>().join("\n") + "\n");
    }
    let mut models: BTreeMap<usize, Vec<(&str, &recipe::Recipe)>> = BTreeMap::new();
    for n in names {
        if let Some((n, r)) = book.items.get_key_value(n).filter(|_| !out.join(n).with_extension("png").exists()) {
            models.entry(r.m).or_default().push((n, r))
        }
    }
    if models.is_empty() {
        return Ok("nothing to make".into());
    }
    let t = std::time::Instant::now();
    let game = Game { exe: Exe::load(&Exe::find(&game)?)?, dir: game, open: Default::default() };
    let stores = stores::Stores::open(&game.exe, &game.dir);
    let ready = t.elapsed();
    let (made, failed) = (Mutex::new(0usize), Mutex::new(Vec::new()));
    let cores = std::thread::available_parallelism().map_or(4, |n| n.get());
    // the game is running: leave it its room
    let threads = if all { cores } else { (cores / 4).max(1) };
    rayon::ThreadPoolBuilder::new().num_threads(threads).build()?.install(|| {
        models.into_par_iter().for_each(|(m, items)| {
            let path = &book.models[m];
            let got = catch_unwind(AssertUnwindSafe(|| game.read(path).and_then(|(d, v)| Ok((model::drawables(&d, v)?, d)))));
            let (ds, raw) = match got {
                Ok(Ok(g)) => g,
                Ok(Err(e)) => return failed.lock().unwrap().push(format!("{path}: {e:#}")),
                Err(_) => return failed.lock().unwrap().push(format!("{path}: broken")),
            };
            for (n, r) in items {
                let px = catch_unwind(AssertUnwindSafe(|| draw::draw(r, &ds, &stores, &raw, SIZE)));
                let why = match px {
                    Ok(Some(px)) => match save(&out.join(n).with_extension("png"), &px) {
                        Ok(()) => {
                            *made.lock().unwrap() += 1;
                            continue;
                        }
                        Err(e) => format!("{e:#}"),
                    },
                    Ok(None) => "empty".into(),
                    Err(_) => "broke off".into(),
                };
                failed.lock().unwrap().push(format!("{n}: {path}: {why}"));
            }
        })
    });
    let (made, f) = (made.into_inner().unwrap(), failed.into_inner().unwrap());
    Ok(format!("{made} pictures in {:.1} s ({:.1} s to open the game's files), {} not made\n{}", t.elapsed().as_secs_f32(), ready.as_secs_f32(), f.len(), f.join("\n")))
}

fn main() {
    let got = run();
    let bad = got.is_err();
    let said = got.unwrap_or_else(|e| format!("failed: {e:#}"));
    println!("{said}");
    if let Some(out) = std::env::args().nth(2) {
        let _ = std::fs::write(Path::new(&out).join("log.txt"), said);
    }
    std::process::exit(bad as i32);
}
