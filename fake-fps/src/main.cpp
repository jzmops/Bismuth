#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <fmt/format.h>

using namespace geode::prelude;

// The look is lifted from the Minecraft overlay: a big white "FPS: <number>"
// with a smaller, slightly dim periwinkle CPS line underneath it.
namespace fakefps {
    constexpr float kFpsScale  = 0.62f;
    constexpr float kCpsScale  = 0.40f;
    constexpr float kMarginX   = 7.f;
    constexpr float kMarginTop = 5.f;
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
    // there yet (new scene, menu -> level, ...) and keeps the number in sync
    // with the settings. Labels are only rebuilt when a setting actually changed.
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

        if (overlay->m_hasValue)
            overlay->refresh();
    }

    void refresh() {
        auto mod = Mod::get();

        bool enabled = mod->getSettingValue<bool>("enabled");
        auto fps = mod->getSettingValue<int64_t>("fake-fps");

        if (enabled != m_enabled) {
            m_enabled = enabled;
            m_fpsLabel->setVisible(enabled);
            m_cpsLabel->setVisible(enabled);
        }

        if (!m_hasValue || fps != m_fps) {
            m_hasValue = true;
            m_fps = fps;
            m_fpsLabel->setString(fmt::format("FPS: {}", fps).c_str());
        }
    }

protected:
    bool init() override {
        if (!CCNode::init())
            return false;

        auto winSize = CCDirector::get()->getWinSize();

        m_fpsLabel = CCLabelBMFont::create("FPS: 0", "bigFont.fnt");
        m_fpsLabel->setAnchorPoint({0.f, 1.f});
        m_fpsLabel->setScale(fakefps::kFpsScale);
        m_fpsLabel->setPosition({fakefps::kMarginX, winSize.height - fakefps::kMarginTop});
        this->addChild(m_fpsLabel, 1);

        // Matching the screenshot: "0/0/0 CPS" in a dimmer, slightly blue white.
        m_cpsLabel = CCLabelBMFont::create("0/0/0 CPS", "bigFont.fnt");
        m_cpsLabel->setAnchorPoint({0.f, 1.f});
        m_cpsLabel->setScale(fakefps::kCpsScale);
        m_cpsLabel->setColor({206, 206, 255});
        m_cpsLabel->setOpacity(180);

        float fpsLineHeight = m_fpsLabel->getContentSize().height * fakefps::kFpsScale;
        m_cpsLabel->setPosition({
            fakefps::kMarginX + 2.f,
            winSize.height - fakefps::kMarginTop - fpsLineHeight * 0.93f
        });
        this->addChild(m_cpsLabel, 1);

        s_overlay = this;
        this->refresh();

        return true;
    }

    void onExit() override {
        if (s_overlay == this)
            s_overlay = nullptr;
        CCNode::onExit();
    }

private:
    inline static FakeFPSOverlay* s_overlay = nullptr;

    CCLabelBMFont* m_fpsLabel = nullptr;
    CCLabelBMFont* m_cpsLabel = nullptr;

    int64_t m_fps = 0;
    bool m_enabled = true;
    bool m_hasValue = false;
};

// Hooking the director instead of one layer keeps the counter visible in the
// menu, the editor and in levels, just like the debug overlay in the reference.
class $modify(FakeFPSDirector, CCDirector) {
    void drawScene() {
        CCDirector::drawScene();
        FakeFPSOverlay::tick(this->getRunningScene());
    }
};
