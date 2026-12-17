//! Pixels, with ever smaller copies so that a fine weave doesn't sparkle.
pub struct Level { pub w: usize, pub h: usize, pub px: Vec<u8> }
pub struct Tex { pub format: u32, pub levels: Vec<Level> }

impl Tex {
    pub fn new(w: usize, h: usize, format: u32, px: Vec<u8>) -> Tex {
        let mut levels = vec![Level { w, h, px }];
        while levels.last().is_some_and(|l| l.w > 1 || l.h > 1) {
            let l = levels.last().unwrap();
            let (w, h) = ((l.w / 2).max(1), (l.h / 2).max(1));
            let mut px = vec![0u8; w * h * 4];
            for y in 0..h {
                let (y0, y1) = ((2 * y).min(l.h - 1), (2 * y + 1).min(l.h - 1));
                for x in 0..w {
                    let (x0, x1) = ((2 * x).min(l.w - 1), (2 * x + 1).min(l.w - 1));
                    for c in 0..4 {
                        let s: u32 = [(x0, y0), (x1, y0), (x0, y1), (x1, y1)].iter().map(|&(x, y)| l.px[(y * l.w + x) * 4 + c] as u32).sum();
                        px[(y * w + x) * 4 + c] = ((s + 2) / 4) as u8;
                    }
                }
            }
            levels.push(Level { w, h, px });
        }
        Tex { format, levels }
    }
    /// The colour at (u, v), repeating; `step` is how much of the picture one point of ours covers.
    pub fn at(&self, u: f32, v: f32, step: f32) -> [f32; 4] {
        let l0 = &self.levels[0];
        let lod = (step * l0.w.max(l0.h) as f32).max(1.0).log2().round() as usize;
        let l = &self.levels[lod.min(self.levels.len() - 1)];
        let (x, y) = (u.rem_euclid(1.0) * l.w as f32 - 0.5, v.rem_euclid(1.0) * l.h as f32 - 0.5);
        let (fx, fy) = (x - x.floor(), y - y.floor());
        let (x0, y0) = (x.floor().rem_euclid(l.w as f32) as usize % l.w, y.floor().rem_euclid(l.h as f32) as usize % l.h);
        let (x1, y1) = ((x0 + 1) % l.w, (y0 + 1) % l.h);
        let p = |x: usize, y: usize, c: usize| l.px[(y * l.w + x) * 4 + c] as f32 / 255.0;
        std::array::from_fn(|c| {
            (p(x0, y0, c) * (1.0 - fx) + p(x1, y0, c) * fx) * (1.0 - fy) + (p(x0, y1, c) * (1.0 - fx) + p(x1, y1, c) * fx) * fy
        })
    }
    /// The stored red at (u, v), not smoothed: numbers of parts, not colours.
    pub fn number(&self, u: f32, v: f32) -> u8 {
        let l = &self.levels[0];
        let (x, y) = ((u.rem_euclid(1.0) * l.w as f32) as usize % l.w, (v.rem_euclid(1.0) * l.h as f32) as usize % l.h);
        l.px[(y * l.w + x) * 4]
    }
    /// A copy no larger than `most`, to look at as a whole.
    pub fn small(&self, most: usize) -> &Level {
        self.levels.iter().find(|l| l.w.max(l.h) <= most).unwrap_or(self.levels.last().unwrap())
    }
    /// Whether the picture says where each colour goes instead of being the colours.
    pub fn is_mask(&self) -> bool {
        let l = self.small(512);
        let n = (l.w * l.h) as f32;
        let (mut both, mut red, mut green) = (0.0, 0.0, 0.0);
        for p in l.px.chunks_exact(4) {
            let c = |k: usize| p[k] as f32 / 255.0;
            let ends = |v: f32, e: f32| v < e || v > 1.0 - e;
            both += ((c(1) - 0.5).abs() < 0.2 && ends(c(0), 0.15) && ends(c(2), 0.15)) as u8 as f32;
            red += ends(c(0), 0.1) as u8 as f32;
            green += c(1);
        }
        both / n > 0.8 || (red / n > 0.8 && (green / n - 0.5).abs() < 0.12)
    }
}
