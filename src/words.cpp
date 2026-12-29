#include "words.h"

#include <mecab.h>

namespace iterationmarks {

Words::Words() : tagger_(MeCab::createTagger("")) {}

Words::~Words() = default;

std::vector<size_t> Words::starts(std::string_view text) const {
    std::vector<size_t> result;
    if (!tagger_) {
        return result;
    }
    for (const auto *node = tagger_->parseToNode(text.data(), text.size());
         node; node = node->next) {
        if (node->stat != MECAB_BOS_NODE && node->stat != MECAB_EOS_NODE) {
            result.push_back(node->surface - text.data());
        }
    }
    return result;
}

} // namespace iterationmarks
