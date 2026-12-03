#include <Geode/Geode.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <fmt/format.h>
#include <filesystem>
#include <cstdlib>
#include <ctime>

using namespace geode::prelude;

// A single fake "FPS: <number>" line, drawn with a font, size and position the
// user picks in the mod's settings.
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
    // settings. The label is only rebuilt when the font has to change.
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

        if (auto font = fakefps::resolveFont(); font != m_font) {
            m_font = font;
            rebuildLabel();
        }

        if (!m_label)
            return;

        auto fps = mod->getSettingValue<int64_t>("fake-fps");
        auto shown = this->jitteredValue(fps, mod->getSettingValue<bool>("jitter"));
        if (!m_hasText || shown != m_fps) {
            m_hasText = true;
            m_fps = shown;
            m_label->setString(fmt::format("FPS: {}", shown).c_str());
        }

        auto size = static_cast<float>(mod->getSettingValue<double>("size"));
        auto posX = static_cast<float>(mod->getSettingValue<double>("pos-x"));
        auto posY = static_cast<float>(mod->getSettingValue<double>("pos-y"));

        m_label->setScale(size > 0.f ? size : 0.62f);

        // Percent of the screen, so the counter keeps its place at any resolution.
        auto winSize = CCDirector::get()->getWinSize();
        m_label->setPosition({
            winSize.width * posX / 100.f,
            winSize.height - winSize.height * posY / 100.f
        });

        // Only while a level is actually being played - the menu and the editor
        // have no PlayLayer, so the counter stays hidden there.
        auto inLevel = PlayLayer::get() != nullptr;
        m_label->setVisible(inLevel && mod->getSettingValue<bool>("enabled"));
    }

protected:
    bool init() override {
        if (!CCNode::init())
            return false;

        std::srand(static_cast<unsigned>(std::time(nullptr)));

        m_font = fakefps::resolveFont();
        rebuildLabel();

        s_overlay = this;
        return true;
    }

    void rebuildLabel() {
        if (m_label) {
            this->removeChild(m_label, true);
            m_label = nullptr;
        }

        auto label = CCLabelBMFont::create("FPS: 0", m_font.c_str());
        if (!label)
            label = CCLabelBMFont::create("FPS: 0", fakefps::kDefaultFont);
        if (!label)
            return;

        // Anchored at its top-left corner, so the position settings read like
        // the corner of the text.
        label->setAnchorPoint({0.f, 1.f});
        this->addChild(label, 1);

        m_label = label;
        m_hasText = false;
    }

    void onExit() override {
        if (s_overlay == this)
            s_overlay = nullptr;
        if (m_label) {
            this->removeChild(m_label, true);
            m_label = nullptr;
        }
        CCNode::onExit();
    }

    // A real FPS counter is never perfectly steady: every so often a frame takes
    // a bit longer and the number drops by one or two before it goes back. This
    // does the same at the target number, on the game's real frame time, so the
    // dips last about as long as they would on a real monitor. How often they
    // happen and how long they last both come from the settings.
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
        if (every < 0.05f)
            every = 0.05f;
        if (length < 0.01f)
            length = 0.01f;
        if (length > every)
            length = every;

        m_dropTimer -= dt;
        if (m_dropTimer <= 0.f) {
            if (m_drop > 0) {
                // The dropped frames are done; steady again for a while.
                m_drop = 0;
                m_dropTimer = randomRange(every * 0.7f, every * 1.3f);
            } else {
                auto most = target < 2 ? target : 2;
                m_drop = randomInt(1, most);
                m_dropTimer = randomRange(length * 0.75f, length * 1.25f);
            }
        }

        return target - m_drop;
    }

    static float randomRange(float low, float high) {
        return low + (high - low) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
    }

    static int64_t randomInt(int64_t low, int64_t high) {
        return low + std::rand() % static_cast<int>(high - low + 1);
    }

private:
    inline static FakeFPSOverlay* s_overlay = nullptr;

    CCLabelBMFont* m_label = nullptr;
    std::string m_font = fakefps::kDefaultFont;

    int64_t m_fps = 0;
    bool m_hasText = false;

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
