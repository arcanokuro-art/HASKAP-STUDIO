// SPDX-License-Identifier: GPL-3.0-or-later

#[cfg(not(feature = "linked"))]
use nih_plug::prelude::*;

pub use lemon_small_fx::vocal_focus::LemonVocalFocus;

#[cfg(not(feature = "linked"))]
nih_export_clap!(LemonVocalFocus);
#[cfg(not(feature = "linked"))]
nih_export_vst3!(LemonVocalFocus);
os_plugkit::linked_clap_entry!(LemonVocalFocus);
