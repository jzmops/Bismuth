#include <Geode/Geode.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <fmt/format.h>
#include <filesystem>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

using namespace geode::prelude;

// A single fake "FPS: <number>" line, drawn with a font, size and position the
// user picks in the mod's settings. When the number is absurdly large the
// digits stop sitting still and scatter all over the place, like the Minecraft
// fake FPS mod.
namespace fakefps {
    constexpr char const* kDefaultFont = "bigFont.fnt";

    // The font file to use: the user's custom .fnt if they picked one, else one
    // of the game's own fonts from the settings list.
    std::string resolveFont() {
        auto mod = Mod::get();

        auto custom = mod->getSettingValue<std::filesystem::path>("custom-font");
        if (!custom.empty()) {
            std::error_code ec;
            if (std::filesystem::exists(custom, ec))
                return custom.string();
        }

        auto font = mod->getSettingValue<std::string>("font");
        return font.empty() ? std::string(kDefaultFont) : font;
    }
}

class FakeFPSOverlay : public cocos2d::CCNode {
public:
    static FakeFPSOverlay* create() {
        auto ret = new FakeFPSOverlay();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    // Called once per frame. Puts the counter on the current scene if it isn't
    // there yet (new scene, menu -> level, ...) and keeps it in sync with the
    // settings. The labels are only rebuilt when the number, the font or the
    // wild mode actually changes.
    static void tick(cocos2d::CCScene* scene) {
        if (!scene)
            return;

        if (s_overlay && s_overlay->getParent() == scene) {
            s_overlay->refresh();
            return;
        }

        auto overlay = FakeFPSOverlay::create();
        if (!overlay)
            return;

        overlay->setID("fake-fps-overlay"_spr);
        scene->addChild(overlay, 999);
        overlay->refresh();
    }

    void refresh() {
        auto mod = Mod::get();

        auto fps = mod->getSettingValue<int64_t>("fake-fps");
        auto shown = this->jitteredValue(fps, mod->getSettingValue<bool>("jitter"));

        auto font = fakefps::resolveFont();

        // A number this big can never be a real FPS, so it doesn't have to look
        // like one: every character jumps around where it belongs.
        auto wild = mod->getSettingValue<bool>("chaos")
            && shown >= mod->getSettingValue<int64_t>("chaos-above");

        if (!m_hasText || shown != m_fps || font != m_font || wild != m_wild)
            this->rebuild(shown, font, wild);

        auto size = static_cast<float>(mod->getSettingValue<double>("size"));
        auto posX = static_cast<float>(mod->getSettingValue<double>("pos-x"));
        auto posY = static_cast<float>(mod->getSettingValue<double>("pos-y"));

        // Percent of the screen, so the counter keeps its place at any resolution.
        auto winSize = CCDirector::get()->getWinSize();
        CCPoint origin{
            winSize.width * posX / 100.f,
            winSize.height - winSize.height * posY / 100.f
        };

        auto scale = size > 0.f ? size : 0.62f;

        // Only while a level is actually being played - the menu and the editor
        // have no PlayLayer, so the counter stays hidden there.
        auto inLevel = PlayLayer::get() != nullptr;
        auto visible = inLevel && mod->getSettingValue<bool>("enabled");

        if (m_whole) {
            m_whole->setScale(scale);
            m_whole->setPosition(origin);
            m_whole->setVisible(visible);
        }

        this->placeWild(origin, scale, visible);
    }

protected:
    bool init() override {
        if (!CCNode::init())
            return false;

        std::srand(static_cast<unsigned>(std::time(nullptr)));

        s_overlay = this;
        return true;
    }

    void onExit() override {
        if (s_overlay == this)
            s_overlay = nullptr;
        this->clearLabels();
        CCNode::onExit();
    }

    // Rebuilds the labels for a new number, font or mode. A calm number is one
    // label; a wild one is one label per character, so each of them can move on
    // its own.
    void rebuild(int64_t shown, std::string const& font, bool wild) {
        m_hasText = true;
        m_fps = shown;
        m_font = font;
        m_wild = wild;

        this->clearLabels();

        m_text = fmt::format("FPS: {}", shown);

        if (wild)
            this->buildWild();
        else
            this->buildWhole();
    }

    void buildWhole() {
        auto label = this->makeLabel(m_text);
        if (!label)
            return;

        // Anchored at its top-left corner, so the position settings read like
        // the corner of the text.
        label->setAnchorPoint({0.f, 1.f});
        this->addChild(label, 1);

        m_whole = label;
        m_glyphHeight = label->getContentSize().height;
    }

    // One label per character. The width of the text before each character is
    // its place in the whole string, so the number still reads as one line
    // while placeWild() scatters the characters around those places.
    void buildWild() {
        for (std::size_t i = 0; i < m_text.size(); ++i) {
            auto glyph = this->makeLabel(std::string(1, m_text[i]));
            if (!glyph)
                continue;

            auto base = 0.f;
            if (i > 0) {
                auto prefix = this->makeLabel(m_text.substr(0, i));
                if (prefix)
                    base = prefix->getContentSize().width;
            }

            glyph->setAnchorPoint({0.f, 1.f});
            this->addChild(glyph, 1);

            m_chars.push_back(glyph);
            m_bases.push_back(base);
            m_offsets.push_back({0.f, 0.f});
        }

        // Scatter over an area about as tall as the text, so a bigger size
        // spreads the digits further.
        m_glyphHeight = 1.f;
        for (auto glyph : m_chars) {
            auto height = glyph->getContentSize().height;
            if (height > 0.f) {
                m_glyphHeight = height;
                break;
            }
        }

        m_wildTimer = 0.f;
    }

    CCLabelBMFont* makeLabel(std::string const& text) {
        auto label = CCLabelBMFont::create(text.c_str(), m_font.c_str());
        if (!label)
            label = CCLabelBMFont::create(text.c_str(), fakefps::kDefaultFont);
        return label;
    }

    void clearLabels() {
        if (m_whole) {
            this->removeChild(m_whole, true);
            m_whole = nullptr;
        }

        for (auto glyph : m_chars)
            this->removeChild(glyph, true);

        m_chars.clear();
        m_bases.clear();
        m_offsets.clear();
    }

    // Every character of a huge number wanders off where it should be, and jumps
    // to a new spot about ten times a second - so instead of reading as one
    // steady line, the number ends up all over the place. It still gets hidden
    // and shown as a whole.
    void placeWild(CCPoint origin, float scale, bool visible) {
        if (m_chars.empty())
            return;

        auto director = CCDirector::get();
        auto dt = director ? director->getDeltaTime() : 0.f;
        if (dt <= 0.f || dt > 0.5f)
            dt = 1.f / 60.f;

        m_wildTimer -= dt;
        if (m_wildTimer <= 0.f) {
            m_wildTimer = 0.08f;

            // Set the two parts directly: a braced pair of floats could be a
            // point or a size, and CCPoint can be assigned from either.
            auto reach = m_glyphHeight * scale;
            for (auto& offset : m_offsets) {
                offset.x = randomRange(-reach, reach);
                offset.y = randomRange(-reach, reach);
            }
        }

        for (std::size_t i = 0; i < m_chars.size(); ++i) {
            auto& offset = m_offsets[i];

            m_chars[i]->setScale(scale);
            m_chars[i]->setPosition({
                origin.x + m_bases[i] * scale + offset.x,
                origin.y + offset.y
            });
            m_chars[i]->setVisible(visible);
        }
    }

    // A real FPS counter is never perfectly steady: every so often a frame takes
    // a bit longer and the number drops by one or two before it goes back. This
    // does the same at the target number, on the game's real frame time, so the
    // dips last about as long as they would on a real monitor. How often they
    // happen, how long they last, how irregular they are and how many frames
    // they can take off all come from the settings.
    int64_t jitteredValue(int64_t target, bool jitter) {
        if (!jitter || target <= 0) {
            m_drop = 0;
            m_dropTimer = 0.f;
            return target;
        }

        auto director = CCDirector::get();
        auto dt = director ? director->getDeltaTime() : 0.f;
        if (dt <= 0.f || dt > 0.5f)
            dt = 1.f / 60.f;

        auto mod = Mod::get();
        auto every = static_cast<float>(mod->getSettingValue<double>("drop-rate"));
        auto length = static_cast<float>(mod->getSettingValue<double>("drop-time"));
        auto randomness = static_cast<float>(mod->getSettingValue<double>("drop-randomness"));
        auto biggest = mod->getSettingValue<int64_t>("drop-max");
        if (every < 0.05f)
            every = 0.05f;
        if (length < 0.01f)
            length = 0.01f;
        if (length > every)
            length = every;
        if (biggest < 1)
            biggest = 1;
        if (biggest > 10)
            biggest = 10;

        m_dropTimer -= dt;
        if (m_dropTimer <= 0.f) {
            if (m_drop > 0) {
                // The dropped frames are done; steady again for a while.
                m_drop = 0;
                m_dropTimer = spread(every, randomness);
            } else {
                m_drop = randomDrop(biggest);
                if (m_drop > target)
                    m_drop = target;
                m_dropTimer = spread(length, randomness);
            }
        }

        return target - m_drop;
    }

    // How far a time can wander from the setting, in percent: 0 always gives
    // exactly the same time, 100 lets it be anything from nothing to double,
    // never shorter than 0.01 s.
    static float spread(float base, float randomness) {
        auto amount = randomness / 100.f;
        if (amount < 0.f)
            amount = 0.f;
        if (amount > 1.f)
            amount = 1.f;

        auto value = base * randomRange(1.f - amount, 1.f + amount);
        return value < 0.01f ? 0.01f : value;
    }

    // Bigger drops are rarer: a drop of 1 frame is common, a drop of 10 almost
    // never happens. Every size is weighted 1/n, so 1 is twice as likely as 2,
    // three times as likely as 3, and so on.
    static int64_t randomDrop(int64_t biggest) {
        double total = 0.0;
        for (int64_t n = 1; n <= biggest; ++n)
            total += 1.0 / static_cast<double>(n);

        double pick = total * (static_cast<double>(std::rand()) / (static_cast<double>(RAND_MAX) + 1.0));
        for (int64_t n = 1; n <= biggest; ++n) {
            pick -= 1.0 / static_cast<double>(n);
            if (pick <= 0.0)
                return n;
        }

        return biggest;
    }

    static float randomRange(float low, float high) {
        return low + (high - low) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
    }

private:
    inline static FakeFPSOverlay* s_overlay = nullptr;

    CCLabelBMFont* m_whole = nullptr;
    std::vector<CCLabelBMFont*> m_chars;
    std::vector<float> m_bases;
    std::vector<CCPoint> m_offsets;

    std::string m_font = fakefps::kDefaultFont;
    std::string m_text;
    bool m_hasText = false;

    int64_t m_fps = 0;
    bool m_wild = false;
    float m_glyphHeight = 1.f;
    float m_wildTimer = 0.f;

    // How many frames to shave off right now, and how long until that changes.
    int64_t m_drop = 0;
    float m_dropTimer = 0.f;
};

// Hooking the director instead of one layer keeps the counter visible in the
// menu, the editor and in levels.
class $modify(FakeFPSDirector, CCDirector) {
    void drawScene() {
        CCDirector::drawScene();
        FakeFPSOverlay::tick(this->getRunningScene());
    }
};
