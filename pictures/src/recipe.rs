//! What each thing is made of: numbers only (which model, which weave, which colours). Everything they point to is
//! read from your own game. Made on the author's PC from the game's own lists.
use serde::{Deserialize, Deserializer};
use std::collections::HashMap;

#[derive(Clone, Copy)]
pub struct Hash(pub u64);
impl<'d> Deserialize<'d> for Hash {
    fn deserialize<D: Deserializer<'d>>(d: D) -> Result<Hash, D::Error> {
        u64::from_str_radix(&String::deserialize(d)?, 16).map(Hash).map_err(serde::de::Error::custom)
    }
}

#[derive(Deserialize, Default)]
#[serde(default)]
pub struct Zone {
    /// colours: place, colour
    pub c: Vec<(u32, u32)>,
    /// weave: picture, size across, size down, strength
    pub t: Option<(Hash, f32, f32, f32)>,
    /// patterns on it: picture, size across, size down, strength, ink (-1: its own)
    pub l: Vec<(Hash, f32, f32, f32, i64)>,
}
/// One layer of a print: picture, place, colours, strength.
#[derive(Deserialize)]
pub struct Layer(pub Hash, pub [f32; 6], pub Vec<u32>, pub f32);

#[derive(Deserialize, Default)]
#[serde(default)]
pub struct Recipe {
    /// model
    pub m: usize,
    /// kind: how to look at it
    pub k: String,
    /// colours
    pub b: Option<Hash>,
    /// relief
    pub n: Option<Hash>,
    /// soft shadows
    pub a: Option<Hash>,
    /// colours when nothing else gives them
    pub ab: Option<Hash>,
    /// `b` is a mask
    pub f: u8,
    /// shines
    pub g: u8,
    /// one of a pair
    pub half: u8,
    /// colours of a mask, from the thing's own words
    pub w: Vec<[u8; 3]>,
    pub z: Vec<Zone>,
    /// prints: on which coordinates, place, layers
    pub d: Vec<(u8, [f32; 6], Vec<Layer>)>,
    pub auto: bool,
    pub flat: u8,
    pub flip: Option<f32>,
    pub view: Option<[f32; 2]>,
    pub dir: Option<[f32; 3]>,
    pub roll: f32,
    pub rough: Option<f32>,
    pub tint: Option<[f32; 3]>,
    /// what the game colours by itself
    pub dye: Option<[u8; 3]>,
    /// the colour of its glass; none: look through it
    pub glass: Option<[u8; 3]>,
    pub crop: Option<(usize, f32, f32)>,
    /// a watch's face, printed in its colours but shown by the game on its glass: middle across, middle down, half its
    /// size (all as parts of the picture), and whether it gets hands (not on a digital one)
    pub dial: Option<[f32; 4]>,
}
#[derive(Deserialize)]
pub struct Book {
    pub models: Vec<String>,
    pub items: HashMap<String, Recipe>,
}

pub fn book() -> Book {
    serde_json::from_reader(flate2::read::GzDecoder::new(&include_bytes!("recipes.json.gz")[..])).expect("the recipes are whole")
}
