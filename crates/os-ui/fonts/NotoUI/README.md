# Noto Sans UI subsets

SC.ttf, JP.ttf and KR.ttf are regular-weight subsets of Noto Sans SC, Noto Sans JP and Noto Sans KR, respectively, under the accompanying SIL Open Font License. The source families are available in the `ofl/notosanssc`, `ofl/notosansjp` and `ofl/notosanskr` directories of https://github.com/google/fonts.

Each variable font was instantiated at weight 400 with FontTools and subsetted to the CJK code points in its translation column in `crates/os-app/locales/interface.txt` plus its language name from `crates/os-app/src/locale.rs`. Update these subsets when adding a catalog character.
