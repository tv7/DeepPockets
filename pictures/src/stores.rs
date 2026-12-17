//! The game's texture stores (`.ttpf`): one texture as pixels.
use crate::tex::Tex;
use anyhow::{ensure, Context, Result};
use bcpack::ttpf;
use std::collections::HashMap;
use std::io::{Read, Seek, SeekFrom};
use std::path::{Path, PathBuf};
use std::sync::{Arc, Mutex};
use vicerpf_core::{exe::Exe, hash::name64, rpf::Archive};

struct Store {
    path: PathBuf,
    words: Vec<u64>,
    starts: Vec<u64>,
    textures: Vec<ttpf::Texture>,
}
fn vstart(w: u64) -> u64 { (w >> 18) & 0x3_FFFF_F000 }
fn off(w: u64) -> u64 { (w & 0xFF_FFFF) << 8 }
fn at(f: &mut std::fs::File, o: u64, n: usize) -> Result<Vec<u8>> {
    f.seek(SeekFrom::Start(o))?;
    let mut b = vec![0; n];
    f.read_exact(&mut b)?;
    Ok(b)
}

impl Store {
    fn open(path: &Path) -> Result<Store> {
        let mut f = std::fs::File::open(path)?;
        let h = at(&mut f, 0, 0x18)?;
        ensure!(&h[..4] == b"RDS5", "not a texture store");
        let n = u32::from_le_bytes(h[4..8].try_into()?) as usize;
        ensure!((3..1 << 24).contains(&n), "a chunk table of {n} words");
        let words: Vec<u64> = at(&mut f, 0x10, 8 * n)?.chunks_exact(8).map(|w| u64::from_le_bytes(w.try_into().unwrap())).collect();
        let etpf = (words[0] & 0xFFFF_FFFF) << 8;
        let e = at(&mut f, etpf, 16)?;
        ensure!(&e[..4] == b"ETPF", "no index");
        let count = u32::from_le_bytes(e[8..12].try_into()?) as usize;
        ensure!(count < 1 << 20, "an index of {count} textures");
        let data = at(&mut f, etpf, 16 + 24 * count)?;
        let textures = ttpf::Store { data, vsize: 0, chunks: Vec::new(), etpf_off: 0 }.textures()?;
        let mut starts: Vec<u64> = textures.iter().map(|t| t.vstart).collect();
        starts.sort_unstable();
        Ok(Store { path: path.into(), words, starts, textures })
    }
    fn read(&self, t: &ttpf::Texture) -> Result<Tex> {
        let place = |v: u64| 1 + self.words[1..].partition_point(|&w| vstart(w) < v);
        let end = self.starts[self.starts.partition_point(|&v| v <= t.vstart)..].first().copied().unwrap_or(u64::MAX);
        let holds = self.words[1..].partition_point(|&w| vstart(w) <= t.vstart).max(1);  // it can begin in the middle of a chunk
        let (k0, k1) = (holds, place(end).min(self.words.len() - 1));
        ensure!(k0 < k1, "no chunks");
        let base = off(self.words[k0]);
        let data = at(&mut std::fs::File::open(&self.path)?, base, (off(self.words[k1]) - base) as usize)?;
        let chunks = (k0..k1)
            .map(|k| {
                let (w, next) = (self.words[k], self.words[k + 1]);
                ttpf::Chunk { index: k - 1, file_off: off(w) - base, file_len: off(next) - off(w), pad: w >> 52, vstart: vstart(w), vlen: vstart(next) - vstart(w), codec: (((w >> 26) & 0xF) << 2) as u8 }
            })
            .collect();
        let store = ttpf::Store { data, vsize: 0, chunks, etpf_off: 0 };
        let (window, quads) = (bcpack::bc1::Window::default_table(), bcpack::bc1::QuadTable::default_table());
        let (mode, signed) = bcpack::pixels::mode_from_dxgi(t.dxgi).with_context(|| format!("format {} is not read", t.dxgi))?;
        let m = bcpack::texture_mip0(&store, t, &window, &quads)?;
        let px = bcpack::pixels::blocks_to_rgba(mode, signed, &m.blocks, m.bw, m.bh, m.width as usize, m.height as usize)?;
        Ok(Tex::new(m.width as usize, m.height as usize, t.dxgi, px))
    }
}

pub struct Stores {
    stores: Vec<Store>,
    index: HashMap<u64, (usize, usize)>,
    alias: HashMap<u64, u64>,
    kept: Mutex<HashMap<u64, Option<Arc<Tex>>>>,
}

impl Stores {
    pub fn open(exe: &Exe, game: &Path) -> Stores {
        let mut dirs = vec![game.join("data/ttdb")];
        let packs: Vec<PathBuf> = std::fs::read_dir(game.join("pack")).into_iter().flatten().flatten().map(|e| e.path()).collect();
        dirs.extend(packs.iter().map(|p| p.join("data/ttdb")));
        let mut files = Vec::new();
        while let Some(d) = dirs.pop() {
            for e in std::fs::read_dir(d).into_iter().flatten().flatten() {
                let p = e.path();
                let name = e.file_name().to_string_lossy().to_ascii_lowercase();
                if name.contains("terrain") || name.contains("maps") {
                    continue; // the ground: nobody carries that
                }
                if p.is_dir() {
                    dirs.push(p)
                } else if name.ends_with(".ttpf") {
                    files.push(p)
                }
            }
        }
        files.sort();
        let stores: Vec<Store> = files.iter().filter_map(|f| Store::open(f).map_err(|e| eprintln!("{}: {e:#}", f.display())).ok()).collect();
        let mut index: HashMap<u64, (usize, usize)> = HashMap::new();
        for (i, s) in stores.iter().enumerate() {
            for (k, t) in s.textures.iter().enumerate() {
                let had = index.get(&t.hash).map(|&(a, b): &(usize, usize)| stores[a].textures[b].width);
                if had.is_none_or(|w| w < t.width) {
                    index.insert(t.hash, (i, k));
                }
            }
        }
        let mut alias = HashMap::new();
        let name = name64("ttdb/globalduplicates.ztdup");
        let rpfs = packs.iter().flat_map(|d| std::fs::read_dir(d).into_iter().flatten().flatten().map(|f| f.path()));
        for p in std::iter::once(game.join("textures.rpf")).chain(rpfs).filter(|p| p.extension().is_some_and(|x| x == "rpf")) {
            let Ok(a) = Archive::open(exe, &p) else { continue };
            let Some(e) = a.entries.iter().find(|e| e.name == name) else { continue };
            let Ok(d) = a.read(exe, e) else { continue };
            if !d.starts_with(b"EDUP") || d.len() < 8 {
                continue;
            }
            let n = u32::from_le_bytes(d[4..8].try_into().unwrap()) as usize;
            let q = |b: &[u8]| u64::from_le_bytes(b.try_into().unwrap());
            alias.extend(d[8..].chunks_exact(16).take(n).map(|p| (q(&p[..8]), q(&p[8..]))));
        }
        Stores { stores, index, alias, kept: Default::default() }
    }
    fn find(&self, h: u64) -> Option<(usize, usize)> {
        self.index.get(&h).or_else(|| self.index.get(self.alias.get(&h)?)).copied()
    }
    /// The format a texture is stored in, when there is one of that name.
    pub fn format(&self, h: u64) -> Option<u32> {
        self.find(h).map(|(s, t)| self.stores[s].textures[t].dxgi)
    }
    pub fn tex(&self, h: u64) -> Option<Arc<Tex>> {
        if let Some(t) = self.kept.lock().unwrap().get(&h) {
            return t.clone();
        }
        let (s, t) = self.find(h)?;
        let got = self.stores[s].read(&self.stores[s].textures[t]).map_err(|e| eprintln!("texture {h:016x}: {e:#}")).ok().map(Arc::new);
        let mut k = self.kept.lock().unwrap();
        if k.len() > 60 {
            k.clear()
        }
        k.insert(h, got.clone());
        got
    }
}
