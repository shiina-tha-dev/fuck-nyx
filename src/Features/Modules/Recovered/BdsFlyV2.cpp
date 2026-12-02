#include "NyxModules.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace nyx_recovered {
// 0x18013EE00 and 0x18013EF70: stable compaction after block reconciliation.
void BdsFlyV2::reconcile(V2World& world, std::optional<BlockPos> center) {
    std::erase_if(tracked_, [&](const TrackedBlock& entry) {
        const auto name = world.blockName(entry.position);
        // Original block-name helper returns false for an unavailable block.
        if (!name || *name != "minecraft:invisible_bedrock") return true;
        if (center) {
            const auto dx = std::int64_t(center->x) - entry.position.x;
            const auto dy = std::int64_t(center->y) - entry.position.y;
            const auto dz = std::int64_t(center->z) - entry.position.z;
            if (std::abs(dx) <= 4 && std::abs(dz) <= 4 && dy >= 0 && dy <= 3)
                return false;
        }
        return world.applyLocalBlockUpdate(entry.position, entry.original);
    });
    if (!center && tracked_.empty()) world_ = 0;
}
// 0x18013F3E0: V2 tick branch. Host adapter models original native calls.
void BdsFlyV2::tick(V2World* world, std::optional<Position> position,
                    std::uint8_t* inputBytes, std::uint32_t* movementState) {
    if (!world || !world->identity()) {
        tracked_.clear(); world_ = 0; return;
    }
    if (world_ != world->identity()) {
        tracked_.clear(); world_ = world->identity();
    }
    // Caller provides at least three bytes, or nullptr if component unavailable.
    if (!inputBytes) return;
    const bool reset = (inputBytes[0] & 5u) || (inputBytes[2] & 0x20u);
    inputBytes[0] &= 0xFAu;
    inputBytes[2] &= 0xDFu;
    if (movementState) *movementState = 0;
    if (reset) { reconcile(*world, std::nullopt); return; }
    if (!position) return;
    const float x = position->x, y = position->y - 1.62f, z = position->z;
    const auto valid = [](float p) { return std::isfinite(p) && std::abs(p) <= 30000000.f; };
    if (!valid(x) || !valid(y) || !valid(z)) return;
    BlockPos center{static_cast<int>(std::floor(x)),
                    std::max(-64, static_cast<int>(std::floor(y + 0.01f)) - 1),
                    static_cast<int>(std::floor(z))};
    reconcile(*world, center);
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dz = -1; dz <= 1; ++dz) {
            if (tracked_.size() >= trackingLimit) return;
            const BlockPos candidate{center.x + dx, center.y, center.z + dz};
            const auto before = world->blockName(candidate);
            if (!before || *before != "minecraft:air") continue;
            if (!world->applyLocalBlockUpdate(candidate, invisibleBedrockId)) return;
            const auto after = world->blockName(candidate);
            if (!after || *after != "minecraft:invisible_bedrock") {
                world->applyLocalBlockUpdate(candidate, restoreId);
                return;
            }
            tracked_.push_back({candidate, restoreId});
        }
    }
}
// 0x18013EF70: disable path retains failed restorations in the same world.
void BdsFlyV2::onDisable(V2World* world) {
    if (!world || world->identity() != world_) {
        tracked_.clear(); world_ = 0; return;
    }
    reconcile(*world, std::nullopt);
}
// 0x18013F290: world-changing event path clears the list even if restoration failed.
void BdsFlyV2::onWorldReset(V2World* world) {
    onDisable(world);
    tracked_.clear(); world_ = 0;
}
void BdsFlyV2::onBlockUpdate(BlockPos pos, std::uint32_t layer) {
    if (layer == 0) std::erase_if(tracked_, [&](const auto& entry) { return entry.position == pos; });
}
}
