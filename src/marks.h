#ifndef ITERATIONMARKS_MARKS_H
#define ITERATIONMARKS_MARKS_H

#include <functional>
#include <string>
#include <vector>
#include <string_view>

namespace iterationmarks {

enum class Style {
    Horizontal, // 々 ゝ ゞ ヽ ヾ
    Vertical,   // also 〳〵 〴〵
};

// Writes repeated characters of `text` with iteration marks:
//
//   人人 -> 人々    こころ -> こゝろ    ただ -> たゞ    ココロ -> コヽロ
//   いろいろ -> いろ〳〵    ときどき -> とき〴〵    (Style::Vertical)
//
// Sorted byte offsets where the words of a text start.
using WordStarts = std::function<std::vector<size_t>(std::string_view)>;

// `kanjiMark` is 々 or 〻, and 々 or 〻 already in `text` become it; 0 leaves
// kanji alone. `before` is the text already written before it, which can hold
// the first half of a repeat: before "人", text "人が" -> "々が".
// With `wordStarts`, a mark never repeats across a word start: 民主主義 stays.
std::string addMarks(std::string_view text, Style style,
                     char32_t kanjiMark = U'々', std::string_view before = {},
                     const WordStarts &wordStarts = {});

} // namespace iterationmarks

#endif
