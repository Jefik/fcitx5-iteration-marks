#include "marks.h"
#ifdef ITERATIONMARKS_MECAB
#include "words.h"
#endif

#include <fcitx-config/configuration.h>
#include <fcitx-config/enum.h>
#include <fcitx-config/iniparser.h>
#include <fcitx-utils/i18n.h>
#include <fcitx-utils/key.h>
#include <fcitx-utils/log.h>
#include <fcitx-utils/utf8.h>
#include <fcitx/addonfactory.h>
#include <fcitx/addoninstance.h>
#include <fcitx/addonmanager.h>
#include <fcitx/event.h>
#include <fcitx/inputcontext.h>
#include <fcitx/instance.h>
#include <fcitx/surroundingtext.h>
#include <fcitx/text.h>
#include <notifications_public.h>

#include <algorithm>
#include <optional>

namespace {

using iterationmarks::addMarks;
using iterationmarks::Style;

constexpr char kConfFile[] = "conf/iterationmarks.conf";

enum class Mode { Off, Horizontal, Vertical };
FCITX_CONFIG_ENUM_NAME_WITH_I18N(Mode, N_("Off"), N_("Horizontal"),
                                 N_("Vertical"));

enum class KanjiMark { Noma, Ninojiten };
FCITX_CONFIG_ENUM_NAME_WITH_I18N(KanjiMark, "々", "〻");

// An optional enum gets no Enum/n list from fcitx5, only EnumI18n/n.
struct KanjiMarkAnnotation : KanjiMarkI18NAnnotation {
    void dumpDescription(fcitx::RawConfig &config) const {
        KanjiMarkI18NAnnotation::dumpDescription(config);
        dumpDescriptionHelper(config, static_cast<KanjiMark *>(nullptr));
    }
};

FCITX_CONFIGURATION(
    IterationMarksConfig,
    fcitx::OptionWithAnnotation<Mode, ModeI18NAnnotation> mode{
        this, "Mode", "Mode", Mode::Horizontal};
    fcitx::KeyListOption cycleKey{
        this,
        "CycleKey",
        "Cycle Off, Horizontal and Vertical",
        {fcitx::Key("Control+Shift+F7")},
        fcitx::KeyListConstrain({fcitx::KeyConstrainFlag::AllowModifierLess})};
    fcitx::OptionWithAnnotation<std::optional<KanjiMark>, KanjiMarkAnnotation>
        kanjiMark{this, "KanjiMark", "Kanji iteration mark", KanjiMark::Noma};
    fcitx::Option<bool> surroundingText{
        this, "SurroundingText",
        "Look at the text before the cursor (if the application tells)",
        false};
#ifdef ITERATIONMARKS_MECAB
    fcitx::Option<bool> wordBoundaries{
        this, "WordBoundaries",
        "Keep marks within words, as modern orthography does (MeCab)", false};
#endif
    );

class IterationMarks : public fcitx::AddonInstance {
public:
    explicit IterationMarks(fcitx::Instance *instance) : instance_(instance) {
        reloadConfig();
        commitFilter_ = instance->connect<fcitx::Instance::CommitFilter>(
            [this](fcitx::InputContext *ic, std::string &text) {
                text = convert(text, textBefore(ic));
            });
        outputFilter_ = instance->connect<fcitx::Instance::OutputFilter>(
            [this](fcitx::InputContext *ic, fcitx::Text &text) {
                text = convertText(text, textBefore(ic));
            });
        keyWatcher_ = instance->watchEvent(
            fcitx::EventType::InputContextKeyEvent,
            fcitx::EventWatcherPhase::PreInputMethod,
            [this](fcitx::Event &event) {
                auto &keyEvent = static_cast<fcitx::KeyEvent &>(event);
                if (!keyEvent.isRelease() &&
                    keyEvent.key().checkKeyList(*config_.cycleKey)) {
                    cycle();
                    keyEvent.filterAndAccept();
                }
            });
    }

    void reloadConfig() override { fcitx::readAsIni(config_, kConfFile); }
    const fcitx::Configuration *getConfig() const override { return &config_; }
    void setConfig(const fcitx::RawConfig &raw) override {
        config_.load(raw, true);
        fcitx::safeSaveAsIni(config_, kConfFile);
    }

private:
    FCITX_ADDON_DEPENDENCY_LOADER(notifications, instance_->addonManager());

    // Up to 8 characters before the cursor (or the selection), if the
    // application reports them.
    std::string textBefore(fcitx::InputContext *ic) const {
        if (!*config_.surroundingText || !ic ||
            !ic->capabilityFlags().test(fcitx::CapabilityFlag::SurroundingText) ||
            !ic->surroundingText().isValid()) {
            return {};
        }
        const auto &surrounding = ic->surroundingText();
        const auto &all = surrounding.text();
        const size_t length = fcitx::utf8::lengthValidated(all);
        if (length == fcitx::utf8::INVALID_LENGTH) {
            return {};
        }
        const size_t end =
            std::min<size_t>(std::min(surrounding.cursor(), surrounding.anchor()),
                             length);
        const size_t start = end > 8 ? end - 8 : 0;
        return std::string(fcitx::utf8::nextNChar(all.begin(), start),
                           fcitx::utf8::nextNChar(all.begin(), end));
    }

    std::string convert(std::string_view text, std::string_view before) const {
        if (*config_.mode == Mode::Off) {
            return std::string(text);
        }
        return addMarks(text,
                        *config_.mode == Mode::Vertical ? Style::Vertical
                                                        : Style::Horizontal,
                        kanjiMark(),
                        before, wordStarts());
    }

    char32_t kanjiMark() const {
        const auto &mark = *config_.kanjiMark;
        if (!mark) {
            return 0;
        }
        return *mark == KanjiMark::Ninojiten ? U'〻' : U'々';
    }

    iterationmarks::WordStarts wordStarts() const {
#ifdef ITERATIONMARKS_MECAB
        if (!*config_.wordBoundaries) {
            return {};
        }
        if (!words_) {
            words_ = std::make_unique<iterationmarks::Words>();
            if (!words_->available()) {
                FCITX_WARN() << "iterationmarks: can't load MeCab or its "
                                "dictionary; word boundaries are ignored";
            }
        }
        if (words_->available()) {
            return [this](std::string_view text) { return words_->starts(text); };
        }
#endif
        return {};
    }

    // Converts every segment, keeping its format and the cursor position. A
    // segment sees the ones before it, so repeats can span segments.
    fcitx::Text convertText(const fcitx::Text &orig, std::string before) const {
        if (*config_.mode == Mode::Off) {
            return orig;
        }
        fcitx::Text result;
        const int cursor = orig.cursor();
        int newCursor = -1;
        size_t offset = 0;
        size_t newOffset = 0;
        for (size_t i = 0; i < orig.size(); i++) {
            const auto &segment = orig.stringAt(i);
            auto converted = convert(segment, before);
            if (cursor >= 0 && newCursor < 0 &&
                static_cast<size_t>(cursor) <= offset + segment.size()) {
                newCursor =
                    newOffset +
                    convert(segment.substr(0, cursor - offset), before).size();
            }
            before += segment;
            offset += segment.size();
            newOffset += converted.size();
            result.append(std::move(converted), orig.formatAt(i));
        }
        result.setCursor(newCursor);
        return result;
    }

    void cycle() {
        static constexpr const char *kNames[] = {
            "踊り字なし", "踊り字 (横書き)", "踊り字 (縦書き)"};
        auto next = static_cast<Mode>((static_cast<int>(*config_.mode) + 1) % 3);
        config_.mode.setValue(next);
        fcitx::safeSaveAsIni(config_, kConfFile);
        if (auto *notifications = this->notifications()) {
            notifications->call<fcitx::INotifications::showTip>(
                "iterationmarks-mode", "Iteration Marks", "fcitx",
                kNames[static_cast<int>(next)], "", 1500);
        }
    }

    fcitx::Instance *instance_;
    IterationMarksConfig config_;
#ifdef ITERATIONMARKS_MECAB
    mutable std::unique_ptr<iterationmarks::Words> words_; // loaded on first use
#endif
    fcitx::ScopedConnection commitFilter_;
    fcitx::ScopedConnection outputFilter_;
    std::unique_ptr<fcitx::HandlerTableEntry<fcitx::EventHandler>> keyWatcher_;
};

class IterationMarksFactory : public fcitx::AddonFactory {
    fcitx::AddonInstance *create(fcitx::AddonManager *manager) override {
        return new IterationMarks(manager->instance());
    }
};

} // namespace

FCITX_ADDON_FACTORY_V2(iterationmarks, IterationMarksFactory);
