//! Reads the game's models. From vicerpf by Ethan Aldrich (MIT, third_party/vicerpf/LICENSE), src/model.rs, cut down to
//! reading, and with the second set of texture coordinates (stream 29).
#![allow(dead_code)]

use anyhow::{bail, ensure, Context, Result};

/// joaat("DiffuseTex"): the shader parameter of the base colour map.
const DIFFUSE: u32 = 0xC8E8_C282;
/// The texture hash a shader names for "no texture" (docs/FORMAT.md, "Models").
pub const NO_TEXTURE: u64 = 0x5D7A_3A87_CC19_967D;

pub struct Geometry {
    pub positions: Vec<[f32; 3]>,
    pub uvs: Option<Vec<[f32; 2]>>,
    pub uvs2: Option<Vec<[f32; 2]>>,
    /// Unit vectors in the model's own space, one a vertex; empty when the geometry has none.
    pub normals: Vec<[f32; 3]>,
    pub indices: Vec<u32>,
    pub shader: usize,
    /// Per vertex, up to eight bones (indices into the drawable's `bones`) and their weights, of
    /// 255, as the entry has them. Both are empty when the geometry follows no bone.
    pub joints: Vec<[u16; 8]>,
    pub weights: Vec<[u8; 8]>,
}

pub struct Bone {
    /// The name the entry gives; empty for a bone a model names by hash alone.
    pub name: String,
    /// joaat of the name.
    pub hash: u32,
    pub parent: Option<usize>,
    /// Relative to the parent, in the game's axes; the rotation is a quaternion (x, y, z, w).
    pub translation: [f32; 3],
    pub rotation: [f32; 4],
    pub scale: [f32; 3],
    /// Model space to the bone's space, the 16 floats of the entry: the translation is 12 to 14.
    pub inverse_bind: [f32; 16],
}

pub struct Drawable {
    pub geometries: Vec<Geometry>,
    /// Per shader, its diffuse texture's hash (the texture stores' key).
    pub diffuse: Vec<Option<u64>>,
    /// Per shader, the hash that names it (the shader's first word).
    pub kinds: Vec<u32>,
    /// The skeleton's bones, parents first, then the bones a model names that the skeleton lacks.
    /// Empty with geometries that follow bones: those of the drawable before it (see `join`).
    pub bones: Vec<Bone>,
    /// What its nodes are called in the glTF; empty for the file's name and the drawable's number.
    pub name: String,
}

struct R<'a> {
    d: &'a [u8],
    virt: usize,
}

impl R<'_> {
    fn u16(&self, o: usize) -> Result<u16> {
        Ok(u16::from_le_bytes(self.d.get(o..o + 2).context("model: read past the end")?.try_into()?))
    }
    fn u32(&self, o: usize) -> Result<u32> {
        Ok(u32::from_le_bytes(self.d.get(o..o + 4).context("model: read past the end")?.try_into()?))
    }
    fn u64(&self, o: usize) -> Result<u64> {
        Ok(u64::from_le_bytes(self.d.get(o..o + 8).context("model: read past the end")?.try_into()?))
    }
    fn f32(&self, o: usize) -> Result<f32> {
        Ok(f32::from_bits(self.u32(o)?))
    }
    /// The virtual-block offset a pointer at `o` points to.
    fn v(&self, o: usize) -> Option<usize> {
        let p = self.u64(o).ok()?;
        (0x5000_0000..0x5000_0000 + self.virt as u64).contains(&p).then(|| (p - 0x5000_0000) as usize)
    }
    /// The entry offset of the physical-block pointer at `o`.
    fn p(&self, o: usize) -> Option<usize> {
        let p = self.u64(o).ok()?;
        (0x6000_0000..0x6000_0000 + (self.d.len() - self.virt) as u64).contains(&p).then(|| self.virt + (p - 0x6000_0000) as usize)
    }
    fn geometry_like(&self, g: usize) -> bool {
        (|| Some(self.p(self.v(g + 8)? + 0x18)? > 0 && self.v(self.v(g + 8)? + 0x40).is_some() && self.p(self.v(self.v(g + 0x40)?)? + 0x18).is_some()))().unwrap_or(false)
    }
    /// The models of the model list at `l`, when it is one.
    fn models(&self, l: usize) -> Option<Vec<usize>> {
        let (a, n) = (self.v(l)?, self.u16(l + 8).ok()? as usize);
        if n == 0 || n > 64 {
            return None;
        }
        let ms: Option<Vec<usize>> = (0..n).map(|i| self.v(a + 8 * i)).collect();
        let ms = ms?;
        for &m in &ms {
            let (ga, gn) = (self.v(m + 8)?, self.u16(m + 0x36).ok()? as usize);
            if gn == 0 || gn > 1024 || !(0..gn).all(|i| self.v(ga + 8 * i).is_some_and(|g| self.geometry_like(g))) {
                return None;
            }
        }
        Some(ms)
    }
}

/// Every drawable of a decoded `.zdr`, `.zdd` or `.zft` entry whose virtual block is `virt` bytes.
pub fn drawables(d: &[u8], virt: usize) -> Result<Vec<Drawable>> {
    ensure!(virt <= d.len(), "virtual block past the end");
    let r = R { d, virt };
    let mut out = Vec::new();
    let mut first_shaders: Option<(Vec<Option<u64>>, Vec<u32>)> = None;
    for o in (0..virt.saturating_sub(0x60)).step_by(16) {
        let Some(models) = r.v(o + 0x50).and_then(|l| r.models(l)) else { continue };
        let sg = r.u64(o + 0x10)?;
        let (diffuse, kinds) = match r.v(o + 0x10) {
            Some(sg) => (shaders(&r, sg)?, kinds(&r, sg)),
            None if sg == 0 => first_shaders.clone().unwrap_or_default(),
            None => continue,
        };
        first_shaders.get_or_insert_with(|| (diffuse.clone(), kinds.clone()));
        let mut bones = match r.v(o + 0x18) {
            Some(s) => skeleton(&r, s).unwrap_or_else(|e| {
                eprintln!("skeleton at 0x{s:x}: {e:#}");
                Vec::new()
            }),
            None => Vec::new(),
        };
        let mut geometries = Vec::new();
        for m in models {
            let (ga, gn) = (r.v(m + 8).unwrap(), r.u16(m + 0x36)? as usize);
            let map = r.v(m + 0x20);
            for i in 0..gn {
                let shader = match map {
                    Some(s) => r.u16(s + 2 * i)? as usize,
                    None => 0,
                };
                let g = r.v(ga + 8 * i).unwrap();
                let mut geo = geometry(&r, g, shader).with_context(|| format!("geometry at 0x{g:x}"))?;
                if let Err(e) = bind(&r, m, &mut bones, &mut geo) {
                    eprintln!("geometry at 0x{g:x}: {e:#}");
                    (geo.joints, geo.weights) = (Vec::new(), Vec::new());
                }
                geometries.push(geo);
            }
        }
        if bones.is_empty() {
            // numbers without a weight leave no bone: nothing to follow (and `glb` would take the
            // geometry for a joined part)
            geometries.iter_mut().for_each(|g| (g.joints, g.weights) = (Vec::new(), Vec::new()));
        }
        out.push(Drawable { geometries, diffuse, kinds, bones, name: String::new() });
    }
    Ok(out)
}

/// The bones of the skeleton at `s`: 0x50 bytes each at +0x28, their count at +0x6C, and at +0x30 a
/// 4x4 inverse bind matrix for each.
fn skeleton(r: &R, s: usize) -> Result<Vec<Bone>> {
    let (bones, inverse) = (r.v(s + 0x28).context("no bones")?, r.v(s + 0x30).context("no inverse bind matrices")?);
    let floats = |o: usize, n: usize| (0..n).map(|k| r.f32(o + 4 * k)).collect::<Result<Vec<f32>>>();
    let mut out = Vec::new();
    for i in 0..r.u16(s + 0x6C)? as usize {
        let b = bones + 0x50 * i;
        let parent = r.u16(b + 0x46)? as i16;
        ensure!((parent as i32) < i as i32, "bone {i}: its parent {parent} does not come before it");
        let name = match r.v(b + 0x30) {
            Some(n) => String::from_utf8_lossy(r.d[n..r.virt].split(|&c| c == 0).next().unwrap_or_default()).into_owned(),
            None => String::new(),
        };
        out.push(Bone {
            name,
            hash: r.u32(b + 0x1C)?,
            parent: usize::try_from(parent).ok(),
            translation: floats(b + 0x10, 3)?.try_into().unwrap(),
            rotation: floats(b, 4)?.try_into().unwrap(),
            scale: floats(b + 0x20, 3)?.try_into().unwrap(),
            inverse_bind: floats(inverse + 0x40 * i, 16)?.try_into().unwrap(),
        });
    }
    Ok(out)
}

/// Turns the bone numbers of a geometry of the model at `m` into indices of `bones`. They are the
/// skeleton's own, except in a model that names its bones by hash: +0x28 then points to a sorted
/// list of name hashes (their count at +0x14) and a number is a place in that list. Such a list is
/// there when +0x31 has bit 2 and neither bit 4 nor 5 (0x05 and 0x0D: the parts of peds); with bit
/// 4 the pointer leads to something else, and with bit 5 alone it is null. A hash the skeleton
/// lacks (a ped's skeleton is in another entry) becomes a bone without a place.
fn bind(r: &R, m: usize, bones: &mut Vec<Bone>, g: &mut Geometry) -> Result<()> {
    let list = match r.d.get(m + 0x31) {
        Some(f) if f & 0x34 == 4 => r.v(m + 0x28),
        _ => None,
    };
    if list.is_none() && bones.is_empty() {
        // no skeleton to count in: a drawable without one, or a lower level of detail that the
        // search took for a drawable (its skeleton is not at +0x18)
        (g.joints, g.weights) = (Vec::new(), Vec::new());
        return Ok(());
    }
    let mut places = vec![None; if list.is_some() { r.u16(m + 0x14)? as usize } else { 0 }];
    for (joints, weights) in g.joints.iter_mut().zip(&g.weights) {
        for (j, _) in joints.iter_mut().zip(weights).filter(|(_, w)| **w != 0) {
            let Some(list) = list else {
                ensure!((*j as usize) < bones.len(), "bone {j} of {}", bones.len());
                continue;
            };
            let place = places.get_mut(*j as usize).with_context(|| format!("bone {j} past the model's list"))?;
            if place.is_none() {
                let hash = r.u32(list + 4 * *j as usize)?;
                *place = Some(bones.iter().position(|b| b.hash == hash).unwrap_or_else(|| {
                    let unit = [1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0];
                    bones.push(Bone { name: String::new(), hash, parent: None, translation: [0.0; 3], rotation: [0.0, 0.0, 0.0, 1.0], scale: [1.0; 3], inverse_bind: unit });
                    bones.len() - 1
                }));
            }
            *j = u16::try_from(place.unwrap()).context("more than 65,536 bones")?;
        }
    }
    Ok(())
}

/// Per shader of the shader group at `sg`, its diffuse texture's hash: `NO_TEXTURE` for a DiffuseTex
/// parameter without a texture (the skin shaders of ped heads), None for a shader without one.
fn shaders(r: &R, sg: usize) -> Result<Vec<Option<u64>>> {
    let (Some(a), n) = (r.v(sg + 0x10), r.u16(sg + 0x18)? as usize) else { return Ok(Vec::new()) };
    let mut out = Vec::with_capacity(n);
    for i in 0..n {
        let found = (|| -> Option<u64> {
            let s = r.v(a + 8 * i)?;
            let (texs, params) = (r.v(s + 0x10), r.v(s + 0x20)?);
            let count = *r.d.get(params + 1)? as usize;
            (0..count).find_map(|k| {
                let e = params + 8 + 8 * k;
                (r.u32(e).ok()? == DIFFUSE).then_some(())?;
                let t = texs.and_then(|texs| r.v(texs + 8 * (r.u32(e + 4).ok()? as usize / 4)));
                // the texture's name record: its hash
                Some(t.and_then(|t| r.u64(r.v(t + 0x30)? + 8).ok()).unwrap_or(NO_TEXTURE))
            })
        })();
        out.push(found);
    }
    Ok(out)
}

/// Per shader of the shader group at `sg`, the hash that names it; 0 where it can't be read.
fn kinds(r: &R, sg: usize) -> Vec<u32> {
    let (Some(a), Ok(n)) = (r.v(sg + 0x10), r.u16(sg + 0x18)) else { return Vec::new() };
    (0..n as usize).map(|i| r.v(a + 8 * i).and_then(|s| r.u32(s).ok()).unwrap_or(0)).collect()
}

fn geometry(r: &R, g: usize, shader: usize) -> Result<Geometry> {
    let vb = r.v(g + 8).context("no vertex buffer")?;
    let vd = r.p(vb + 0x18).context("vertex data not in the physical block")?;
    let decl = r.v(vb + 0x40).context("no vertex declaration")?;
    let ml = r.v(r.v(g + 0x40).context("no meshlets")?).context("no meshlet buffer")?;
    let md = r.p(ml + 0x18).context("meshlets not in the physical block")?;
    let md_len = r.u32(ml + 8)? as usize * (r.u16(ml + 0xC)? & 0xFFF) as usize;

    // meshlets: { u16 count, u16, u32 triangles, u32 references }, 16 bytes each, triangles, references
    let (cnt, ntri, nref) = (r.u16(md)? as usize, r.u32(md + 4)? as usize, r.u32(md + 8)? as usize);
    let tris = md + 12 + 16 * cnt;
    let refs = tris + 4 * ntri;
    let wide = 12 + 16 * cnt + 4 * ntri + 2 * nref > md_len.max(1) && md_len > 0;
    let rf = |i: usize| -> Result<u32> { if wide { r.u32(refs + 4 * i) } else { Ok(r.u16(refs + 2 * i)? as u32) } };
    // a meshlet's first reference and triangle, as u16s that wrap
    let (mut starts, mut last) = (Vec::with_capacity(cnt), (0usize, 0usize));
    for k in 0..cnt {
        let (mut v, mut t) = (r.u16(md + 12 + 16 * k + 4)? as usize, r.u16(md + 12 + 16 * k + 6)? as usize);
        while v < last.0 { v += 1 << 16 }
        while t < last.1 { t += 1 << 16 }
        starts.push((v, t));
        last = (v, t);
    }
    let mut indices = Vec::with_capacity(3 * ntri);
    for k in 0..cnt {
        let (vb0, t0) = starts[k];
        let (vb1, t1) = if k + 1 < cnt { starts[k + 1] } else { (nref, ntri) };
        ensure!(t0 <= t1 && t1 <= ntri && vb0 <= vb1 && vb1 <= nref, "meshlet {k} out of range");
        for t in t0..t1 {
            let w = r.u32(tris + 4 * t)?;
            for l in [w & 127, (w >> 7) & 127, (w >> 14) & 127] {
                ensure!((l as usize) < vb1 - vb0, "meshlet {k}: index {l} past its {} vertices", vb1 - vb0);
                indices.push(rf(vb0 + l as usize)?);
            }
        }
    }
    let n = indices.iter().max().map_or(0, |&m| m as usize + 1);
    let positions = positions(r, vd, decl, n)?;
    let (usize_, uty) = (r.d[decl + 0xD0 + 28], r.d[decl + 0x104 + 28]);
    let uv0 = vd + r.u32(decl + 4 * 28)? as usize;
    let uvs = match (usize_, uty) {
        (4, 0x26) => Some((0..n).map(|i| Ok([r.u16(uv0 + 4 * i)? as i16 as f32 / 8192.0, r.u16(uv0 + 4 * i + 2)? as i16 as f32 / 8192.0])).collect::<Result<Vec<_>>>()?),
        (8, 0x10) => Some((0..n).map(|i| Ok([r.f32(uv0 + 8 * i)?, r.f32(uv0 + 8 * i + 4)?])).collect::<Result<Vec<_>>>()?),
        _ => None,
    };
    let (usize_, uty) = (r.d[decl + 0xD0 + 29], r.d[decl + 0x104 + 29]);
    let uv1 = vd + r.u32(decl + 4 * 29)? as usize;
    let uvs2 = match (usize_, uty) {
        (4, 0x26) => Some((0..n).map(|i| Ok([r.u16(uv1 + 4 * i)? as i16 as f32 / 8192.0, r.u16(uv1 + 4 * i + 2)? as i16 as f32 / 8192.0])).collect::<Result<Vec<_>>>()?),
        (8, 0x10) => Some((0..n).map(|i| Ok([r.f32(uv1 + 8 * i)?, r.f32(uv1 + 8 * i + 4)?])).collect::<Result<Vec<_>>>()?),
        _ => None,
    };
    let normals = normals(r, vd, decl, n).unwrap_or_else(|e| {
        eprintln!("geometry at 0x{g:x}: {e:#}");
        Default::default()
    });
    let (joints, weights) = skin(r, vd, decl, n).unwrap_or_else(|e| {
        eprintln!("geometry at 0x{g:x}: {e:#}");
        Default::default()
    });
    Ok(Geometry { positions, uvs, uvs2, normals, indices, shader, joints, weights })
}

/// The first `n` normals of the vertex data at `vd` (stream 4 of the declaration at `decl`), as unit
/// vectors; none when the declaration has no such stream. The 32-bit form (format 0x29) is an
/// octahedral map: two fields, each `v / max * 2 - 1`, are x and y; z is `1 - |x| - |y|`, and where
/// that is negative x and y are folded over the diagonals. The fields are 10 bits wide, at bits 0
/// and 10, when bit 31 is set, and 8 bits wide, at bits 0 and 8, when it is clear; the other bits
/// are not decoded. With format 0x18 the three 10-bit fields are x, y and z.
fn normals(r: &R, vd: usize, decl: usize, n: usize) -> Result<Vec<[f32; 3]>> {
    let (size, ty) = (r.d[decl + 0xD0 + 4], r.d[decl + 0x104 + 4]);
    let at = vd + r.u32(decl + 4 * 4)? as usize;
    let unit = |v: [f32; 3]| {
        let l = (v[0] * v[0] + v[1] * v[1] + v[2] * v[2]).sqrt();
        if l > 0.0 { [v[0] / l, v[1] / l, v[2] / l] } else { [0.0, 0.0, 1.0] }
    };
    let field = |w: u32, k: u32, bits: u32| (w >> (bits * k) & ((1 << bits) - 1)) as f32 / ((1 << bits) - 1) as f32 * 2.0 - 1.0;
    (0..n * (size != 0) as usize)
        .map(|i| {
            let v = match (size, ty) {
                (4, 0x29) => {
                    let w = r.u32(at + 4 * i)?;
                    let bits = if w >> 31 == 1 { 10 } else { 8 };
                    let (x, y) = (field(w, 0, bits), field(w, 1, bits));
                    let z = 1.0 - x.abs() - y.abs();
                    let fold = (-z).max(0.0);
                    [x - fold.copysign(x), y - fold.copysign(y), z]
                }
                (4, 0x18) => {
                    let w = r.u32(at + 4 * i)?;
                    [field(w, 0, 10), field(w, 1, 10), field(w, 2, 10)]
                }
                (12, 6) => [r.f32(at + 12 * i)?, r.f32(at + 12 * i + 4)?, r.f32(at + 12 * i + 8)?],
                (s, t) => bail!("normals of {s} bytes, format 0x{t:x}, are not known"),
            };
            Ok(unit(v))
        })
        .collect()
}

/// The first `n` vertices' bone numbers and weights, as the entry has them. Slots 20 and 21 hold up
/// to four numbers each and slots 16 and 17 their weights (four bytes); a vertex with numbers and
/// no weights follows its first bone alone. A number is a byte, a u16, or the low 12 bits of a u32
/// (what the 20 bits above are is not known). A bone without weight gets the number 0.
fn skin(r: &R, vd: usize, decl: usize, n: usize) -> Result<(Vec<[u16; 8]>, Vec<[u8; 8]>)> {
    let slot = |s: usize| Ok::<_, anyhow::Error>((vd + r.u32(decl + 4 * s)? as usize, r.d[decl + 0xD0 + s], r.d[decl + 0x104 + s]));
    if slot(20)?.1 == 0 {
        return Ok(Default::default());
    }
    let (mut joints, mut weights) = (vec![[0u16; 8]; n], vec![[0u8; 8]; n]);
    for (set, (js, ws)) in [(20, 16), (21, 17)].into_iter().enumerate() {
        let ((jo, jsize, jty), (wo, wsize, wty)) = (slot(js)?, slot(ws)?);
        if jsize == 0 {
            continue;
        }
        let (width, count) = match (jsize, jty) {
            (1, 0x3E) => (1, 1),
            (2, 0x39) => (2, 1),
            (4, 0x1E) => (1, 4),
            (8, 0x0C) => (2, 4),
            (16, 0x03) => (4, 4),
            (s, t) => bail!("bone numbers of {s} bytes, format 0x{t:x}, are not known"),
        };
        ensure!(matches!((wsize, wty), (0, _) | (4, 0x1C)), "weights of {wsize} bytes, format 0x{wty:x}, are not known");
        for i in 0..n {
            for k in 0..count {
                let w = if wsize == 0 { [255, 0, 0, 0][k] } else { *r.d.get(wo + 4 * i + k).context("model: read past the end")? };
                let at = jo + jsize as usize * i + width * k;
                let j = match width {
                    1 => *r.d.get(at).context("model: read past the end")? as u16,
                    2 => r.u16(at)?,
                    _ => r.u32(at)? as u16 & 0xFFF,
                };
                (joints[i][4 * set + k], weights[i][4 * set + k]) = (if w == 0 { 0 } else { j }, w);
            }
        }
    }
    Ok((joints, weights))
}

/// The first `n` positions of the vertex data at `vd`, laid out by the declaration at `decl`.
fn positions(r: &R, vd: usize, decl: usize, n: usize) -> Result<Vec<[f32; 3]>> {
    ensure!(decl + 0x138 <= r.virt, "vertex declaration past the virtual block");
    let (psize, pty) = (r.d[decl + 0xD0], r.d[decl + 0x104]);
    let pos = vd + r.u32(decl)? as usize;
    let mut positions = Vec::with_capacity(n);
    match (psize, pty) {
        (8, 0x10) => {
            // fields: bits 8-31, bits 32-47 above bits 0-7, bits 48-63; header +0x60 offsets, +0x70 scales
            let o = [r.f32(vd + 0x60)?, r.f32(vd + 0x64)?, r.f32(vd + 0x68)?];
            let s = [r.f32(vd + 0x70)?, r.f32(vd + 0x74)?, r.f32(vd + 0x78)?];
            let order: [usize; 3] = match r.u32(vd + 0x6C)? {
                0 => [2, 1, 0], // fields are z, y, x: the 16-bit one is x
                1 => [1, 2, 0], // z, x, y
                2 => [0, 1, 2], // x, y, z
                m => bail!("position axis order {m} is not known"),
            };
            for i in 0..n {
                let q = r.u64(pos + 8 * i)?;
                let f = [((q >> 8) & 0xFF_FFFF) as f32, (((q >> 32) & 0xFFFF) << 8 | (q & 0xFF)) as f32, (q >> 48) as f32];
                let v: Vec<f32> = (0..3).map(|k| f[k] * s[k] + o[k]).collect();
                positions.push([v[order[0]], v[order[1]], v[order[2]]]);
            }
        }
        (12, 6) => {
            for i in 0..n {
                positions.push([r.f32(pos + 12 * i)?, r.f32(pos + 12 * i + 4)?, r.f32(pos + 12 * i + 8)?]);
            }
        }
        (s, t) => bail!("positions of {s} bytes, format 0x{t:x}, are not known"),
    }
    Ok(positions)
}

