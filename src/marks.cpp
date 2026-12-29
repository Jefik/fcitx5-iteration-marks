#include "marks.h"

#include <fcitx-utils/utf8.h>
#include <algorithm>
#include <string_view>
#include <vector>

namespace iterationmarks {
namespace {

enum class Kind { Other, Hiragana, Katakana, Halfwidth, Kanji, Long };

enum Voicing { None, Voiced, SemiVoiced };

// One character as written, with the mark that follows it: が, か゛, ｶﾞ.
struct Unit {
    Kind kind = Kind::Other;
    char32_t base = 0; // the letter without its mark (hiragana for katakana)
    int voicing = None;
    bool letter = false; // ゝ/ヽ can repeat it: not small, not ん
    bool wordStart = false;
    std::string text;

    bool kana() const {
        return kind == Kind::Hiragana || kind == Kind::Katakana ||
               kind == Kind::Halfwidth;
    }
    bool sameLetter(const Unit &other) const {
        return kind == other.kind && base == other.base;
    }
    bool operator==(const Unit &other) const {
        return sameLetter(other) && voicing == other.voicing;
    }
};

// Hiragana stands for katakana too (Unit::base).
constexpr std::u32string_view kSmall =
    U"ぁぃぅぇぉっゃゅょゎゕゖｧｨｩｪｫｬｭｮｯㇰㇱㇲㇳㇴㇵㇶㇷㇸㇹㇺㇻㇼㇽㇾㇿ";
constexpr std::u32string_view kVoicedBases =
    U"かきくけこさしすせそたちつてとはひふへほ"; // が = か + 1
constexpr std::u32string_view kSemiVoicedBases = U"はひふへほ"; // ぱ = は + 2
constexpr std::u32string_view kKatakanaVoicedW = U"ヷヸヹヺ";       // ワヰヱヲ

bool isHan(char32_t c) {
    return (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0x3400 && c <= 0x4DBF) ||
           (c >= 0xF900 && c <= 0xFAFF) || (c >= 0x20000 && c <= 0x3FFFF);
}

int markVoicing(char32_t c) {
    switch (c) {
    case 0x3099: // combining
    case 0x309B: // ゛
    case 0xFF9E: // ﾞ
        return Voiced;
    case 0x309A:
    case 0x309C:
    case 0xFF9F:
        return SemiVoiced;
    default:
        return None;
    }
}

Unit makeUnit(char32_t c) {
    Unit u;
    u.text = fcitx::utf8::UCS4ToUTF8(c);
    u.base = c;
    if (isHan(c)) {
        u.kind = Kind::Kanji;
        return u;
    }
    if (c == U'ー' || c == U'ｰ') {
        u.kind = Kind::Long;
        return u;
    }
    if (c >= 0xFF66 && c <= 0xFF9D) {
        u.kind = Kind::Halfwidth;
    } else if (c >= 0x3041 && c <= 0x3096) {
        u.kind = Kind::Hiragana;
    } else if (c >= 0x30A1 && c <= 0x30F6) {
        u.kind = Kind::Katakana;
        u.base = c - 0x60;
    } else if (auto i = kKatakanaVoicedW.find(c); i != std::u32string_view::npos) {
        u.kind = Kind::Katakana;
        u.base = U"わゐゑを"[i];
        u.voicing = Voiced;
    } else if (c >= 0x31F0 && c <= 0x31FF) {
        u.kind = Kind::Katakana;
    } else {
        return u;
    }
    if (u.kind == Kind::Hiragana || u.kind == Kind::Katakana) {
        if (u.base == U'ゔ') {
            u.base = U'う';
            u.voicing = Voiced;
        } else if (kVoicedBases.find(u.base - 1) != std::u32string_view::npos) {
            u.base -= 1;
            u.voicing = Voiced;
        } else if (kSemiVoicedBases.find(u.base - 2) !=
                   std::u32string_view::npos) {
            u.base -= 2;
            u.voicing = SemiVoiced;
        }
    }
    u.letter = kSmall.find(u.base) == std::u32string_view::npos && u.base != U'ん' &&
               u.base != U'ﾝ';
    return u;
}

std::vector<Unit> split(std::string_view text) {
    std::vector<Unit> units;
    for (char32_t c : fcitx::utf8::MakeUTF8CharRange(text)) {
        int voicing = markVoicing(c);
        if (voicing != None && !units.empty() && units.back().kana() &&
            units.back().voicing == None) {
            units.back().voicing = voicing;
            units.back().text += fcitx::utf8::UCS4ToUTF8(c);
        } else {
            units.push_back(makeUnit(c));
        }
    }
    return units;
}

// The mark that writes `u` after `prev`, or "".
std::string singleMark(const Unit *prev, const Unit &u,
                       const std::string &kanjiMark) {
    if (!prev || !prev->sameLetter(u) || u.wordStart) {
        return {};
    }
    if (u.kind == Kind::Kanji) {
        return kanjiMark;
    }
    if (!u.kana() || !u.letter || u.voicing == SemiVoiced) {
        return {};
    }
    const bool hiragana = u.kind == Kind::Hiragana;
    if (u.voicing == Voiced) {
        return hiragana ? "ゞ" : "ヾ";
    }
    return hiragana ? "ゝ" : "ヽ";
}

struct Repeat {
    size_t length = 0;
    const char *mark = nullptr;
};

// units[i, i+n) written twice, as in いろいろ or ときどき (n = 2..4). The
// repeated part needs a kana and must not be one letter over and over.
Repeat findRepeat(const std::vector<Unit> &units, size_t i) {
    for (size_t n = 2; n <= 4 && i + 2 * n <= units.size(); n++) {
        const Unit *a = &units[i];
        const Unit *b = &units[i + n];
        if (!((a[0].kana() && a[0].letter) || a[0].kind == Kind::Kanji)) {
            return {};
        }
        bool ok = true, hasKana = false, oneLetter = true;
        for (size_t k = 0; k < n && ok; k++) {
            ok = a[k].kind != Kind::Other && (k == 0 || a[k] == b[k]) &&
                 (k == 0 || !a[k].wordStart) && !b[k].wordStart;
            hasKana = hasKana || a[k].kana();
            oneLetter = oneLetter && a[k] == a[0];
        }
        if (!ok || !hasKana || oneLetter || !a[0].sameLetter(b[0])) {
            continue;
        }
        if (a[0].voicing == b[0].voicing) {
            return {n, "〳〵"};
        }
        if (a[0].voicing == None && b[0].voicing == Voiced) {
            return {n, "〴〵"};
        }
    }
    return {};
}

} // namespace

std::string addMarks(std::string_view text, Style style, char32_t kanjiMark,
                     std::string_view before, const WordStarts &wordStarts) {
    if (!fcitx::utf8::validate(text)) {
        return std::string(text);
    }
    auto units = fcitx::utf8::validate(before) ? split(before)
                                               : std::vector<Unit>{};
    // Already written: only their last few count, and they're never rewritten.
    if (units.size() > 8) {
        units.erase(units.begin(), units.end() - 8);
    }
    const size_t written = units.size();
    for (auto &unit : split(text)) {
        units.push_back(std::move(unit));
    }
    if (wordStarts) {
        std::string all;
        std::vector<size_t> offsets;
        for (const auto &unit : units) {
            offsets.push_back(all.size());
            all += unit.text;
        }
        const auto starts = wordStarts(all);
        for (size_t i = 1; i < units.size(); i++) {
            units[i].wordStart = std::binary_search(starts.begin(), starts.end(),
                                                    offsets[i]);
        }
    }
    const auto kanji =
        kanjiMark ? fcitx::utf8::UCS4ToUTF8(kanjiMark) : std::string();
    std::string out;
    out.reserve(text.size());
    const Unit *prev = nullptr;
    auto emit = [&](size_t i) {
        const Unit &u = units[i];
        if (i >= written) {
            auto mark = singleMark(prev, u, kanji);
            if (mark.empty() && !kanji.empty() &&
                (u.text == "々" || u.text == "〻")) {
                mark = kanji; // the input method's own mark
            }
            out += mark.empty() ? u.text : mark;
        }
        prev = &u;
    };
    for (size_t i = 0; i < units.size();) {
        Repeat repeat;
        if (style == Style::Vertical) {
            repeat = findRepeat(units, i);
        }
        if (repeat.length == 0 || i + repeat.length < written) {
            emit(i++);
            continue;
        }
        for (size_t k = 0; k < repeat.length; k++) {
            emit(i + k);
        }
        out += repeat.mark;
        prev = nullptr;
        i += 2 * repeat.length;
    }
    return out;
}

} // namespace iterationmarks
