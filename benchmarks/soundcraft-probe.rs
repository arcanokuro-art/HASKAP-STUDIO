// Copia este archivo a crates/dsp/examples/haskap_probe.rs en el clon de SoundCraft.
// Ejecuta: cargo run --locked --release -p soundcraft-dsp --example haskap_probe
use std::{hint::black_box, time::Instant};

const FRAMES: usize = 96_000;
const NOTES: [(usize, u8, u8); 4] = [(0, 60, 100), (4, 64, 88), (8, 67, 100), (12, 72, 88)];

fn main() {
    for count in [1, 8, 32] {
        let mut durations = Vec::new();
        for iteration in 0..21 {
            let start = Instant::now();
            let mut mixture = vec![0.0f32; FRAMES * 2];
            let mut stereo = [vec![0.0f32; FRAMES], vec![0.0f32; FRAMES]];
            for _ in 0..count {
                let mut synth = soundcraft_dsp::create("subtractive_synth")
                    .expect("SoundCraft subtractive synthesizer is required");
                synth.prepare(48_000.0, FRAMES, stereo.len());
                for output in &mut stereo {
                    output.fill(0.0);
                }
                for (step, pitch, velocity) in NOTES {
                    synth.note_on(step * 6000, pitch, velocity);
                    if step + 4 < 16 {
                        synth.note_off((step + 4) * 6000, pitch);
                    }
                }
                synth.process(&mut stereo, FRAMES);
                for (frame, pair) in mixture.chunks_exact_mut(2).enumerate() {
                    pair[0] += stereo[0][frame];
                    pair[1] += stereo[1][frame];
                }
            }
            assert!(mixture.iter().any(|sample| sample.abs() > 0.001));
            black_box(mixture);
            if iteration > 0 {
                durations.push(start.elapsed().as_secs_f64() * 1000.0);
            }
        }
        durations.sort_by(f64::total_cmp);
        println!(
            "{count} canales: mediana {:.3} ms, p95 {:.3} ms",
            durations[9], durations[18]
        );
    }
}
