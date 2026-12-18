//! Draws one thing: its model, dressed as the recipe says, lit like a shop window.
use crate::{model::Drawable, recipe::*, stores::Stores, tex::Tex};
use std::sync::Arc;

type V3 = [f32; 3];
fn dot(a: V3, b: V3) -> f32 { a[0] * b[0] + a[1] * b[1] + a[2] * b[2] }
fn cross(a: V3, b: V3) -> V3 { [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]] }
fn sub(a: V3, b: V3) -> V3 { std::array::from_fn(|k| a[k] - b[k]) }
fn mix(a: V3, b: V3, t: f32) -> V3 { std::array::from_fn(|k| a[k] * (1.0 - t) + b[k] * t) }
fn add3(a: V3, x: f32, b: V3, y: f32, c: V3, z: f32) -> V3 { std::array::from_fn(|k| a[k] * x + b[k] * y + c[k] * z) }
fn unit(a: V3) -> V3 {
    let l = dot(a, a).sqrt();
    if l > 1e-12 { a.map(|v| v / l) } else { [0.0, 0.0, 1.0] }
}
fn linear(v: f32) -> f32 { if v <= 0.04045 { v / 12.92 } else { ((v + 0.055) / 1.055).powf(2.4) } }
fn srgb(v: f32) -> f32 { if v <= 0.0031308 { v * 12.92 } else { 1.055 * v.powf(1.0 / 2.4) - 0.055 } }
fn colour(c: u32) -> V3 { [c & 255, c >> 8 & 255, c >> 16 & 255].map(|v| v as f32 / 255.0) }
fn rgb(c: [f32; 4]) -> V3 { [c[0], c[1], c[2]] }
fn place(m: &[f32; 6], u: f32, v: f32) -> (f32, f32) { (u * m[0] + v * m[1] + m[2], u * m[3] + v * m[4] + m[5]) }
/// How much longer a step becomes by `place`.
fn growth(m: &[f32; 6]) -> f32 { (m[0].abs() + m[1].abs()).max(m[3].abs() + m[4].abs()) }
/// A mask's three places filled with colours.
fn masked(t: [f32; 4], c: &[V3]) -> V3 {
    let c = |k: usize| c[k.min(c.len() - 1)];
    let (r, b, light) = (t[0], t[2], (t[1] * 2.0).clamp(0.0, 1.4));
    std::array::from_fn(|k| ((c(0)[k] * (1.0 - r) * (1.0 - b) + c(1)[k] * r * (1.0 - b) + c(2)[k] * b) * light).clamp(0.0, 1.0))
}
fn hsv(c: u32) -> V3 {
    let [h, s, v] = colour(c);
    let f = |n: f32| {
        let k = (n + h * 6.0) % 6.0;
        v - v * s * k.min(4.0 - k).clamp(0.0, 1.0)
    };
    [f(5.0), f(3.0), f(1.0)]
}

struct Weave { tex: Arc<Tex>, mask: bool }
/// A pattern on a weave, and whether it has colours of its own.
type Pattern = Option<(Arc<Tex>, bool)>;
struct Print { tex: Arc<Tex>, colours: Option<Vec<V3>> }
/// Everything a recipe points to, read.
struct Cloth<'a> {
    r: &'a Recipe,
    parts: Option<Arc<Tex>>,
    base: Option<(Arc<Tex>, bool)>,
    relief: Option<Arc<Tex>>,
    shade: Option<(Arc<Tex>, f32)>,
    weaves: Vec<(Option<Weave>, Vec<Pattern>)>,
    prints: Vec<Vec<Option<Print>>>,
    words: Vec<V3>,
    scale: f32,
}
const TILE: f32 = 12.0;
const MASKS: [u32; 4] = [98, 71, 77, 80];

impl<'a> Cloth<'a> {
    /// `raw`: the model's file, which names the picture that numbers the garment's parts.
    fn new(r: &'a Recipe, s: &Stores, raw: &[u8], ds: &[Drawable]) -> Cloth<'a> {
        let get = |h: Option<Hash>| h.and_then(|h| s.tex(h.0));
        let mut parts = None;
        if !r.z.is_empty() {
            let mut seen = std::collections::HashSet::new();
            for o in [0, 4] {
                for c in raw.get(o..).unwrap_or_default().chunks_exact(8) {
                    let h = u64::from_le_bytes(c.try_into().unwrap());
                    if h >> 32 == 0 || s.format(h) != Some(80) || !seen.insert(h) {
                        continue;
                    }
                    if let Some(t) = s.tex(h) {
                        if t.small(1024).px.chunks_exact(4).all(|p| p[0] <= 33) {
                            parts = Some(t)
                        }
                    }
                }
            }
        }
        let shade = get(r.a).map(|t| {
            let mut v: Vec<u8> = t.small(512).px.chunks_exact(4).map(|p| p[1]).collect();
            let k = v.len() * 9 / 10;
            let top = *v.select_nth_unstable(k).1 as f32 / 255.0;
            (t, top.max(0.05))
        });
        let base = get(r.b).map(|t| (r.k != "Prop" && (r.f != 0 || t.is_mask()), t)).or_else(|| get(r.ab).map(|t| (false, t))).map(|(m, t)| (t, m));
        let weaves = r.z.iter().map(|z| {
            let w = z.t.as_ref().and_then(|t| s.tex(t.0 .0)).map(|tex| Weave { mask: !z.c.is_empty() && MASKS.contains(&tex.format) && tex.is_mask(), tex });
            let l = z.l.iter().map(|l| s.tex(l.0 .0).map(|t| {
                let p = t.small(256);
                let (mut most, mut grey) = (0f32, 0f32);
                for c in p.px.chunks_exact(4) {
                    let v: V3 = [c[0], c[1], c[2]].map(|v| v as f32 / 255.0);
                    let m = (v[0] + v[1] + v[2]) / 3.0;
                    most = most.max(v[1]);
                    grey += v.iter().map(|c| (c - m).abs()).sum::<f32>() / 3.0;
                }
                let own = most > 0.1 && grey / (p.w * p.h) as f32 > 0.04;
                (t, own)
            }));
            (w, l.collect())
        });
        let prints = r.d.iter().map(|d| d.2.iter().map(|l| s.tex(l.0 .0).map(|tex| {
            let m = MASKS.contains(&tex.format) || (l.2.iter().any(|c| c >> 24 != 0) && ![99, 72, 78, 29].contains(&tex.format));
            Print { tex, colours: (m && !l.2.is_empty()).then(|| l.2.iter().map(|&c| hsv(c)).collect()) }
        })).collect());
        // how much cloth one picture width covers
        let (mut a3, mut a2) = (0f64, 0f64);
        for g in ds.iter().flat_map(|d| &d.geometries) {
            let Some(uv) = &g.uvs else { continue };
            for t in g.indices.chunks_exact(3) {
                let p = [0, 1, 2].map(|k| g.positions[t[k] as usize]);
                let q = [0, 1, 2].map(|k| uv[t[k] as usize]);
                let c = cross(sub(p[1], p[0]), sub(p[2], p[0]));
                a3 += dot(c, c).sqrt() as f64 / 2.0;
                a2 += (((q[1][0] - q[0][0]) * (q[2][1] - q[0][1]) - (q[1][1] - q[0][1]) * (q[2][0] - q[0][0])).abs() / 2.0) as f64;
            }
        }
        Cloth {
            parts,
            base,
            relief: get(r.n),
            shade,
            weaves: weaves.collect(),
            prints: prints.collect(),
            words: r.w.iter().map(|c| c.map(|v| v as f32 / 255.0)).collect(),
            scale: (a3 / a2.max(1e-6)).sqrt() as f32,
            r,
        }
    }
    fn colour(&self, uv: [f32; 2], uv2: Option<([f32; 2], f32)>, step: f32) -> V3 {
        let [u, v] = uv;
        let mut o = [0.5; 3];
        if !self.r.z.is_empty() {
            let n = self.parts.as_ref().map_or(0, |t| t.number(u, v) >> 2) as usize;
            if let (Some(z), Some((weave, layers))) = (self.r.z.get(n), self.weaves.get(n)) {
                let own = |k: u32| z.c.iter().find(|c| c.0 == k).map(|c| colour(c.1));
                let c0 = own(0).unwrap_or([0.502; 3]);
                o = mix(c0, own(1).unwrap_or(c0), 0.35);
                let k = self.scale / TILE;
                if let (Some(w), Some(t)) = (weave, &z.t) {
                    let p = w.tex.at(u * t.1 * k, v * t.2 * k, step * (t.1 * k).abs());
                    let c = if w.mask { masked(p, &z.c.iter().map(|c| colour(c.1)).collect::<Vec<_>>()) } else { rgb(p) };
                    o = mix(o, c, t.3);
                }
                for (l, t) in z.l.iter().zip(layers) {
                    let Some((t, own)) = t else { continue };
                    let p = t.at(u * l.1 * k, v * l.2 * k, step * (l.1 * k).abs());
                    let ink = if l.4 >= 0 { colour(l.4 as u32) } else { [1.0; 3] };
                    let m = if *own { p[0].max(p[1]).max(p[2]) } else { p[0] };
                    let c = if *own { std::array::from_fn(|k| p[k] / m.max(1e-3) * ink[k]) } else { ink };
                    o = mix(o, c, (m * l.3).clamp(0.0, 1.0));
                }
            }
        } else if let Some((t, mask)) = &self.base {
            let p = t.at(u, v, step);
            o = if *mask && !self.words.is_empty() { masked(p, &self.words) } else { rgb(p) };
        }
        if let Some((t, top)) = &self.shade {
            let k = 0.55 + 0.45 * (t.at(u, v, step)[1] / top).clamp(0.0, 1.05);
            o = o.map(|c| c * k);
        }
        for (d, prints) in self.r.d.iter().zip(&self.prints) {
            let Some(([x, y], step)) = (if d.0 == 0 { Some((uv, step)) } else { uv2 }) else { continue };
            let (x, y) = place(&d.1, x, y);
            if d.0 != 0 && !((-0.25..1.25).contains(&x) && (-0.25..1.25).contains(&y)) {
                continue;
            }
            for (l, p) in d.2.iter().zip(prints) {
                let Some(p) = p else { continue };
                let (a, b) = place(&l.1, x, y);
                if !((0.0..1.0).contains(&a) && (0.0..1.0).contains(&b)) {
                    continue;
                }
                let c = p.tex.at(a, b, step * growth(&d.1) * growth(&l.1));
                o = mix(o, p.colours.as_ref().map_or(rgb(c), |k| masked(c, k)), (c[3] * l.3).clamp(0.0, 1.0));
            }
        }
        o
    }
}

struct Corner { p: V3, n: V3, uv: [f32; 2], uv2: Option<[f32; 2]> }
struct Tri { c: [Corner; 3], tex: Option<Arc<Tex>>, glass: bool, ink: Option<V3> }

/// A watch's face: its glass with the face laid on it, 12 o'clock up (+z) and 3 o'clock to +x, and two hands at ten past ten.
fn face(g: &crate::model::Geometry, at: [f32; 3], hands: bool, cloth: &Cloth) -> Vec<Tri> {
    let (mut lo, mut hi) = ([f32::MAX; 3], [f32::MIN; 3]);
    for p in &g.positions {
        for k in 0..3 {
            lo[k] = lo[k].min(p[k]);
            hi[k] = hi[k].max(p[k]);
        }
    }
    let mid: V3 = std::array::from_fn(|k| (lo[k] + hi[k]) / 2.0);
    let rad = (hi[0] - lo[0]).max(hi[2] - lo[2]) / 2.0;
    if !(rad > 1e-5) {
        return Vec::new();
    }
    let [cu, cv, half] = at;
    let uv = |p: V3| [cu + (p[0] - mid[0]) / rad * half, cv - (p[2] - mid[2]) / rad * half];
    // the side it faces: where its normals point
    let ny: f32 = g.normals.iter().map(|n| n[1]).sum();
    let front: V3 = [0.0, if ny > 0.0 { 1.0 } else { -1.0 }, 0.0];
    let corner = |p: V3, uv: [f32; 2]| Corner { p, n: front, uv, uv2: None };
    let mut out: Vec<Tri> = g.indices.chunks_exact(3).map(|t| {
        let c = [0, 1, 2].map(|k| { let p = g.positions[t[k] as usize]; corner(p, uv(p)) });
        Tri { c, tex: None, glass: false, ink: None }
    }).collect();
    if hands {
        // dark hands on a light face, light ones on a dark face
        let mut light = 0.0;
        for k in 0..12 {
            let a = k as f32 * 0.5236;
            let c = cloth.colour([cu + a.sin() * half * 0.55, cv - a.cos() * half * 0.55], None, 0.002);
            light += (0.3 * c[0] + 0.59 * c[1] + 0.11 * c[2]) / 12.0;
        }
        let ink = if light > 0.42 { [0.07, 0.07, 0.08] } else { [0.93, 0.93, 0.9] };
        let top = if front[1] < 0.0 { lo[1] } else { hi[1] };
        for (deg, len, width, lift) in [(-56.0f32, 0.5f32, 0.085f32, 0.0002f32), (50.0, 0.76, 0.055, 0.00035)] {
            let a = deg.to_radians();
            let d = [a.sin(), a.cos()];
            let s = [d[1] * width * rad / 2.0, -d[0] * width * rad / 2.0];
            let y = top + front[1] * lift;
            let at = |along: f32, side: f32| [mid[0] + d[0] * along * rad + s[0] * side, y, mid[2] + d[1] * along * rad + s[1] * side];
            let q = [at(-0.14, -1.0), at(-0.14, 1.0), at(len, 0.6), at(len, -0.6)];
            for t in [[0, 1, 2], [0, 2, 3]] {
                out.push(Tri { c: t.map(|k| corner(q[k], [cu, cv])), tex: None, glass: false, ink: Some(ink) });
            }
        }
    }
    out
}

fn reach(pts: &[V3], a: V3) -> (f32, f32) {
    pts.iter().map(|&p| dot(p, a)).fold((f32::MAX, f32::MIN), |(a, b), v| (a.min(v), b.max(v)))
}

/// Where to stand: right, up, and towards the eye.
fn view(r: &Recipe, pts: &[V3]) -> (V3, V3, V3) {
    let [az, el] = r.view.unwrap_or(match r.k.as_str() {
        "Hats & Caps" => [35.0, 14.0],
        "Helmets" => [35.0, 10.0],
        "Masks" => [22.0, 5.0],
        "Glasses" => [28.0, 14.0],
        "Shoes" => [58.0, 22.0],
        "Socks" => [50.0, 12.0],
        "Headphones & Earbuds" => [35.0, 12.0],
        "Bags" => [25.0, 12.0],
        "Prop" => [28.0, 20.0],
        _ => [0.0, 4.0],
    }).map(f32::to_radians);
    let mut d = [az.sin() * el.cos(), -az.cos() * el.cos(), el.sin()];
    let mut up = None;
    if let Some(v) = r.dir {
        d = unit(v);
    } else if r.auto {
        let e: V3 = std::array::from_fn(|k| {
            let mut a = [0.0; 3];
            a[k] = 1.0;
            let (lo, hi) = reach(pts, a);
            hi - lo
        });
        let mut o = [0, 1, 2];
        o.sort_by(|&a, &b| e[a].total_cmp(&e[b]));
        let thin = o[0];
        if e[thin] < 0.3 * e[o[1]] { // flat things are looked at from their flat side
            let mut u = [0.0; 3];
            u[if thin == 2 { o[2] } else { 2 }] = 1.0;
            d = [0.0; 3];
            d[thin] = if thin == 1 { -1.0 } else { 1.0 } * r.flip.unwrap_or(1.0);
            if r.flat == 0 {
                if let Some(k) = (0..3).find(|&k| k != thin && u[k] < 0.5) {
                    d[k] = 0.28;
                }
            }
            d = unit(std::array::from_fn(|k| d[k] + u[k] * 0.18));
            up = Some(u);
        }
    }
    let up = up.unwrap_or(if d[2].abs() > 0.999 { [0.0, 1.0, 0.0] } else { [0.0, 0.0, 1.0] });
    let right = unit(cross(up, d));
    let top = cross(d, right);
    let (s, c) = r.roll.to_radians().sin_cos();
    (add3(right, c, top, s, d, 0.0), add3(top, c, right, -s, d, 0.0), d)
}

/// Calls `f` for each point of a size x size grid inside the triangle, with its place, three weights and depth.
fn fill(p: [V3; 3], size: usize, mut f: impl FnMut(usize, V3, f32)) {
    let area = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[1][1] - p[0][1]) * (p[2][0] - p[0][0]);
    if area.abs() < 1e-9 || !area.is_finite() {
        return;
    }
    let span = |k: usize| {
        let (a, b) = p.iter().fold((f32::MAX, f32::MIN), |(a, b), v| (a.min(v[k]), b.max(v[k])));
        ((a - 0.5).ceil().max(0.0) as usize, ((b - 0.5).floor() + 1.0).clamp(0.0, size as f32) as usize)
    };
    let ((x0, x1), (y0, y1)) = (span(0), span(1));
    for y in y0..y1 {
        for x in x0..x1 {
            let (px, py) = (x as f32 + 0.5, y as f32 + 0.5);
            let e = |a: V3, b: V3| ((b[0] - a[0]) * (py - a[1]) - (b[1] - a[1]) * (px - a[0])) / area;
            let w = [e(p[1], p[2]), e(p[2], p[0]), e(p[0], p[1])];
            if w.iter().all(|&v| v >= -1e-5) {
                f(y * size + x, w, w[0] * p[0][2] + w[1] * p[1][2] + w[2] * p[2][2])
            }
        }
    }
}

/// A picture the game has itself: its middle, three wide and two high.
fn photo(t: &Tex, size: usize) -> Option<Vec<u8>> {
    let (w, h) = (t.levels[0].w as f32, t.levels[0].h as f32);
    let (part, high) = ((1.5 * h / w).min(1.0), size * 2 / 3);
    let mut px = vec![0u8; size * size * 4];
    for y in 0..high {
        for x in 0..size {
            let c = t.at(0.5 + ((x as f32 + 0.5) / size as f32 - 0.5) * part, (y as f32 + 0.5) / high as f32, part / size as f32);
            let o = ((y + (size - high) / 2) * size + x) * 4;
            px[o..o + 4].copy_from_slice(&[c[0], c[1], c[2], 1.0].map(|v| (v * 255.0 + 0.5) as u8));
        }
    }
    Some(px)
}

/// The shader of a watch's glass (only watches have it): the game shows the face on it.
const WATCH_GLASS: u32 = 0x1F74_7353;

/// Points across one pixel.
const FINE: usize = 3;

/// The picture, `size` x `size` in RGBA, see-through around the thing. None: there is nothing to see.
pub fn draw(r: &Recipe, ds: &[Drawable], stores: &Stores, raw: &[u8], size: usize) -> Option<Vec<u8>> {
    if r.k == "Photo" {
        return photo(&*stores.tex(r.b?.0)?, size);
    }
    let cloth = Cloth::new(r, stores, raw, ds);
    let prop = r.k == "Prop" && r.b.is_none();
    let mut tris = Vec::new();
    for d in ds {
        for g in &d.geometries {
            // a watch's glass: the game shows the face on it, printed in the watch's colours
            if d.kinds.get(g.shader) == Some(&WATCH_GLASS) {
                if let Some([u, v, half, hands]) = r.dial {
                    tris.extend(face(g, [u, v, half], hands != 0.0, &cloth));
                }
                continue;
            }
            let tex = if prop && r.tint.is_none() { d.diffuse.get(g.shader).copied().flatten().filter(|&h| h != crate::model::NO_TEXTURE).and_then(|h| stores.tex(h)) } else { None };
            // the game's stand-in for a surface without a picture of its own: wholly see-through
            let glass = tex.as_ref().is_some_and(|t| t.small(1).px[3] == 0 && t.levels[0].w <= 4);
            if glass && r.glass.is_none() {
                continue;
            }
            for t in g.indices.chunks_exact(3) {
                let q = [0, 1, 2].map(|k| g.positions[t[k] as usize]);
                let face = unit(cross(sub(q[1], q[0]), sub(q[2], q[0])));
                let c = [0, 1, 2].map(|k| {
                    let i = t[k] as usize;
                    Corner { p: q[k], n: g.normals.get(i).copied().unwrap_or(face), uv: g.uvs.as_ref().map_or([0.0; 2], |u| u[i]), uv2: g.uvs2.as_ref().map(|u| u[i]) }
                });
                if q.iter().flatten().all(|v| v.is_finite()) {
                    tris.push(Tri { c, tex: tex.clone(), glass, ink: None })
                }
            }
        }
    }
    if let Some((k, lo, hi)) = r.crop.or((r.half != 0).then_some((0, 0.0, 0.5))) {
        let (a, b) = tris.iter().flat_map(|t| &t.c).fold((f32::MAX, f32::MIN), |(a, b), c| (a.min(c.p[k]), b.max(c.p[k])));
        tris.retain(|t| t.c.iter().all(|c| (a + (b - a) * lo..=a + (b - a) * hi).contains(&c.p[k])));
    }
    if tris.is_empty() {
        return None;
    }
    let pts: Vec<V3> = tris.iter().flat_map(|t| t.c.iter().map(|c| c.p)).collect();
    let (right, up, toward) = view(r, &pts);
    let n = size * FINE;
    // the middle and the scale of a square around everything
    let frame = |x: V3, y: V3| {
        let (h, v) = (reach(&pts, x), reach(&pts, y));
        ((h.0 + h.1) / 2.0, (v.0 + v.1) / 2.0, n as f32 / ((h.1 - h.0).max(v.1 - v.0) * 1.04).max(1e-9))
    };
    let onto = |p: V3, x: V3, y: V3, z: V3, f: (f32, f32, f32)| [(dot(p, x) - f.0) * f.2 + n as f32 / 2.0, n as f32 / 2.0 - (dot(p, y) - f.1) * f.2, dot(p, z) * f.2];
    let aim = |v: V3| unit(add3(right, v[0], up, v[1], toward, v[2]));
    let lights = [(aim([-0.5, 0.75, 0.6]), 0.92), (aim([0.8, 0.2, 0.5]), 0.29), (aim([0.0, 0.9, -0.6]), 0.38)];
    // what the main light reaches
    let lz = lights[0].0;
    let lx = unit(cross(up, lz));
    let ly = cross(lz, lx);
    let lf = frame(lx, ly);
    let mut lit = vec![f32::MIN; n * n];
    for t in &tris {
        fill([0, 1, 2].map(|k| onto(t.c[k].p, lx, ly, lz, lf)), n, |i, _, z| lit[i] = lit[i].max(z));
    }
    let f = frame(right, up);
    let mut depth = vec![f32::MIN; n * n];
    let mut who = vec![(u32::MAX, [0f32; 3]); n * n];
    for (k, t) in tris.iter().enumerate() {
        fill([0, 1, 2].map(|k| onto(t.c[k].p, right, up, toward, f)), n, |i, w, z| {
            if z > depth[i] {
                depth[i] = z;
                who[i] = (k as u32, w);
            }
        });
    }
    let (all_metal, all_rough) = match () {
        _ if r.tint.is_some() => (0.6f32, 0.3f32),
        _ if r.g != 0 => (0.55, 0.35),
        _ if prop => (0.0, r.rough.unwrap_or(0.5)),
        _ => (0.0, 0.85),
    };
    let mut out = vec![[0f32; 4]; n * n];
    for (i, &(k, w)) in who.iter().enumerate() {
        if k == u32::MAX {
            continue;
        }
        let t = &tris[k as usize];
        let (metal, rough) = if t.glass { (0.0, 0.25) } else { (all_metal, all_rough) };
        let c = &t.c;
        let blend = |f: &dyn Fn(&Corner) -> f32| f(&c[0]) * w[0] + f(&c[1]) * w[1] + f(&c[2]) * w[2];
        let uv = [blend(&|c| c.uv[0]), blend(&|c| c.uv[1])];
        let p: V3 = std::array::from_fn(|k| blend(&|c| c.p[k]));
        let mut nn = unit(std::array::from_fn(|k| blend(&|c| c.n[k])));
        let (e1, e2) = (sub(c[1].p, c[0].p), sub(c[2].p, c[0].p));
        let sides = |f: fn(&Corner) -> [f32; 2]| {
            let q = [f(&c[0]), f(&c[1]), f(&c[2])];
            let s = [1, 2].map(|k| [q[k][0] - q[0][0], q[k][1] - q[0][1]]);
            (s[0], s[1], s[0][0] * s[1][1] - s[0][1] * s[1][0])
        };
        let (u1, u2, det) = sides(|c| c.uv);
        let cr = cross(e1, e2);
        // how much of a picture one point covers, seen head on
        let step = |det: f32| (det.abs() / dot(cr, cr).sqrt().max(1e-12)).sqrt() / f.2;
        let second = |c: &Corner| c.uv2.unwrap_or_default();
        let uv2 = c[0].uv2.map(|_| ([0, 1].map(|k| blend(&|c| second(c)[k])), step(sides(second).2)));
        let step = step(det);
        if let (Some(m), true) = (&cloth.relief, det.abs() > 1e-14) {
            let q = m.at(uv[0], uv[1], step);
            let x = if matches!(m.format, 83 | 84) || m.small(1).px[3] > 250 { q[0] } else { q[3] } * 2.0 - 1.0;
            let y = q[1] * 2.0 - 1.0;
            let z = (1.0 - x * x - y * y).max(0.0).sqrt();
            let tu = unit(std::array::from_fn(|k| (e1[k] * u2[1] - e2[k] * u1[1]) / det));
            let tv = unit(std::array::from_fn(|k| (e2[k] * u1[0] - e1[k] * u2[0]) / det));
            nn = unit(add3(tu, x * 0.8, tv, y * 0.8, nn, z.max(0.1)));
        }
        if dot(nn, toward) < -0.1 {
            nn = nn.map(|v| -v) // the inside of a sleeve
        }
        let seen = if let Some(ink) = t.ink { ink.map(linear) } else { r.tint.unwrap_or_else(|| if let (true, Some(c)) = (t.glass, r.glass) { c.map(|v| v as f32 / 255.0) } else if prop { {
            let c = t.tex.as_ref().map_or([0.8; 3], |t| rgb(t.at(uv[0], uv[1], step)));
            r.dye.map_or(c, |d| std::array::from_fn(|k| c[k] * d[k] as f32 / 255.0))
        } } else { cloth.colour(uv, uv2, step) }.map(linear)) };
        // is something between this point and the main light?
        let q = onto(p, lx, ly, lz, lf);
        let soft = (n / 100) as i32;
        let (mut open, mut of) = (0f32, 0f32);
        for (dx, dy) in (-2..=2).flat_map(|y| (-2..=2).map(move |x| (x, y))) {
            let (x, y) = (q[0] as i32 + dx * soft, q[1] as i32 + dy * soft);
            if (0..n as i32).contains(&x) && (0..n as i32).contains(&y) {
                of += 1.0;
                let slack = n as f32 * 0.012 + ((dx.abs() + dy.abs()) * soft) as f32;
                open += (lit[y as usize * n + x as usize] < q[2] + slack) as u8 as f32;
            }
        }
        let open = if of > 0.0 { open / of } else { 1.0 };
        let f0: V3 = seen.map(|c| 0.04 * (1.0 - metal) + c * metal);
        let around = 0.5 * (0.72 + 0.28 * dot(nn, up));
        let mut c: V3 = std::array::from_fn(|k| (seen[k] * (1.0 - metal) + f0[k]) * around);
        for (j, &(l, e)) in lights.iter().enumerate() {
            let nl = dot(nn, l);
            if nl <= 0.0 {
                continue;
            }
            let e = e * nl * if j == 0 { open } else { 1.0 };
            let h = unit(std::array::from_fn(|k| l[k] + toward[k]));
            let (nh, nv, a) = (dot(nn, h).max(0.0), dot(nn, toward).max(0.05), rough * rough);
            let b = nh * nh * (a * a - 1.0) + 1.0;
            let g = |v: f32| v * (1.0 - a / 2.0) + a / 2.0;
            let shine = (a * a / (b * b) / (4.0 * g(nl) * g(nv))).min(20.0);
            for k in 0..3 {
                c[k] += e * (seen[k] * (1.0 - metal) + f0[k] * shine)
            }
        }
        let c = c.map(|v| srgb(v.clamp(0.0, 1.0)));
        out[i] = [c[0], c[1], c[2], 1.0];
    }
    let mut px = Vec::with_capacity(size * size * 4);
    for y in 0..size {
        for x in 0..size {
            let mut s = [0f32; 4];
            for j in 0..FINE * FINE {
                let p = out[(y * FINE + j / FINE) * n + x * FINE + j % FINE];
                for k in 0..4 {
                    s[k] += p[k]
                }
            }
            let a = s[3].max(1.0);
            px.extend([s[0] / a, s[1] / a, s[2] / a, s[3] / (FINE * FINE) as f32].map(|v| (v * 255.0 + 0.5) as u8));
        }
    }
    Some(px)
}
