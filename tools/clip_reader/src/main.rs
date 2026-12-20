use anyhow::{ensure, Result};
use std::io::Write;

#[allow(dead_code)]
#[path="../../../.dev/rage/rage-tools-vi-main/crates/rage-formats/src/anim_sixng.rs"]
mod anim;

const ROTATION: u32 = 0x98e1750c;

fn joaat(s: &str) -> u32 {
    let mut h = 0u32;
    for b in s.to_ascii_lowercase().bytes() {
        h = h.wrapping_add(b as u32).wrapping_mul(1025);
        h ^= h >> 6;
    }
    h = h.wrapping_mul(9);
    (h ^ (h >> 11)).wrapping_mul(32769)
}

fn main() -> Result<()> {
    if let Some(path) = std::env::args().nth(1) {
        let blob = std::fs::read(path)?;
        ensure!(blob.len() >= 16 && blob.starts_with(b"RSC8"));
        let dict = anim::ClipDictionary::parse(&blob[16..])?;
        ensure!(dict.clips.len() == 4);
        for clip in &dict.clips {
            println!("clip {} {}", clip.name, clip.duration);
            for track in anim::clip_tracks(&dict, clip) {
                ensure!(track.kind == ROTATION);
                for q in &track.values {
                    println!("{} {} {} {} {}", track.bone, q[0], q[1], q[2], q[3]);
                }
            }
        }
        return Ok(());
    }

    for name in ["idle", "walk", "run", "aim"] {
        let base = format!(".dev/clipstudy/{name}");
        let dict = anim::ClipDictionary::parse(&std::fs::read(format!("{base}.bin"))?)?;
        let wanted = match name {
            "idle" => "pack:/idle.clip",
            "aim" => "pack:/gameplay@combat@generic@normal@stand@ironsight@lf_rh_sweep_intro@handgun@1h_hip/aim_0.clip",
            _ => "pack:/move.clip",
        };
        let clip = dict.clips.iter().find(|c| c.name == wanted)
            .ok_or_else(|| anyhow::anyhow!("missing {wanted}"))?;
        ensure!(clip.pending.is_empty());
        let tracks = anim::clip_tracks(&dict, clip);
        let mut out = std::fs::File::create(format!("{base}.tracks"))?;
        for track in tracks.iter().filter(|t| t.kind == ROTATION) {
            for (time, q) in track.times.iter().zip(&track.values) {
                writeln!(out, "{} {} {} {} {} {}", track.bone, time, q[0], q[1], q[2], q[3])?;
            }
        }
    }
    Ok(())
}
