#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <fmt/format.h>
#include <filesystem>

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
        if (!m_hasText || fps != m_fps) {
            m_hasText = true;
            m_fps = fps;
            m_label->setString(fmt::format("FPS: {}", fps).c_str());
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

        m_label->setVisible(mod->getSettingValue<bool>("enabled"));
    }

protected:
    bool init() override {
        if (!CCNode::init())
            return false;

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

private:
    inline static FakeFPSOverlay* s_overlay = nullptr;

    CCLabelBMFont* m_label = nullptr;
    std::string m_font = fakefps::kDefaultFont;

    int64_t m_fps = 0;
    bool m_hasText = false;
};

// Hooking the director instead of one layer keeps the counter visible in the
// menu, the editor and in levels.
class $modify(FakeFPSDirector, CCDirector) {
    void drawScene() {
        CCDirector::drawScene();
        FakeFPSOverlay::tick(this->getRunningScene());
    }
};
