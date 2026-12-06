#include <Geode/Geode.hpp>

#include <array>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>

#include "eclipse/events.hpp"

using namespace geode::prelude;

// Optional integration with Eclipse Menu. Eclipse gives other mods a table of
// functions through a Geode event, including the ability to add a tab and
// components to its menu. That puts the counter's settings next to everything
// else in Eclipse instead of in Geode's settings page.
//
// No dependency on Eclipse is declared: if it is not installed, nobody answers
// the event, the table stays empty and every call below is skipped.
namespace {
    constexpr char const* kTabName = "Fake FPS";

    // The settings the tab offers, in the order they are listed. Each one's
    // name, description, type and limits come from the setting itself, so
    // mod.json stays the only place they are written down.
    constexpr std::array<char const*, 15> kSettingKeys{
        "enabled",
        "fake-fps", "min-fps", "max-fps",
        "jitter", "drop-rate", "drop-time", "drop-randomness", "drop-max",
        "chaos", "chaos-above",
        "size", "pos-x", "pos-y", "opacity"
    };

    // The fonts the Font setting offers, in the same order as mod.json.
    constexpr std::array<char const*, 6> kFonts{
        "bigFont.fnt", "goldFont.fnt", "chatFont.fnt",
        "gjFont01.fnt", "gjFont05.fnt", "gjFont07.fnt"
    };

    using VTable = eclipse::__internal__::VTable;

    VTable const& vtable() {
        return eclipse::__internal__::getVTable();
    }

    // Eclipse keeps a live value for every component, separate from the mod's
    // settings. These keep the two in step.
    void mirrorBool(std::string const& id, bool value) {
        if (vtable().Config_setBool)
            vtable().Config_setBool(id, value);
    }

    void mirrorNumber(std::string const& id, double value) {
        if (vtable().Config_setDouble)
            vtable().Config_setDouble(id, value);
    }

    // The id each component uses inside Eclipse, and the key of its live value.
    std::string componentId(std::string const& key) {
        return Mod::get()->expandSpriteName(key);
    }

    template <typename T>
    std::optional<float> asFloat(std::optional<T> const& value) {
        return value ? std::optional<float>(static_cast<float>(*value)) : std::nullopt;
    }

    void addToggle(std::shared_ptr<Setting> const& setting) {
        if (!vtable().CreateToggle)
            return;

        auto key = setting->getKey();
        auto id = componentId(key);
        auto component = vtable().CreateToggle(kTabName, id, setting->getDisplayName(), [key](bool value) {
            Mod::get()->setSettingValue<bool>(key, value);
        });
        if (!component)
            return;

        if (vtable().SetComponentDescription)
            vtable().SetComponentDescription(component, setting->getDescription().value_or(""));

        mirrorBool(id, Mod::get()->getSettingValue<bool>(key));
    }

    // Eclipse only has a float field; whole numbers are rounded on the way in.
    template <typename T>
    void addNumber(std::shared_ptr<Setting> const& setting, std::optional<float> min, std::optional<float> max) {
        if (!vtable().CreateInputFloat)
            return;

        auto key = setting->getKey();
        auto id = componentId(key);
        // The name comes first here: Eclipse passes the field's second string to
        // its addInputFloat as the title, so the other order shows the id.
        auto component = vtable().CreateInputFloat(kTabName, setting->getDisplayName(), id, [key](float value) {
            if constexpr (std::is_same_v<T, int64_t>)
                Mod::get()->setSettingValue<int64_t>(key, std::llround(value));
            else
                Mod::get()->setSettingValue<double>(key, static_cast<double>(value));
        });
        if (!component)
            return;

        if (vtable().SetComponentDescription)
            vtable().SetComponentDescription(component, setting->getDescription().value_or(""));
        if (vtable().SetInputFloatParams)
            vtable().SetInputFloatParams(component, min, max, std::is_same_v<T, int64_t> ? "%.0f" : "%.2f");

        mirrorNumber(id, static_cast<double>(Mod::get()->getSettingValue<T>(key)));
    }

    void addControl(std::string_view key) {
        auto setting = Mod::get()->getSetting(key);
        if (!setting)
            return;

        if (geode::cast::typeinfo_pointer_cast<BoolSetting>(setting)) {
            addToggle(setting);
        } else if (auto whole = geode::cast::typeinfo_pointer_cast<IntSetting>(setting)) {
            addNumber<int64_t>(setting, asFloat(whole->getMinValue()), asFloat(whole->getMaxValue()));
        } else if (auto real = geode::cast::typeinfo_pointer_cast<FloatSetting>(setting)) {
            addNumber<double>(setting, asFloat(real->getMinValue()), asFloat(real->getMaxValue()));
        }
    }

    std::string fontText(std::string const& font) {
        return "Font: " + font;
    }

    // Eclipse has no dropdown, so the font is a button that steps through the
    // list for the label above it. A custom font file still wins over this one
    // when it is set.
    void addFontControl() {
        auto const& vt = vtable();
        if (!vt.CreateLabel || !vt.CreateButton)
            return;

        auto setting = Mod::get()->getSetting("font");
        if (!setting)
            return;

        auto label = vt.CreateLabel(kTabName, fontText(Mod::get()->getSettingValue<std::string>("font")));

        auto button = vt.CreateButton(kTabName, "Next font", [label] {
            auto current = Mod::get()->getSettingValue<std::string>("font");

            auto next = kFonts.front();
            for (std::size_t i = 0; i < kFonts.size(); ++i) {
                if (current == kFonts[i]) {
                    next = kFonts[(i + 1) % kFonts.size()];
                    break;
                }
            }

            Mod::get()->setSettingValue<std::string>("font", next);
        });

        if (button && vt.SetComponentDescription)
            vt.SetComponentDescription(button, setting->getDescription().value_or(""));

        listenForSettingChanges<std::string>("font", [label](std::string value) {
            if (vtable().SetLabelText)
                vtable().SetLabelText(label, fontText(value));
        });
    }
}

$on_mod(Loaded) {
    Loader::get()->queueInMainThread([] {
        if (!vtable().CreateMenuTab || !vtable().CreateToggle)
            return; // Eclipse is not installed.

        vtable().CreateMenuTab(kTabName);

        for (auto key : kSettingKeys)
            addControl(key);

        addFontControl();

        // Eclipse's components hold their own live values, so a change made in
        // Geode's settings page has to be copied over to them.
        listenForAllSettingChanges([](std::string_view key, std::shared_ptr<Setting> const& setting) {
            auto id = componentId(std::string(key));

            if (auto boolean = geode::cast::typeinfo_pointer_cast<BoolSetting>(setting))
                mirrorBool(id, boolean->getValue());
            else if (auto whole = geode::cast::typeinfo_pointer_cast<IntSetting>(setting))
                mirrorNumber(id, static_cast<double>(whole->getValue()));
            else if (auto real = geode::cast::typeinfo_pointer_cast<FloatSetting>(setting))
                mirrorNumber(id, real->getValue());
        }, Mod::get());
    });
}
