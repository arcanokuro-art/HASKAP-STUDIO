// SPDX-License-Identifier: GPL-3.0-or-later

//! Interface messages. Source strings are also the English fallback. Locale IDs
//! are persisted independently of their display names and of musical notation.

use std::{cell::Cell, collections::HashMap, sync::OnceLock};

use crate::prefs::{self, UI_LANGUAGE};

const NAMES: [&str; 6] = [
    "English (US)", "Español (México)", "한국어", "简体中文", "日本語", "Français",
];

const CATALOG: &str = include_str!("../locales/interface.txt");
type Translations = [&'static str; 5];

thread_local! {
    static ACTIVE: Cell<usize> = {
        let index = prefs::index(&UI_LANGUAGE);
        // Existing UI fixtures assert English copy and geometry.
        #[cfg(test)]
        let index = if prefs::text(UI_LANGUAGE.key).is_none() { 0 } else { index };
        os_ui::set_text_locale(UI_LANGUAGE.choices[index]);
        Cell::new(index)
    };
}

pub fn activate(index: usize) {
    if index < NAMES.len() {
        ACTIVE.set(index);
        os_ui::set_text_locale(UI_LANGUAGE.choices[index]);
    }
}

pub fn name(index: usize) -> &'static str {
    NAMES[index]
}

pub fn is_english() -> bool {
    ACTIVE.get() == 0
}

fn catalog() -> &'static HashMap<&'static str, Translations> {
    static MESSAGES: OnceLock<HashMap<&'static str, Translations>> = OnceLock::new();
    MESSAGES.get_or_init(|| {
        CATALOG.lines().map(|line| {
            let (source, values) = line.split_once('|').expect("message source");
            let values: Vec<_> = values.split('|').collect();
            (source, values.try_into().expect("five translations"))
        }).collect()
    })
}

pub fn tr(source: &str) -> &str {
    let language = ACTIVE.get();
    if language == 0 {
        return source;
    }
    catalog().get(source).map_or(source, |values| values[language - 1])
}

/// Preserve the menu's trailing ellipsis on commands that open another dialog.
pub fn menu(source: &str) -> std::borrow::Cow<'_, str> {
    if let Some(base) = source.strip_suffix("...") {
        let translated = tr(base);
        if base != translated {
            return format!("{translated}...").into();
        }
    }
    tr(source).into()
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn catalogs_have_one_complete_row_per_source() {
        assert_eq!(catalog().len(), CATALOG.lines().count());
        assert!(catalog().iter().all(|(source, values)| {
            !source.is_empty() && values.iter().all(|value| !value.is_empty())
        }));
        assert_eq!(UI_LANGUAGE.choices.len(), NAMES.len());
        assert_eq!(UI_LANGUAGE.choices[UI_LANGUAGE.default], "es-MX");
        assert_eq!(prefs::index(&UI_LANGUAGE), UI_LANGUAGE.default);
    }

    #[test]
    fn selector_persists_codes_and_translates_without_restarting() {
        let mut app = crate::app::App::new(None);
        for (index, expected) in ["Language", "Idioma", "언어", "语言", "言語", "Langue"].iter().enumerate() {
            app.pref_choose(&UI_LANGUAGE, index);
            assert_eq!(prefs::text(UI_LANGUAGE.key).as_deref(), Some(UI_LANGUAGE.choices[index]));
            assert_eq!(tr("Language"), *expected);
            assert_eq!(tr("Lemon Sampler"), "Lemon Sampler");
            let mut canvas = os_ui::Canvas::new(320, 40, 1.0).expect("text canvas");
            let slots = crate::views::menus::bar_layout(&mut canvas);
            assert!(slots.windows(2).all(|pair| pair[0].1 < pair[1].0));
            assert!(slots[7].1 <= 300.0);
        }
        app.pref_choose(&UI_LANGUAGE, usize::MAX);
        assert_eq!(tr("Language"), "Langue");
    }
}
