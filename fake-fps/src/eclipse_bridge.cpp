#include <Geode/Geode.hpp>

#include "eclipse/events.hpp"

using namespace geode::prelude;

// Optional integration with Eclipse Menu. Eclipse gives other mods a table of
// functions through a Geode event, including the ability to add a tab and
// components to its menu. That lets the counter be turned on and off from
// Eclipse instead of going through Geode's settings.
//
// No dependency on Eclipse is declared: if it is not installed, nobody answers
// the event, the table stays empty and every call below is skipped.
namespace {
    constexpr char const* kTabName = "Fake FPS";
    constexpr char const* kSetting = "enabled";

    // The toggle's id inside Eclipse. It is also the key Eclipse uses for the
    // toggle's live (unsaved) value.
    std::string eclipseToggleId() {
        return Mod::get()->expandSpriteName(kSetting);
    }
}

$on_mod(Loaded) {
    Loader::get()->queueInMainThread([] {
        auto& vtable = eclipse::__internal__::getVTable();
        if (!vtable.CreateMenuTab || !vtable.CreateToggle)
            return; // Eclipse is not installed.

        vtable.CreateMenuTab(kTabName);

        auto id = eclipseToggleId();
        auto toggle = vtable.CreateToggle(kTabName, id, "Show fake FPS", [](bool value) {
            Mod::get()->setSettingValue<bool>(kSetting, value);
        });
        if (!toggle)
            return;

        if (vtable.SetComponentDescription) {
            vtable.SetComponentDescription(
                toggle,
                "Turns the fake FPS counter on or off. The counter only shows inside a level."
            );
        }

        // Eclipse does not save this toggle - the mod's own setting is the real
        // value - so the checkbox starts from whatever the setting says.
        if (vtable.Config_setBool)
            vtable.Config_setBool(id, Mod::get()->getSettingValue<bool>(kSetting));
    });

    // Keep the Eclipse checkbox in step when the setting is changed from
    // Geode's own settings page.
    listenForSettingChanges<bool>(kSetting, [](bool value) {
        auto& vtable = eclipse::__internal__::getVTable();
        if (vtable.Config_setBool)
            vtable.Config_setBool(eclipseToggleId(), value);
    });
}
