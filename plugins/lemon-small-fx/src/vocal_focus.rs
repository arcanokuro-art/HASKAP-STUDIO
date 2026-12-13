// SPDX-License-Identifier: GPL-3.0-or-later

//! An original vocal channel strip, with stereo-linked dynamics and parallel ambience.

use nih_plug::prelude::*;
use os_engine::effects::reverb::{self, Reverb};
use os_ui::Rect;

use crate::{Card, Control, Kind, Mark, Setting, SmallFx, Sound, Spec};

const fn setting(id: &'static str, name: &'static str, range: (i32, i32), start: i32) -> Setting {
    Setting { id, name, range, start, magnet: Some(0) }
}

const SETTINGS: [Setting; 9] = [
    setting("body", "Cuerpo", (-12, 12), 0),
    setting("air", "Brillo", (-12, 12), 0),
    setting("compression", "Compresión", (0, 100), 20),
    setting("deess", "Sibilancia", (0, 100), 15),
    setting("room", "Ambiente", (0, 100), 0),
    setting("echo", "Eco", (0, 100), 0),
    setting("width", "Doblaje", (0, 100), 0),
    setting("output", "Salida", (-18, 12), 0),
    Setting { id: "division", name: "División del eco", range: (0, 2), start: 1, magnet: None },
];
const DIVISIONS: [&str; 3] = ["1/16", "1/8", "1/4"];

const fn knob(id: &'static str, caption: &'static str, cx: f32, cy: f32, bipolar: bool) -> Control {
    Control::Knob { id, cx, cy, r: 21.0, caption, bipolar }
}

const CARDS: &[Card] = &[
    Card { x0: 10.0, x1: 183.0, y0: 30.0, y1: 228.0, heading: "TONO Y DINÁMICA" },
    Card { x0: 191.0, x1: 365.0, y0: 30.0, y1: 228.0, heading: "ESPACIO" },
    Card { x0: 373.0, x1: 465.0, y0: 30.0, y1: 228.0, heading: "NIVEL" },
];
const CONTROLS: &[Control] = &[
    knob("body", "CUERPO", 56.0, 83.0, true),
    knob("air", "BRILLO", 137.0, 83.0, true),
    knob("compression", "COMPRESIÓN", 56.0, 171.0, false),
    knob("deess", "DE-ESSER", 137.0, 171.0, false),
    knob("room", "AMBIENTE", 237.0, 83.0, false),
    knob("width", "DOBLAJE", 319.0, 83.0, false),
    knob("echo", "ECO", 237.0, 171.0, false),
    Control::Choice { id: "division", x: 294.0, top: 152.0, names: &DIVISIONS },
    knob("output", "SALIDA", 419.0, 83.0, true),
];

pub const SPEC: &Spec = &Spec {
    name: "Lemon Vocal Focus",
    word: "VOCAL FOCUS",
    about: "Efecto vocal nativo de Lemon Studio",
    settings: &SETTINGS,
    version: Some(1),
    any_version: false,
    fields: &[],
    tail: &[],
    blank: None,
    locate: None,
    size: (476, 269),
    cards: CARDS,
    controls: CONTROLS,
    display: None,
    mark: Mark { x: 465.0, y: 249.0, anchor: 1.0, stacked: false },
    hint: Some(Rect::new(10.0, 238.0, 245.0, 21.0)),
    labels: &[],
    text: |index, value| match index {
        0 | 1 | 7 => format!("{value:+} dB"),
        8 => DIVISIONS[value.clamp(0, 2) as usize].into(),
        _ => format!("{value} %"),
    },
    parse: |index, input| {
        if index == 8 {
            return DIVISIONS.iter().position(|name| *name == input.trim()).map(|i| i as i32);
        }
        let value = crate::params::leading_number(input)?;
        let (lo, hi) = SETTINGS[index].range;
        Some((value.round() as i32).clamp(lo, hi))
    },
    sound: |rate, values| Box::new(Vocal::new(rate, values)),
    rings: true,
};

struct Vocal {
    rate: u32,
    bpm: f64,
    room: Reverb,
    echo: Vec<[f32; 2]>,
    double: Vec<[f32; 2]>,
    echo_pos: usize,
    double_pos: usize,
    low: [f32; 2],
    high_base: [f32; 2],
    ess_base: [f32; 2],
    envelope: f32,
    ess_envelope: f32,
    target: [f32; 8],
    current: [f32; 8],
    division: usize,
    delay: f32,
}

fn pole(rate: u32, hz: f32) -> f32 {
    1.0 - (-std::f32::consts::TAU * hz / rate as f32).exp()
}

fn gain(db: f32) -> f32 {
    10.0_f32.powf(db / 20.0)
}

impl Vocal {
    fn new(rate: u32, values: &[i32]) -> Self {
        let rate = rate.max(1);
        let mut settings = reverb::Settings::default();
        for (index, value) in [(reverb::DRY, 0), (reverb::EARLY, 52), (reverb::WET, 100), (reverb::LOW_CUT, 180),
            (reverb::HIGH_CUT, 64), (reverb::PREDELAY, 8), (reverb::ROOM, 35), (reverb::DECAY, 19)] {
            settings.knobs[index] = value;
        }
        let frames = rate as usize;
        let mut voice = Self {
            rate, bpm: 120.0, room: Reverb::new(rate, settings, 120.0),
            echo: vec![[0.0; 2]; 2 * frames + 2], double: vec![[0.0; 2]; frames / 20 + 2],
            echo_pos: 0, double_pos: 0, low: [0.0; 2], high_base: [0.0; 2], ess_base: [0.0; 2],
            envelope: 0.0, ess_envelope: 0.0, target: [0.0; 8], current: [0.0; 8], division: 1, delay: 1.0,
        };
        voice.set(values);
        voice.current = voice.target;
        voice.delay = voice.echo_samples();
        voice
    }

    fn echo_samples(&self) -> f32 {
        (self.rate as f64 * 60.0 / self.bpm * [0.25, 0.5, 1.0][self.division]) as f32
    }
}

impl Sound for Vocal {
    fn set(&mut self, v: &[i32]) {
        self.target = [
            gain(v[0] as f32) - 1.0, gain(v[1] as f32) - 1.0,
            v[2] as f32 / 100.0, v[3] as f32 / 100.0, v[4] as f32 / 100.0,
            v[5] as f32 / 100.0, v[6] as f32 / 100.0, gain(v[7] as f32),
        ];
        self.division = v[8].clamp(0, 2) as usize;
    }

    fn set_sample_rate(&mut self, rate: u32) {
        let to_db = |g: f32| (20.0 * g.log10()).round() as i32;
        let [body, air, comp, ess, room, echo, width, output] = self.target;
        let values = [to_db(1.0 + body), to_db(1.0 + air), (comp * 100.0).round() as i32,
            (ess * 100.0).round() as i32, (room * 100.0).round() as i32, (echo * 100.0).round() as i32,
            (width * 100.0).round() as i32, to_db(output), self.division as i32];
        let bpm = self.bpm;
        *self = Self::new(rate, &values);
        self.bpm = bpm;
        self.delay = self.echo_samples();
    }

    fn set_tempo(&mut self, bpm: f64) {
        if bpm.is_finite() {
            self.bpm = bpm.clamp(30.0, 500.0);
        }
    }

    fn reset(&mut self) {
        self.room.clear();
        self.echo.fill([0.0; 2]);
        self.double.fill([0.0; 2]);
        self.echo_pos = 0;
        self.double_pos = 0;
        self.low = [0.0; 2];
        self.high_base = [0.0; 2];
        self.ess_base = [0.0; 2];
        self.envelope = 0.0;
        self.ess_envelope = 0.0;
        self.delay = self.echo_samples();
        self.current = self.target;
    }

    fn process(&mut self, left: &mut [f32], right: &mut [f32]) {
        let (low_pole, high_pole, ess_pole) = (pole(self.rate, 230.0), pole(self.rate, 4200.0), pole(self.rate, 5800.0));
        let (attack, release, smooth) = (pole(self.rate, 40.0), pole(self.rate, 2.0), pole(self.rate, 12.0));
        let echo_target = self.echo_samples();
        let (echo_len, double_len) = (self.echo.len(), self.double.len());
        let double_taps = [0.013, 0.021].map(|s| ((s * self.rate as f32) as usize).clamp(1, double_len - 1));
        for (l, r) in left.iter_mut().zip(right) {
            for (value, target) in self.current.iter_mut().zip(self.target) {
                *value += smooth * (target - *value);
            }
            let [body, air, comp, deess, room, echo_mix, width, output] = self.current;
            let mut dry = [*l, *r];
            let mut sib = [0.0; 2];
            for c in 0..2 {
                let input = dry[c];
                self.low[c] += low_pole * (input - self.low[c]);
                self.high_base[c] += high_pole * (input - self.high_base[c]);
                dry[c] += body * self.low[c] + air * (input - self.high_base[c]);
                self.ess_base[c] += ess_pole * (dry[c] - self.ess_base[c]);
                sib[c] = dry[c] - self.ess_base[c];
            }
            let ess_peak = sib[0].abs().max(sib[1].abs());
            self.ess_envelope += (ess_peak - self.ess_envelope) * if ess_peak > self.ess_envelope { attack } else { release };
            let reduce_ess = deess * (self.ess_envelope * 11.0).min(0.85);
            for c in 0..2 {
                dry[c] -= reduce_ess * sib[c];
            }
            let peak = dry[0].abs().max(dry[1].abs());
            self.envelope += (peak - self.envelope) * if peak > self.envelope { attack } else { release };
            let threshold = 0.32 - 0.23 * comp;
            let compressed = (threshold / self.envelope.max(threshold)).powf(comp * 0.84);
            dry = dry.map(|sample| sample * compressed * (1.0 + comp * 0.35));

            self.delay += smooth * (echo_target - self.delay);
            let samples = self.delay.clamp(1.0, echo_len as f32 - 2.0);
            let tap = (self.echo_pos + echo_len - samples as usize) % echo_len;
            let older = (tap + echo_len - 1) % echo_len;
            let echo: [f32; 2] = std::array::from_fn(|c| self.echo[tap][c] + samples.fract() * (self.echo[older][c] - self.echo[tap][c]));
            self.echo[self.echo_pos] = [dry[0] + 0.30 * echo[1], dry[1] + 0.30 * echo[0]];
            self.echo_pos = (self.echo_pos + 1) % echo_len;

            let doubled = double_taps.map(|tap| self.double[(self.double_pos + double_len - tap) % double_len]);
            self.double[self.double_pos] = dry;
            self.double_pos = (self.double_pos + 1) % double_len;
            let (rl, rr) = self.room.frame(dry[0] * 0.5, dry[1] * 0.5);
            *l = output * (dry[0] + room * 0.65 * rl + echo_mix * 0.65 * echo[0] + width * 0.34 * doubled[0][1]);
            *r = output * (dry[1] + room * 0.65 * rr + echo_mix * 0.65 * echo[1] + width * 0.34 * doubled[1][0]);
        }
    }
}

pub struct VocalFocusKind;

impl Kind for VocalFocusKind {
    const SPEC: &'static Spec = SPEC;
    const CLAP_ID: &'static str = "org.lemonstudio.lemon-vocal-focus";
    const CLAP_DESCRIPTION: &'static str = "Lemon Studio native vocal channel strip";
    const CLAP_FEATURES: &'static [ClapFeature] = &[ClapFeature::AudioEffect, ClapFeature::Mixing, ClapFeature::Stereo];
    const VST3_CLASS_ID: [u8; 16] = *b"LemonVocalFocus1";
    const VST3_SUBCATEGORIES: &'static [Vst3SubCategory] = &[Vst3SubCategory::Fx, Vst3SubCategory::Dynamics];
}

pub type LemonVocalFocus = SmallFx<VocalFocusKind>;

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn neutral_passes_audio_and_synced_echo_lands_at_eighth_note() {
        let mut voice = Vocal::new(48_000, &[0, 0, 0, 0, 0, 0, 0, 0, 1]);
        let mut l = [0.25; 32];
        let mut r = [-0.25; 32];
        voice.process(&mut l, &mut r);
        assert_eq!(l, [0.25; 32]);
        assert_eq!(r, [-0.25; 32]);
        voice.set(&[0, 0, 0, 0, 0, 100, 0, 0, 1]);
        voice.set_tempo(120.0);
        voice.reset();
        let mut l = vec![0.0; 12_001];
        let mut r = l.clone();
        l[0] = 1.0;
        voice.process(&mut l, &mut r);
        assert_eq!(l[12_000], 0.65);
        voice.reset();
        l.fill(0.0);
        r.fill(0.0);
        voice.process(&mut l, &mut r);
        assert!(l.iter().chain(&r).all(|&x| x == 0.0));
    }
}
