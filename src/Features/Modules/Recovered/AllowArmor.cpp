#include "NyxModules.hpp"

namespace nyx_recovered {
namespace {
constexpr std::array roles{HookRole::ArmorValue, HookRole::ArmorPointer,
    HookRole::ArmorSlotA, HookRole::ArmorSlotB, HookRole::ArmorSlotC,
    HookRole::ArmorActorSlot};
}
// 0x180150FC0: six hook targets plus a required native item helper.
bool AllowArmor::enable() {
    if (enabled_) return true;
    if (!host_.armorItemHelperAvailable()) return false;
    for (auto role : roles) if (!host_.available(role)) return false;
    std::size_t installed = 0;
    for (auto role : roles) {
        if (!host_.install(role)) {
            while (installed) host_.remove(roles[--installed]);
            return false;
        }
        ++installed;
    }
    enabled_ = true;
    return true;
}
// 0x180150EA0: four context callbacks first, then two ordinary predicates.
void AllowArmor::disable() noexcept {
    if (!enabled_) return;
    constexpr std::array order{3u, 2u, 4u, 5u, 0u, 1u};
    for (auto i : order) host_.remove(roles[i]);
    enabled_ = false;
}
// 0x180150E90 / 0x180150E70.
bool AllowArmor::predicateValue(int value) noexcept { return value == 1; }
bool AllowArmor::predicatePointer(const std::uint32_t* value) noexcept {
    return value && *value == 1;
}
// 0x1802D1750: slot order recovered from ASM data at 0x180421448.
// 0x180421458 decodes to minecraft:elytra via 0x180024280.
// The native helper's semantics remain unresolved; its result is supplied by the host.
unsigned AllowArmor::selectSlot(const ArmorView* inventory) {
    if (!inventory) return 1;
    constexpr std::array order{1u, 0u, 2u, 3u};
    for (unsigned slot : order) {
        const auto item = inventory->itemAt(slot);
        if (!item.present || !item.flag34 || !item.flag35) continue;
        if (item.identifier != "minecraft:elytra" || !item.nativeHelperAccepted) continue;
        return slot;
    }
    return 1;
}
// 0x1802D1650 resolves the actor's armor component before calling the same selector.
unsigned AllowArmor::selectActorSlot(const ArmorView* actorInventory) {
    return selectSlot(actorInventory);
}
}
