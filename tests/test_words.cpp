// Word boundaries with the real MeCab and its default dictionary; skipped
// (exit code 77) if they can't be loaded.
#include "marks.h"
#include "words.h"

#include <cstdio>
#include <string>

using iterationmarks::addMarks;
using iterationmarks::Style;

static int failures = 0, count = 0;

static void check(const char *name, const std::string &got,
                  const std::string &want) {
    count++;
    if (got != want) {
        failures++;
        std::printf("FAIL %s\n  got  %s\n  want %s\n", name, got.c_str(),
                    want.c_str());
    }
}

int main() {
    iterationmarks::Words words;
    if (!words.available()) {
        std::printf("MeCab or its dictionary not found, skipped\n");
        return 77;
    }
    auto w = [&](const std::string &s) {
        return addMarks(s, Style::Vertical, U'々', "",
                        [&](std::string_view t) { return words.starts(t); });
    };
    check("minshushugi", w("民主主義"), "民主主義");
    check("kaisha shachou", w("会社社長"), "会社社長");
    check("koto to", w("ことと"), "ことと");
    check("kokoro", w("こころ"), "こゝろ");
    check("iroiro", w("いろいろ"), "いろ〳〵");
    check("tokidoki", w("ときどき"), "とき〴〵");
    check("hitobito", w("人人"), "人々");
    std::printf("%d/%d passed\n", count - failures, count);
    return failures == 0 ? 0 : 1;
}
