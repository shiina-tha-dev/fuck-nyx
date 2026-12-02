#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace nyx_recovered {
struct BlockPos {
    std::int32_t x{}, y{}, z{};
    bool operator==(const BlockPos&) const = default;
};
struct TrackedBlock { BlockPos position; std::uint32_t original; };
static_assert(sizeof(TrackedBlock) == 16);
struct Position { float x{}, y{}, z{}; };
// Portable interface. Implementations must be supplied by the host; no native ABI assumed.
class V2World {
public:
    virtual ~V2World() = default;
    virtual std::uintptr_t identity() const noexcept = 0;
    virtual std::optional<std::string_view> blockName(BlockPos) const = 0;
    virtual bool applyLocalBlockUpdate(BlockPos, std::uint32_t runtimeId) = 0;
};
class BdsFlyV2 {
public:
    static constexpr int modeIndex = 2;
    static constexpr std::size_t trackingLimit = 0x144;
    static constexpr std::uint32_t invisibleBedrockId = 0x654687C0u;
    static constexpr std::uint32_t restoreId = 0xDBF44120u;
    void tick(V2World*, std::optional<Position>, std::uint8_t* inputBytes,
              std::uint32_t* movementState);
    void onDisable(V2World*);
    void onWorldReset(V2World*);
    void onBlockUpdate(BlockPos, std::uint32_t layer);
    const std::vector<TrackedBlock>& tracked() const noexcept { return tracked_; }
private:
    void reconcile(V2World&, std::optional<BlockPos>);
    std::uintptr_t world_{};
    std::vector<TrackedBlock> tracked_;
};

// Named roles are inferred from callbacks. This is not a native hook ABI.
enum class HookRole {
    OffhandA, OffhandB, ArmorValue, ArmorPointer,
    ArmorSlotA, ArmorSlotB, ArmorSlotC, ArmorActorSlot
};
class HookHost {
public:
    virtual ~HookHost() = default;
    virtual bool available(HookRole) const noexcept = 0;
    virtual bool armorItemHelperAvailable() const noexcept = 0;
    virtual bool install(HookRole) = 0;
    virtual void remove(HookRole) noexcept = 0;
};
class AllowOffhand {
public:
    static constexpr std::string_view name = "AllowOffhand";
    explicit AllowOffhand(HookHost& host) : host_(host) {}
    ~AllowOffhand() { disable(); }
    AllowOffhand(const AllowOffhand&) = delete;
    AllowOffhand& operator=(const AllowOffhand&) = delete;
    bool enable();
    void disable() noexcept;
    bool enabled() const noexcept { return enabled_; }
    static bool predicateA() noexcept;
    static bool predicateB() noexcept;
private:
    HookHost& host_;
    bool enabled_{};
};
struct ArmorItem {
    bool present{};
    bool flag34{};
    bool flag35{};
    std::string_view identifier;
    bool nativeHelperAccepted{};
};
class ArmorView {
public:
    virtual ~ArmorView() = default;
    virtual ArmorItem itemAt(unsigned slot) const = 0;
};
class AllowArmor {
public:
    static constexpr std::string_view name = "AllowArmor";
    explicit AllowArmor(HookHost& host) : host_(host) {}
    ~AllowArmor() { disable(); }
    AllowArmor(const AllowArmor&) = delete;
    AllowArmor& operator=(const AllowArmor&) = delete;
    bool enable();
    void disable() noexcept;
    bool enabled() const noexcept { return enabled_; }
    static bool predicateValue(int value) noexcept;
    static bool predicatePointer(const std::uint32_t* value) noexcept;
    static unsigned selectSlot(const ArmorView* inventory);
    static unsigned selectActorSlot(const ArmorView* actorInventory);
private:
    HookHost& host_;
    bool enabled_{};
};
}
