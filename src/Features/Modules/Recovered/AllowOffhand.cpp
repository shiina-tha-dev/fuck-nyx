#include "NyxModules.hpp"

namespace nyx_recovered {
namespace { constexpr std::array roles{HookRole::OffhandA, HookRole::OffhandB}; }
// 0x180151B50: both targets must resolve; on failure the module disables.
// Hook transaction/rollback is a source-level adapter, not original ABI.
bool AllowOffhand::enable() {
    if (enabled_) return true;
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
// 0x180151A60: remove both hooks and unregister on disable.
void AllowOffhand::disable() noexcept {
    if (!enabled_) return;
    for (auto role : roles) host_.remove(role);
    enabled_ = false;
}
// Both targets use 0x180029630, a constant true callback.
bool AllowOffhand::predicateA() noexcept { return true; }
bool AllowOffhand::predicateB() noexcept { return true; }
}
