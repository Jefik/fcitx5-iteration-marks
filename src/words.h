// Word boundaries from MeCab, with its default dictionary (mecabrc).
#ifndef ITERATIONMARKS_WORDS_H
#define ITERATIONMARKS_WORDS_H

#include <memory>
#include <string_view>
#include <vector>

namespace MeCab {
class Tagger;
}

namespace iterationmarks {

class Words {
public:
    Words();
    ~Words();
    // False if MeCab or its dictionary couldn't be loaded.
    bool available() const { return tagger_ != nullptr; }
    // Sorted byte offsets where the words of `text` start.
    std::vector<size_t> starts(std::string_view text) const;

private:
    std::unique_ptr<MeCab::Tagger> tagger_;
};

} // namespace iterationmarks

#endif
