// Eclipse Menu's public API, reduced to what this mod needs.
//
// The real header is include/events.hpp in Eclipse Menu
// (https://git.eclipse.menu/EclipseMenu/EclipseMenu), licensed under the
// Eclipse Public License 2.0; see UPSTREAM.md in this folder. Eclipse hands
// this table to other mods through a Geode event at runtime, so a mod can add
// components to its menu without depending on or linking against Eclipse.
//
// Every entry of Eclipse's table is a function pointer, in a fixed order. The
// entries this mod never calls are kept as opaque pointers so the layout stays
// the same - Eclipse writes the whole table into this struct, and a shorter one
// would be overwritten past its end. The unused entries are also what lets this
// compile against older Geode headers, which do not declare every type the
// current Eclipse header mentions.
#pragma once
#ifndef FAKEFPS_ECLIPSE_EVENTS_HPP
#define FAKEFPS_ECLIPSE_EVENTS_HPP

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include <Geode/loader/Event.hpp>

namespace eclipse::__internal__ {
    constexpr size_t API_VERSION = 1;

    struct VTable {
        // An entry this mod does not call; any function pointer will do.
        using Opaque = void(*)();

        // config
        Opaque Config_getBool;
        Opaque Config_getInt;
        Opaque Config_getDouble;
        Opaque Config_getString;
        Opaque Config_getStringView;
        Opaque Config_getBoolInternal;
        Opaque Config_getIntInternal;
        Opaque Config_getDoubleInternal;
        Opaque Config_getStringInternal;
        Opaque Config_getStringViewInternal;

        void(*Config_setBool)(std::string_view, bool);
        Opaque Config_setInt;
        void(*Config_setDouble)(std::string_view, double);
        Opaque Config_setString;
        Opaque Config_setStringView;
        Opaque Config_setBoolInternal;
        Opaque Config_setIntInternal;
        Opaque Config_setDoubleInternal;
        Opaque Config_setStringInternal;
        Opaque Config_setStringViewInternal;

        // label
        Opaque FormatRiftString;
        Opaque GetRiftVariableNull;
        Opaque GetRiftVariableBool;
        Opaque GetRiftVariableInt;
        Opaque GetRiftVariableDouble;
        Opaque GetRiftVariableString;
        Opaque GetRiftVariableObject;
        Opaque SetRiftVariableNull;
        Opaque SetRiftVariableBool;
        Opaque SetRiftVariableInt;
        Opaque SetRiftVariableDouble;
        Opaque SetRiftVariableString;
        Opaque SetRiftVariableObject;

        // modules
        Opaque RegisterCheat;
        Opaque LoadReplay;
        Opaque LoadReplayFromData;
        Opaque CheckCheatsEnabled;
        Opaque CheckCheatedInAttempt;
        Opaque GetHackingModules;

        // components
        void(*CreateMenuTab)(std::string_view);
        size_t(*CreateLabel)(std::string_view, std::string);
        size_t(*CreateToggle)(std::string_view, std::string, std::string, geode::Function<void(bool)>);
        size_t(*CreateInputFloat)(std::string_view, std::string, std::string, geode::Function<void(float)>);
        size_t(*CreateButton)(std::string_view, std::string, geode::Function<void()>);
        void(*SetComponentDescription)(size_t, std::string);
        void(*SetLabelText)(size_t, std::string);
        void(*SetInputFloatParams)(size_t, std::optional<float>, std::optional<float>, std::optional<std::string>);

        // cheat locks
        Opaque LockCheats;
        Opaque UnlockCheats;
        Opaque AreCheatsLocked;
    };

    struct FetchVTableEvent : geode::Event<FetchVTableEvent, bool(VTable&, size_t)> {
        using Event::Event;
    };

    inline VTable const& getVTable() {
        static VTable vtable{};
        static bool initialized = false;
        if (!initialized) {
            initialized = FetchVTableEvent().send(vtable, API_VERSION);
        }
        return vtable;
    }
}

#endif // FAKEFPS_ECLIPSE_EVENTS_HPP
