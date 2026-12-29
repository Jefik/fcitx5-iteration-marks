# fcitx5-iteration-marks

A [fcitx5](https://github.com/fcitx/fcitx5) addon that commits repeated characters with iteration marks (踊り字, *odoriji*). It works with any input method (Mozc, Anthy, SKK, …).

| Typed | `Horizontal` (default) | `Vertical` |
|---|---|---|
| 人人・時時刻刻 | 人々・時々刻々 | 人々・時々刻々 |
| こころ・ただ・みすず | こゝろ・たゞ・みすゞ | こゝろ・たゞ・みすゞ |
| ココロ・ﾀﾞﾀﾞ | コヽロ・ﾀﾞヾ | コヽロ・ﾀﾞヾ |
| いろいろ・ときどき | いろいろ・ときどき | いろ〳〵・とき〴〵 |

## Modes

**Ctrl+Shift+F7** cycles through `Off`, `Horizontal` and `Vertical`. The mode is saved and shown in a short notification. The shortcut isn't passed on to the application. The preedit and the candidates are shown converted too.

An input method can't tell whether the application lays text out horizontally or vertically, so you pick the mode. `〳〵` (`U+3033 U+3035`) is the long くの字点 of vertical writing: in vertical text its two halves stack into one tall `く`, while horizontal text shows them side by side, so only `Vertical` uses it.

## Rules

- A kanji repeated right after itself becomes `々`, or `〻` if you choose it in the settings. The chosen mark also replaces the one the input method writes itself (`人々` from its dictionary). You can also turn kanji marks off and keep only the kana ones.
- A kana repeated right after itself becomes `ゝ` (hiragana) or `ヽ` (katakana, also halfwidth), or `ゞ` `ヾ` when the repeat is voiced: `ほぼ` → `ほゞ`. Repeats with a handakuten (`ぱぱ`), small kana, `ん` and `ー` are left alone.
- In `Vertical`, two to four characters written twice, with at least one kana among them, become `〳〵`, or `〴〵` when the repeat starts voiced: `ところどころ` → `ところ〴〵`, `代る代る` → `代る〳〵`. Kanji alone (`一歩一歩`) are left alone.
- If you turn it on in the settings, characters already written before the cursor count as the first half of a repeat, if the application reports them to fcitx5 (most GTK and Qt applications and browsers do, terminals usually don't): `人` then `人が` gives `人々が`. They are never rewritten.
- By default it doesn't care where words start and end: `民主主義` becomes `民主々義` and `ことと` becomes `ことゝ`, as in prewar texts. Built with [MeCab](https://taku910.github.io/mecab/), it offers a setting that keeps marks within words, as modern orthography does: then `民主主義` and `ことと` stay, while `人人` still becomes `人々`. MeCab can misjudge rare words and names.

fcitx5 runs this addon after [fcitx5-katakana-mode](https://github.com/Jefik/fcitx5-katakana-mode), [fcitx5-kyujitai](https://github.com/Jefik/fcitx5-kyujitai) and [fcitx5-halfwidth-dakuten](https://github.com/Jefik/fcitx5-halfwidth-dakuten), so it sees the text they write: `こころ` with katakana mode on becomes `コヽロ`.

## Settings

In fcitx5-configtool: *Addons* → *Iteration Marks* → *Configure*. There you can change the mode, the shortcut and the kanji mark (or turn it off), let it look at the text before the cursor and, with MeCab, keep marks within words. The settings are stored in `~/.config/fcitx5/conf/iterationmarks.conf`.

## Install

Install the build dependencies:

| Distribution | Command |
|---|---|
| Arch, CachyOS, EndeavourOS, Manjaro | `sudo pacman -S --needed base-devel cmake fcitx5` |
| Debian, Ubuntu | `sudo apt install cmake g++ libfcitx5core-dev libfcitx5config-dev libfcitx5utils-dev fcitx5-modules-dev` |
| Fedora | `sudo dnf install cmake gcc-c++ fcitx5-devel` |

For word boundaries, optionally also MeCab with a dictionary (found when building, used only if you turn the setting on):

| Distribution | Command |
|---|---|
| Arch, CachyOS, EndeavourOS, Manjaro | `paru -S mecab-git mecab-ipadic` (AUR) |
| Debian, Ubuntu | `sudo apt install libmecab-dev mecab-ipadic-utf8` |
| Fedora | `sudo dnf install mecab-devel mecab-ipadic` |

Build and install:

```sh
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr && cmake --build build && sudo cmake --install build
```

Restart fcitx5 from its tray menu or with `fcitx5 -rd`. If KWin started it (Plasma Wayland, *Virtual Keyboard* setting), toggle that setting or log out and back in.

To check, type `こころ` and press Enter: you should get `こゝろ`.

To uninstall, delete the files listed in `build/install_manifest.txt` (and the settings file) and restart fcitx5. To disable it, untick *Iteration Marks* in fcitx5-configtool → *Addons*.

## Development

```sh
cmake -B build && cmake --build build && ctest --test-dir build
```
