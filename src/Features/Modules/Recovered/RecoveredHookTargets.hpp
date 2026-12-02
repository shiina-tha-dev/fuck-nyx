#pragma once
#include <SDK/SigManager.hpp>

namespace recovered_targets {
inline std::uintptr_t OffhandA() {
    auto module = hat::process::get_process_module();
    auto result = hat::find_pattern(hat::compile_signature<"56 48 83 EC 20 4C 89 CE 49 8B 01 48 8B 40 28 4C 89 C9 FF 15 ? ? ? ?">(), ".text", module);
    if (!result.has_result()) return 0;
    auto address = reinterpret_cast<std::uintptr_t>(result.get());
    if (address != module.address() + 0x29AC250) return 0;
    return address + 0x0;
}

inline std::uintptr_t OffhandB() {
    auto module = hat::process::get_process_module();
    auto result = hat::find_pattern(hat::compile_signature<"56 48 83 EC 20 4C 89 C6 49 8B 00 48 8B 40 28 4C 89 C1 FF 15 ? ? ? ?">(), ".text", module);
    if (!result.has_result()) return 0;
    auto address = reinterpret_cast<std::uintptr_t>(result.get());
    if (address != module.address() + 0x36005A0) return 0;
    return address + 0x0;
}

inline std::uintptr_t ArmorValue() {
    auto module = hat::process::get_process_module();
    auto result = hat::find_pattern(hat::compile_signature<"56 57 48 83 EC 28 83 7C 24 60 01 75 21 4C 89 CF 44 89 C6 4C 89 C9 E8 ? ? ? ? 84 C0 74 0F 48 89 F9 E8 ? ? ? ? 39 F0 0F 94 C0 EB 02 31 C0 48 83 C4 28 5F 5E C3">(), ".text", module);
    if (!result.has_result()) return 0;
    auto address = reinterpret_cast<std::uintptr_t>(result.get());
    if (address != module.address() + 0x9AA7200) return 0;
    return address + 0x0;
}

inline std::uintptr_t ArmorPointer() {
    auto module = hat::process::get_process_module();
    auto result = hat::find_pattern(hat::compile_signature<"56 57 48 83 EC 28 41 83 39 01 75 20 4C 89 C6 8B 3A 4C 89 C1 E8 ? ? ? ? 84 C0 74 0F 48 89 F1 E8 ? ? ? ? 39 F8 0F 94 C0 EB 02 31 C0 48 83 C4 28 5F 5E C3">(), ".text", module);
    if (!result.has_result()) return 0;
    auto address = reinterpret_cast<std::uintptr_t>(result.get());
    if (address != module.address() + 0x35FFB10) return 0;
    return address + 0x0;
}

inline std::uintptr_t ArmorSlotA() {
    auto module = hat::process::get_process_module();
    auto result = hat::find_pattern(hat::compile_signature<"4C 89 C0 FF 15 ? ? ? ? 48 89 C3 4C 8D 75 C8 4C 89 F1 E8 ? ? ? ?">(), ".text", module);
    if (!result.has_result()) return 0;
    auto address = reinterpret_cast<std::uintptr_t>(result.get());
    if (address != module.address() + 0x37E3321) return 0;
    return address + 0x0;
}

inline std::uintptr_t ArmorSlotB() {
    auto module = hat::process::get_process_module();
    auto result = hat::find_pattern(hat::compile_signature<"4C 89 C0 FF 15 ? ? ? ? 48 89 C7 48 8D 5D A8 48 89 D9 E8 ? ? ? ?">(), ".text", module);
    if (!result.has_result()) return 0;
    auto address = reinterpret_cast<std::uintptr_t>(result.get());
    if (address != module.address() + 0x2E4E1A) return 0;
    return address + 0x0;
}

inline std::uintptr_t ArmorSlotC() {
    auto module = hat::process::get_process_module();
    auto result = hat::find_pattern(hat::compile_signature<"4C 89 C0 FF 15 ? ? ? ? 48 89 C7 48 8B 00 48 8B 40 28 48 89 F9 FF 15 ? ? ? ? 84 C0 0F 84 ? ? ? ? 48 8B 47 08 48 85 C0 0F 84 ? ? ? ? 4C 8B 30">(), ".text", module);
    if (!result.has_result()) return 0;
    auto address = reinterpret_cast<std::uintptr_t>(result.get());
    if (address != module.address() + 0x2C2CE8C) return 0;
    return address + 0x0;
}

inline std::uintptr_t ArmorActorSlot() {
    auto module = hat::process::get_process_module();
    auto result = hat::find_pattern(hat::compile_signature<"48 8B 80 D8 04 00 00 4C 8D 45 A8 48 89 F1 BA 01 00 00 00 FF 15 ? ? ? ?">(), ".text", module);
    if (!result.has_result()) return 0;
    auto address = reinterpret_cast<std::uintptr_t>(result.get());
    if (address != module.address() + 0x2C2CFEE) return 0;
    return address + 0x13;
}

inline std::uintptr_t ArmorItemHelper() {
    auto module = hat::process::get_process_module();
    auto result = hat::find_pattern(hat::compile_signature<"55 56 57 53 48 81 EC D8 00 00 00 48 8D AC 24 80 00 00 00 48 C7 45 50 FE FF FF FF 48 89 CF 48 8D 75 40 48 89">(), ".text", module);
    if (!result.has_result()) return 0;
    auto address = reinterpret_cast<std::uintptr_t>(result.get());
    if (address != module.address() + 0x1A5BC90) return 0;
    return address + 0x0;
}

}
