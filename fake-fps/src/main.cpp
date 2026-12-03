#include <Geode/Geode.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <fmt/format.h>
#include <filesystem>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

using namespace geode::prelude;

// A single fake "FPS: <number>" line, drawn with a font, size and position the
// user picks in the mod's settings. When the number is absurdly large it keeps
// dropping frames, the way a real counter does when it can't keep up, so the
// digits churn instead of sitting still.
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
        auto jitter = mod->getSettingValue<bool>("jitter");

        // A range of its own: instead of one number that dips, the counter
        // picks any number between the two, like a real one that can't hold a
        // steady frame rate.
        auto lowest = mod->getSettingValue<int64_t>("min-fps");
        auto highest = mod->getSettingValue<int64_t>("max-fps");
        if (lowest < 0)
            lowest = 0;
        auto ranged = highest > lowest;

        // The slots have to fit the longest number that can show up.
        auto top = ranged ? highest : fps;
        auto shown = ranged ? top : this->jitteredValue(fps, jitter);

        auto font = fakefps::resolveFont();

        // A number this big can never be a real FPS, so it doesn't have to read
        // like one: it keeps dropping frames instead of sitting still.
        auto wild = ranged || (mod->getSettingValue<bool>("chaos")
            && shown >= mod->getSettingValue<int64_t>("chaos-above"));

        if (!m_hasText || shown != m_fps || font != m_font || wild != m_wild
            || ranged != m_ranged)
            this->rebuild(shown, font, wild, ranged);

        		auto size = static_cast<float>(mod->getSettingValue<double>("size"));
		auto posX = static_cast<float>(mod->getSettingValue<double>("pos-x"));
		auto posY = static_cast<float>(mod->getSettingValue<double>("pos-y"));
		auto opacity = static_cast<float>(mod->getSettingValue<double>("opacity"));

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
			m_whole->setOpacity(static_cast<unsigned char>(std::lround(opacity / 100.f * 255.f)));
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
    // label; a wild one is a fixed "FPS: " plus one label per digit, so each
    // digit can change on its own without the line moving.
    void rebuild(int64_t shown, std::string const& font, bool wild, bool ranged) {
        m_hasText = true;
        m_fps = shown;
        m_font = font;
        m_wild = wild;
        m_ranged = ranged;

        this->clearLabels();

        m_text = fmt::format("FPS: {}", shown);
        m_digitCount = m_text.size() > 0 ? m_text.size() - 5 : 1;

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
    }

    // "FPS: " stays put; every digit gets a slot as wide as a zero, so a digit
    // can turn into any other digit without shifting the ones after it.
    void buildWild() {
        m_prefix = this->makeLabel("FPS: ");
        if (!m_prefix)
            return;

        m_prefix->setAnchorPoint({0.f, 1.f});
        this->addChild(m_prefix, 1);
        m_prefixWidth = m_prefix->getContentSize().width;

        auto probe = this->makeLabel("0");
        m_digitWidth = probe ? probe->getContentSize().width : 0.f;

        auto digits = m_text.substr(5);
        for (std::size_t i = 0; i < m_digitCount; ++i) {
            auto c = i < digits.size() ? digits[i] : '0';
            auto digit = this->makeLabel(std::string(1, c));
            if (!digit)
                continue;

            digit->setAnchorPoint({0.f, 1.f});
            this->addChild(digit, 1);
            m_digits.push_back(digit);
        }

        m_wildText = digits;
        m_wildOffset = 0;
        m_scrambleTimer = 0.f;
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

        if (m_prefix) {
            this->removeChild(m_prefix, true);
            m_prefix = nullptr;
        }

        for (auto digit : m_digits)
            this->removeChild(digit, true);

        m_digits.clear();
    }

    // About twenty times a second the number takes a drop, so the digits churn
    // like a counter that is losing frames - the last digits all the time, the
    // leading ones only when a bigger drop lands. The line still gets hidden
    // and shown as a whole.
    	void placeWild(CCPoint origin, float scale, bool visible) {
		if (!m_prefix || m_digits.empty())
			return;

		auto mod = Mod::get();
		auto opacity = static_cast<float>(mod->getSettingValue<double>("opacity"));
		auto opacityByte = static_cast<unsigned char>(std::lround(opacity / 100.f * 255.f));

		auto director = CCDirector::get();
        auto dt = director ? director->getDeltaTime() : 0.f;
        if (dt <= 0.f || dt > 0.5f)
            dt = 1.f / 60.f;

        m_scrambleTimer -= dt;
        if (m_scrambleTimer <= 0.f) {
            if (m_ranged) {
                // Any number in the range, a few times a second: the counter
                // never settles on one frame rate.
                				m_scrambleTimer = 0.1f;
                auto low = mod->getSettingValue<int64_t>("min-fps");
                auto high = mod->getSettingValue<int64_t>("max-fps");
                if (low < 0)
                    low = 0;
                if (high < low)
                    high = low;
                this->showWild(randomBetween(low, high));
            } else {
                m_scrambleTimer = 0.05f;
                this->showWild(this->wildValue(m_fps));
            }
        }

        		m_prefix->setScale(scale);
		m_prefix->setPosition(origin);
		m_prefix->setVisible(visible);
		m_prefix->setOpacity(opacityByte);

        for (std::size_t i = 0; i < m_digits.size(); ++i) {
            // A shorter number loses its leading slots, so the digits that are
            // left stay right up against the ones after them.
            auto filled = i >= m_wildOffset;
            			m_digits[i]->setScale(scale);
			m_digits[i]->setPosition({
				origin.x + (m_prefixWidth + static_cast<float>(i) * m_digitWidth) * scale,
				origin.y
			});
			m_digits[i]->setVisible(visible && filled);
			m_digits[i]->setOpacity(opacityByte);
        }
    }

    // Puts a number into the digit slots, right aligned, so a number that is
    // one digit shorter keeps its last digit where it was.
    void showWild(int64_t value) {
        m_wildText = std::to_string(value);
        if (m_wildText.size() > m_digits.size())
            m_wildText = m_wildText.substr(m_wildText.size() - m_digits.size());
        m_wildOffset = m_digits.size() - m_wildText.size();

        for (std::size_t i = 0; i < m_digits.size(); ++i) {
            if (i < m_wildOffset)
                continue;

            auto c = m_wildText[i - m_wildOffset];
            m_digits[i]->setString(std::string(1, c).c_str());
        }
    }

    // The number that shows while the counter is wild: still the size it was
    // set to, but a slice of it has just been dropped. A small slice is far
    // more common than a big one, so most of the time only the last digits
    // change and now and then the whole number takes a dive - like a real FPS
    // counter that can't keep up.
    int64_t wildValue(int64_t target) {
        if (target <= 0)
            return 0;

        auto u = static_cast<double>(std::rand()) / (static_cast<double>(RAND_MAX) + 1.0);
        auto fraction = 0.001 + 0.12 * u * u;

        auto drop = static_cast<int64_t>(std::llround(static_cast<double>(target) * fraction));
        if (drop < 1)
            drop = 1;
        if (drop > target)
            drop = target;

        return target - drop;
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

    // A whole number from low up to high, both ends included.
    static int64_t randomBetween(int64_t low, int64_t high) {
        if (high <= low)
            return low;

        auto span = static_cast<double>(high - low) + 1.0;
        auto pick = static_cast<double>(std::rand()) / (static_cast<double>(RAND_MAX) + 1.0);
        return low + static_cast<int64_t>(span * pick);
    }

    static float randomRange(float low, float high) {
        return low + (high - low) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
    }

private:
    inline static FakeFPSOverlay* s_overlay = nullptr;

    CCLabelBMFont* m_whole = nullptr;
    CCLabelBMFont* m_prefix = nullptr;
    std::vector<CCLabelBMFont*> m_digits;

    std::string m_font = fakefps::kDefaultFont;
    std::string m_text;
    bool m_hasText = false;

    int64_t m_fps = 0;
    bool m_wild = false;
    bool m_ranged = false;
    std::size_t m_digitCount = 1;
    float m_prefixWidth = 0.f;
    float m_digitWidth = 0.f;
    float m_scrambleTimer = 0.f;
    std::string m_wildText;
    std::size_t m_wildOffset = 0;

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
