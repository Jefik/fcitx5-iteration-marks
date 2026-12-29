#include "marks.h"

#include <cstdio>
#include <string>
#include <vector>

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

static std::string h(const std::string &s) {
    return addMarks(s, Style::Horizontal);
}
static std::string v(const std::string &s) {
    return addMarks(s, Style::Vertical);
}

int main() {
    // Kanji
    check("kanji", h("人人"), "人々");
    check("two pairs", h("時時刻刻"), "時々刻々");
    check("three", h("人人人"), "人々々");
    check("ninojiten", addMarks("各各", Style::Horizontal, U'〻'), "各〻");
    check("ime noma to ninojiten", addMarks("人々が", Style::Horizontal, U'〻'), "人〻が");
    check("ime ninojiten to noma", h("各〻"), "各々");
    check("kanji off", addMarks("人人と人々", Style::Horizontal, 0), "人人と人々");
    check("kanji off, kana on", addMarks("こころ", Style::Horizontal, 0), "こゝろ");
    check("ext b", h("𠮷𠮷"), "𠮷々");
    check("kanji zero", h("〇〇"), "〇〇");
    check("different kanji", h("国國"), "国國");
    check("kanji in sentence", h("人人が来た"), "人々が来た");
    check("across words", h("民主主義"), "民主々義");

    // Kana
    check("hiragana", h("こころ"), "こゝろ");
    check("voiced", h("ただ"), "たゞ");
    check("voiced suzu", h("みすず"), "みすゞ");
    check("ho bo", h("ほぼ"), "ほゞ");
    check("both voiced", h("ぶぶ"), "ぶゞ");
    check("voiced then plain", h("じし"), "じゝ");
    check("semivoiced", h("ぱぱ"), "ぱぱ");
    check("plain then semivoiced", h("はぱ"), "はぱ");
    check("laugh", h("ははは"), "はゝゝ");
    check("katakana", h("ココロ"), "コヽロ");
    check("katakana voiced", h("タダ"), "タヾ");
    check("vu", h("ウヴ"), "ウヾ");
    check("va", h("ワヷ"), "ワヾ");
    check("halfwidth", h("ｺｺﾛ"), "ｺヽﾛ");
    check("halfwidth voiced spacing", h("ﾀﾞﾀﾞ"), "ﾀﾞヾ");
    check("halfwidth voiced combining", h("ﾀ\u3099ﾀ\u3099"), "ﾀ\u3099ヾ");
    check("halfwidth plain then voiced", h("ﾀﾀﾞ"), "ﾀヾ");
    check("halfwidth semivoiced", h("ﾊﾟﾊﾟ"), "ﾊﾟﾊﾟ");
    check("combining voiced", h("か\u3099か\u3099"), "か\u3099ゞ");
    check("spacing ゛", h("か゛か゛"), "か゛ゞ");
    check("combining equals precomposed", h("がか\u3099"), "がゞ");
    check("small tsu", h("っっ"), "っっ");
    check("small a", h("ぁぁ"), "ぁぁ");
    check("small katakana", h("ァァ"), "ァァ");
    check("small then big", h("ぁあ"), "ぁあ");
    check("n", h("んん"), "んん");
    check("katakana n", h("ンン"), "ンン");
    check("halfwidth n", h("ﾝﾝ"), "ﾝﾝ");
    check("long vowel", h("ーー"), "ーー");
    check("mixed scripts", h("かカｶ"), "かカｶ");
    check("existing mark", h("こゝゝ"), "こゝゝ");
    check("ascii", h("aa  bb"), "aa  bb");
    check("empty", h(""), "");
    check("invalid utf-8", h("\xE3\x81"), "\xE3\x81");
    check("no chunks horizontal", h("いろいろ"), "いろいろ");

    // Vertical: 〳〵 〴〵
    check("iroiro", v("いろいろ"), "いろ〳〵");
    check("tokidoki", v("ときどき"), "とき〴〵");
    check("samazama", v("さまざま"), "さま〴〵");
    check("guruguru", v("ぐるぐる"), "ぐる〳〵");
    check("barabara", v("ばらばら"), "ばら〳〵");
    check("unvoicing", v("ばらはら"), "ばらはら");
    check("three letters", v("ところどころ"), "ところ〴〵");
    check("kaesugaesu", v("かえすがえす"), "かえす〴〵");
    check("kanji and kana", v("代る代る"), "代る〳〵");
    check("small kana inside", v("ぴょんぴょん"), "ぴょん〳〵");
    check("long vowel inside", v("らーらー"), "らー〳〵");
    check("katakana chunk", v("イロイロ"), "イロ〳〵");
    check("halfwidth chunk", v("ﾄｷﾄﾞｷ"), "ﾄｷ〴〵");
    check("halfwidth combining chunk", v("ﾄｷﾄ\u3099ｷ"), "ﾄｷ〴〵");
    check("kanji only chunk", v("一歩一歩"), "一歩一歩");
    check("one letter", v("ここここ"), "こゝゝゝ");
    check("single inside chunk", v("かわいいかわいい"), "かわいゝ〳〵");
    check("after chunk", v("いろいろろ"), "いろ〳〵ろ");
    check("chunk mid sentence", v("色がいろいろある"), "色がいろ〳〵ある");
    check("vertical single", v("こころ"), "こゝろ");
    check("vertical kanji", v("時時刻刻"), "時々刻々");
    check("small first", v("っとっと"), "っとっと");
    check("punctuation", v("あ、あ、"), "あ、あ、");

    // Text already written before the commit
    auto b = [](const std::string &before, const std::string &s,
                Style style = Style::Horizontal) {
        return addMarks(s, style, U'々', before);
    };
    check("kanji after written", b("人", "人が"), "々が");
    check("kana after written", b("こ", "ころ"), "ゝろ");
    check("written not rewritten", b("人人", "が"), "が");
    check("written mark", b("こゝ", "ゝ"), "ゝ");
    check("long context", b("あいうえおかきくけこ人", "人"), "々");
    check("invalid context", b("\xE3\x81", "人"), "人");
    check("chunk after written", b("いろ", "いろ", Style::Vertical), "〳〵");
    check("chunk voiced after written", b("とき", "どき", Style::Vertical),
          "〴〵");
    check("chunk straddling", b("い", "ろいろ", Style::Vertical), "ろ〳〵");
    check("second half partly written", b("いろい", "ろ", Style::Vertical),
          "ろ");
    check("chunk all written", b("いろいろ", "が", Style::Vertical), "が");

    // Word starts given by a segmenter: here, the given byte offsets.
    auto w = [](std::vector<size_t> starts, const std::string &s,
                const std::string &before = "", Style style = Style::Vertical) {
        return addMarks(s, style, U'々', before,
                        [starts](std::string_view) { return starts; });
    };
    check("word boundary kanji", w({0, 6}, "民主主義"), "民主主義");
    check("same word kanji", w({0}, "人人"), "人々");
    check("word boundary kana", w({0, 6}, "ことと"), "ことと");
    check("same word kana", w({0}, "こころ"), "こゝろ");
    check("chunk in one word", w({0}, "いろいろ"), "いろ〳〵");
    check("chunk across words", w({0, 12}, "かわいいかわいい"), "かわいゝかわいゝ");
    check("boundary with context", w({0, 3}, "人", "人"), "人");
    check("no boundary with context", w({0}, "人", "人"), "々");

    std::printf("%d/%d passed\n", count - failures, count);
    return failures == 0 ? 0 : 1;
}
