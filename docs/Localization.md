# Localization Guide

## Setup

To begin localization, make a `data` subfolder in the Subspace installation directory, and copy the `data/lang` folder from the source distribution into it.

Since the contents of the `data` directory override the files in subspace.dat, this allows for working on localization without needing to set up a full development tree and recompile from source.

## Adding a language

To add a language, start with copying the `en-us.json` file to `[yourlang].json`, where [yourlang] is the ISO 639 language code, with an optional country code if there are regional variations. If FTL has the language too, use the code of its own file (`text-fr.xml` is `fr`): Subspace then shows FTL's names of ships, weapons, sectors, and so on in that language as well.

Then, add an entry to `languages.json` to map the language code (which should be the name of your new file without the .json extension) to the display name.

After restarting Subspace, your new language should appear in the list of languages to choose from.

The description in the applications menu on Linux is a `Comment` line of `installer/linux/subspace.desktop`, one for each language.

## Translating

This is as simple as editing the json file to enter the appropriate text for the new language. The English file can be used as a reference for which strings are needed.

If new strings are added, the en-us language is used as a fallback for any missing translations.

- Translate what a text means where it is shown, not word for word. The names Subspace and FTL stay as they are.
- Use FTL's own words for what is in the game, such as scrap, beacon, or hull, if FTL is translated into the language.
- `${string}` and `${int}` are replaced by names and numbers. When a text has several of the same kind, they are filled in from the first to the last; to change their order, number them: `${string2} (${string1})`.
- `&` marks the letter that is pressed with Alt to choose a button or a menu item. Pick a letter without an accent, and don't use one twice in a window or a menu.
- `\n` starts a new line. Keep it where the English text has it.

### Texts in the game

The texts whose names start with `game_` are shown in FTL's own window, and drawn with FTL's fonts.

- FTL 1.6.7 and older have no accented letters in the font of `game_practicemode`, `game_seed`, and `game_seed_random`, so leave accents out there. The other fonts have those of Western European languages.
- Use an ordinary space, not a no-break one, which the old fonts don't have either.
- Keep them short, as they are shown while playing.
- `${float}` in `game_timewarp` is the speed.

## Testing

Esperanto and Pig Latin are for testing: Pig Latin has longer texts than English, which shows where they don't fit. It is only in development builds; releases leave it out.

New users get the language of their system if there is a translation for it.
