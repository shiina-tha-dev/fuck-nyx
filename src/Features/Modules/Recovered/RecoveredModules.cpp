#include "RecoveredModules.hpp"
#include "RecoveredHookTargets.hpp"
#include <MinHook.h>
#include <safetyhook/easy.hpp>
#include <cstring>
#include <Windows.h>
#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/PacketInEvent.hpp>
#include <Hook/Hooks/NetworkHooks/PacketReceiveHook.hpp>
#include <SDK/SigManager.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/MinecraftSim.hpp>
#include <SDK/Minecraft/GameSession.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/Network/MinecraftPackets.hpp>
#include <SDK/Minecraft/Network/Packets/UpdateBlockPacket.hpp>

namespace {
class SolsticeV2World final : public nyx_recovered::V2World {
    BlockSource* source{};
public:
    SolsticeV2World() {
        auto* ci = ClientInstance::get();
        if (ci && ci->getLocalPlayer()) source = ci->getBlockSource();
    }
    std::uintptr_t identity() const noexcept override {
        return reinterpret_cast<std::uintptr_t>(source);
    }
    std::optional<std::string_view> blockName(nyx_recovered::BlockPos p) const override {
        if (!source) return std::nullopt;
        auto* block = source->getBlock({p.x, p.y, p.z});
        if (!block || !block->mLegacy) return std::nullopt;
        const auto name = block->mLegacy->mName;
        if (name == "air" || name == "minecraft:air") return "minecraft:air";
        if (name == "invisible_bedrock" || name == "minecraft:invisible_bedrock") return "minecraft:invisible_bedrock";
        return std::string_view{};
    }
    bool applyLocalBlockUpdate(nyx_recovered::BlockPos p, std::uint32_t runtimeId) override {
        auto* ci = ClientInstance::get();
        if (!source || !ci || !ci->getLocalPlayer() || ci->getBlockSource() != source) return false;
        if (!SigManager::MinecraftPackets_createPacket || !PacketReceiveHook::NetworkIdentifier) return false;
        auto it = PacketReceiveHook::mDetours.find(PacketID::UpdateBlock);
        if (it == PacketReceiveHook::mDetours.end() || !it->second || !it->second->mOriginalFunc) return false;
        auto* sim = ci->getMinecraftSim();
        if (!sim) return false;
        auto* session = sim->getGameSession();
        if (!session) return false;
        auto* callback = session->getEventCallback();
        if (!callback) return false;
        auto packet = MinecraftPackets::createPacket<UpdateBlockPacket>();
        if (!packet || !packet->mDispatcher || packet->mDispatcher->getPacketHandler() != reinterpret_cast<std::uintptr_t>(it->second->mFunc)) return false;
        packet->mPos = {p.x, p.y, p.z};
        packet->mLayer = UpdateBlockPacket::BlockLayer::Standard;
        packet->mUpdateFlags = BlockUpdateFlag::All;
        packet->mBlockRuntimeId = runtimeId;
        auto original = it->second->getOriginal<&PacketReceiveHook::onPacketSend>();
        original(packet->mDispatcher, PacketReceiveHook::NetworkIdentifier, callback, std::static_pointer_cast<Packet>(packet));
        return true;
    }
};

void rejectRecoveredModule(Module& module, const char* reason) {
    spdlog::warn("{}: {}", module.mName, reason);
    module.mEnabled = false;
    module.mWantedState = false;
}
}

namespace {
using nyx_recovered::HookRole;

std::uintptr_t recoveredTarget(HookRole role) noexcept {
    try {
        switch (role) {
            case HookRole::OffhandA: { static const auto p = recovered_targets::OffhandA(); return p; }
            case HookRole::OffhandB: { static const auto p = recovered_targets::OffhandB(); return p; }
            case HookRole::ArmorValue: { static const auto p = recovered_targets::ArmorValue(); return p; }
            case HookRole::ArmorPointer: { static const auto p = recovered_targets::ArmorPointer(); return p; }
            case HookRole::ArmorSlotA: { static const auto p = recovered_targets::ArmorSlotA(); return p; }
            case HookRole::ArmorSlotB: { static const auto p = recovered_targets::ArmorSlotB(); return p; }
            case HookRole::ArmorSlotC: { static const auto p = recovered_targets::ArmorSlotC(); return p; }
            case HookRole::ArmorActorSlot: { static const auto p = recovered_targets::ArmorActorSlot(); return p; }
        }
    } catch (...) {}
    return 0;
}

std::uintptr_t armorHelperTarget() noexcept {
    try { static const auto p = recovered_targets::ArmorItemHelper(); return p; }
    catch (...) { return 0; }
}

const char* recoveredRoleName(HookRole role) noexcept {
    switch (role) {
        case HookRole::OffhandA: return "OffhandA";
        case HookRole::OffhandB: return "OffhandB";
        case HookRole::ArmorValue: return "ArmorValue";
        case HookRole::ArmorPointer: return "ArmorPointer";
        case HookRole::ArmorSlotA: return "ArmorSlotA";
        case HookRole::ArmorSlotB: return "ArmorSlotB";
        case HookRole::ArmorSlotC: return "ArmorSlotC";
        case HookRole::ArmorActorSlot: return "ArmorActorSlot";
    }
    return "Unknown";
}

int recoveredMemoryException(unsigned long code) noexcept {
    return code == EXCEPTION_ACCESS_VIOLATION || code == EXCEPTION_IN_PAGE_ERROR
        ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;
}

template<typename T>
T recoveredRead(std::uintptr_t address) noexcept {
    return *reinterpret_cast<const T*>(address);
}

bool armorValueDetour(void*, void*, int, void*, int value) noexcept {
    return nyx_recovered::AllowArmor::predicateValue(value);
}

bool armorPointerDetour(void*, void*, void*, const std::uint32_t* value) noexcept {
    __try {
        return nyx_recovered::AllowArmor::predicatePointer(value);
    } __except(recoveredMemoryException(GetExceptionCode())) {
        return false;
    }
}

nyx_recovered::ArmorItem readRecoveredArmorItem(std::uintptr_t container, unsigned slot, std::uintptr_t helper) {
    if (!container || !helper || slot >= 4) return {};
    __try {
        const auto table = recoveredRead<std::uintptr_t>(container);
        if (!table) return {};
        const auto getItem = recoveredRead<std::uintptr_t>(table + 7 * sizeof(std::uintptr_t));
        if (!getItem) return {};
        using GetItem = const void* (*)(void*, int);
        const auto stack = reinterpret_cast<std::uintptr_t>(reinterpret_cast<GetItem>(getItem)(reinterpret_cast<void*>(container), static_cast<int>(slot)));
        if (!stack) return {};
        const bool flag34 = recoveredRead<std::uint8_t>(stack + 0x22) != 0;
        const bool flag35 = recoveredRead<std::uint8_t>(stack + 0x23) != 0;
        if (!flag34 || !flag35) return {true, flag34, flag35, {}, false};
        const auto itemRef = recoveredRead<std::uintptr_t>(stack + 0x08);
        if (!itemRef) return {};
        const auto item = recoveredRead<std::uintptr_t>(itemRef);
        if (!item) return {};
        const auto name = item + 0x128;
        constexpr std::string_view elytra = "minecraft:elytra";
        const auto length = recoveredRead<std::size_t>(name + 0x10);
        const auto capacity = recoveredRead<std::size_t>(name + 0x18);
        if (length != elytra.size() || capacity < length) return {};
        const auto data = capacity > 15 ? recoveredRead<std::uintptr_t>(name) : name;
        if (!data || std::memcmp(reinterpret_cast<const void*>(data), elytra.data(), elytra.size()) != 0) return {};
        using ItemHelper = bool (*)(const void*);
        const bool accepted = reinterpret_cast<ItemHelper>(helper)(reinterpret_cast<const void*>(stack));
        return {true, flag34, flag35, elytra, accepted};
    } __except(recoveredMemoryException(GetExceptionCode())) {
        return {};
    }
}

std::uintptr_t recoveredActorArmor(std::uintptr_t actor) noexcept {
    if (!actor) return 0;
    __try {
        const auto registry = recoveredRead<std::uintptr_t>(actor + 0x10);
        if (!registry) return 0;
        const auto buckets = recoveredRead<std::uintptr_t>(registry + 0x48);
        const auto bucketsEnd = recoveredRead<std::uintptr_t>(registry + 0x50);
        const auto entries = recoveredRead<std::uintptr_t>(registry + 0x68);
        const auto entriesEnd = recoveredRead<std::uintptr_t>(registry + 0x70);
        if (!buckets || bucketsEnd <= buckets || !entries || entriesEnd <= entries) return 0;
        constexpr std::uint32_t hash = 0xB06141A9u;
        const auto bucketCount = (bucketsEnd - buckets) / sizeof(std::uintptr_t);
        if (!bucketCount || (bucketCount & (bucketCount - 1))) return 0;
        const auto entryCount = (entriesEnd - entries) / 0x20;
        auto index = recoveredRead<std::size_t>(buckets + (hash & (bucketCount - 1)) * sizeof(std::uintptr_t));
        std::uintptr_t storage = 0;
        for (std::size_t i = 0; i < entryCount && i < 4096 && index < entryCount; ++i) {
            const auto entry = entries + index * 0x20;
            if (recoveredRead<std::uint32_t>(entry + 0x08) == hash) {
                storage = recoveredRead<std::uintptr_t>(entry + 0x10);
                break;
            }
            index = recoveredRead<std::size_t>(entry);
        }
        if (!storage) return 0;
        const auto entity = recoveredRead<std::uint32_t>(actor + 0x18);
        const auto entityIndex = entity & 0x3FFFFu;
        const auto sparseBegin = recoveredRead<std::uintptr_t>(storage + 0x08);
        const auto sparseEnd = recoveredRead<std::uintptr_t>(storage + 0x10);
        if (!sparseBegin || sparseEnd <= sparseBegin) return 0;
        const auto sparsePageIndex = entityIndex >> 11;
        if (sparsePageIndex >= (sparseEnd - sparseBegin) / sizeof(std::uintptr_t)) return 0;
        const auto sparsePage = recoveredRead<std::uintptr_t>(sparseBegin + sparsePageIndex * sizeof(std::uintptr_t));
        if (!sparsePage) return 0;
        const auto packed = recoveredRead<std::uint32_t>(sparsePage + (entityIndex & 0x7FFu) * sizeof(std::uint32_t));
        if (((entity & 0xFFFC0000u) ^ packed) >= 0x3FFFFu) return 0;
        const auto payload = recoveredRead<std::uintptr_t>(storage + 0x50);
        if (!payload) return 0;
        const auto packedIndex = packed & 0x3FFFFu;
        const auto payloadPage = recoveredRead<std::uintptr_t>(payload + (packedIndex >> 7) * sizeof(std::uintptr_t));
        if (!payloadPage) return 0;
        return recoveredRead<std::uintptr_t>(payloadPage + (packedIndex & 0x7Fu) * 0x10 + 0x08);
    } __except(recoveredMemoryException(GetExceptionCode())) {
        return 0;
    }
}

class RecoveredArmorView final : public nyx_recovered::ArmorView {
    std::uintptr_t container;
    std::uintptr_t helper;
public:
    RecoveredArmorView(std::uintptr_t container, std::uintptr_t helper) : container(container), helper(helper) {}
    nyx_recovered::ArmorItem itemAt(unsigned slot) const override {
        return readRecoveredArmorItem(container, slot, helper);
    }
};

void armorSlotContext(safetyhook::Context& ctx) noexcept {
    try {
        const RecoveredArmorView view(ctx.rcx, armorHelperTarget());
        ctx.rdx = nyx_recovered::AllowArmor::selectSlot(&view);
    } catch (...) {}
}

void armorActorContext(safetyhook::Context& ctx) noexcept {
    try {
        const RecoveredArmorView view(recoveredActorArmor(ctx.rcx), armorHelperTarget());
        ctx.rdx = nyx_recovered::AllowArmor::selectActorSlot(&view);
    } catch (...) {}
}
}

bool RecoveredHookHost::available(nyx_recovered::HookRole role) const noexcept {
    return recoveredTarget(role) != 0;
}

bool RecoveredHookHost::armorItemHelperAvailable() const noexcept {
    return armorHelperTarget() != 0;
}

bool RecoveredHookHost::install(nyx_recovered::HookRole role) {
    const auto address = recoveredTarget(role);
    if (!address) return false;
    const auto index = static_cast<std::size_t>(role);
    auto* target = reinterpret_cast<void*>(address);
    if (index >= installed.size()) {
        const auto contextIndex = index - installed.size();
        if (contextIndex >= contextHooks.size()) return false;
        auto& hook = contextHooks[contextIndex];
        if (hook) return true;
        try {
            hook = safetyhook::create_mid(target, role == HookRole::ArmorActorSlot ? &armorActorContext : &armorSlotContext);
            if (hook) return true;
        } catch (...) {}
        spdlog::warn("{}: SafetyHook mid-hook creation failed", recoveredRoleName(role));
        return false;
    }
    if (installed[index]) return true;
    void* callback = nullptr;
    switch (role) {
        case HookRole::OffhandA: callback = reinterpret_cast<void*>(&nyx_recovered::AllowOffhand::predicateA); break;
        case HookRole::OffhandB: callback = reinterpret_cast<void*>(&nyx_recovered::AllowOffhand::predicateB); break;
        case HookRole::ArmorValue: callback = reinterpret_cast<void*>(&armorValueDetour); break;
        case HookRole::ArmorPointer: callback = reinterpret_cast<void*>(&armorPointerDetour); break;
        default: return false;
    }
    const auto created = MH_CreateHook(target, callback, nullptr);
    if (created != MH_OK) {
        spdlog::warn("{}: MinHook creation failed ({})", recoveredRoleName(role), static_cast<int>(created));
        return false;
    }
    const auto enabled = MH_EnableHook(target);
    if (enabled != MH_OK) {
        MH_RemoveHook(target);
        spdlog::warn("{}: MinHook enable failed ({})", recoveredRoleName(role), static_cast<int>(enabled));
        return false;
    }
    installed[index] = target;
    return true;
}

void RecoveredHookHost::remove(nyx_recovered::HookRole role) noexcept {
    const auto index = static_cast<std::size_t>(role);
    if (index >= installed.size()) {
        const auto contextIndex = index - installed.size();
        if (contextIndex < contextHooks.size()) contextHooks[contextIndex].reset();
        return;
    }
    auto* target = installed[index];
    if (!target) return;
    MH_DisableHook(target);
    if (MH_RemoveHook(target) == MH_OK) installed[index] = nullptr;
}

AllowOffhandModule::AllowOffhandModule() : ModuleBase("AllowOffhand", "Allows offhand items when native validation hooks are available.", ModuleCategory::Player, 0, false, {{Lowercase,"allowoffhand"},{LowercaseSpaced,"allow offhand"},{Normal,"AllowOffhand"},{NormalSpaced,"Allow Offhand"}}) {}
void AllowOffhandModule::onEnable() {
    if (!implementation.enable()) rejectRecoveredModule(*this, "Offhand signature or hook installation failed");
}
void AllowOffhandModule::onDisable() { implementation.disable(); }

AllowArmorModule::AllowArmorModule() : ModuleBase("AllowArmor", "Uses recovered armor selection rules when native hooks are available.", ModuleCategory::Player, 0, false, {{Lowercase,"allowarmor"},{LowercaseSpaced,"allow armor"},{Normal,"AllowArmor"},{NormalSpaced,"Allow Armor"}}) {}
void AllowArmorModule::onEnable() {
    if (!host.armorItemHelperAvailable()) {
        rejectRecoveredModule(*this, "ArmorItemHelper signature did not match this Minecraft build");
        return;
    }
    for (auto role : {HookRole::ArmorValue, HookRole::ArmorPointer, HookRole::ArmorSlotA, HookRole::ArmorSlotB, HookRole::ArmorSlotC, HookRole::ArmorActorSlot}) {
        if (!host.available(role)) {
            spdlog::warn("AllowArmor: {} signature did not match this Minecraft build", recoveredRoleName(role));
            rejectRecoveredModule(*this, "Armor hook target unavailable");
            return;
        }
    }
    if (!implementation.enable()) {
        rejectRecoveredModule(*this, "Armor hook installation failed; installed hooks rolled back");
        return;
    }
    spdlog::info("AllowArmor: six native hooks installed");
}
void AllowArmorModule::onDisable() { implementation.disable(); }

BdsFlyV2Module::BdsFlyV2Module() : ModuleBase("BdsFlyV2", "Recovered V2 local block update movement mode.", ModuleCategory::Movement, 0, false, {{Lowercase,"bdsflyv2"},{LowercaseSpaced,"bds fly v2"},{Normal,"BdsFlyV2"},{NormalSpaced,"Bds Fly V2"}}) {}

void BdsFlyV2Module::onEnable() {
    auto it = PacketReceiveHook::mDetours.find(PacketID::UpdateBlock);
    if (!SigManager::MinecraftPackets_createPacket || it == PacketReceiveHook::mDetours.end() || !it->second || !it->second->mOriginalFunc) {
        rejectRecoveredModule(*this, "Local block packet handler unavailable");
        return;
    }
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &BdsFlyV2Module::onBaseTick>(this);
    gFeatureManager->mDispatcher->listen<PacketInEvent, &BdsFlyV2Module::onPacketIn>(this);
}

void BdsFlyV2Module::onDisable() {
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &BdsFlyV2Module::onBaseTick>(this);
    gFeatureManager->mDispatcher->deafen<PacketInEvent, &BdsFlyV2Module::onPacketIn>(this);
    std::lock_guard lock(stateMutex);
    SolsticeV2World world;
    implementation.onDisable(&world);
    if (!implementation.tracked().empty()) spdlog::warn("BdsFlyV2: {} local blocks could not be restored", implementation.tracked().size());
}

void BdsFlyV2Module::onBaseTick(BaseTickEvent& event) {
    std::lock_guard lock(stateMutex);
    SolsticeV2World world;
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player || event.mActor != player || !world.identity()) {
        implementation.tick(nullptr, std::nullopt, nullptr, nullptr);
        return;
    }
    auto* input = player->getMoveInputComponent();
    auto* state = player->getStateVectorComponent();
    if (!input || !state || !PacketReceiveHook::NetworkIdentifier) return;
    using Flag = MoveInputState::Flag;
    auto& flags = input->mInputState.FlagValues;
    std::uint8_t bytes[3]{};
    if (flags.test(static_cast<size_t>(Flag::SneakDown))) bytes[0] |= 1;
    if (flags.test(static_cast<size_t>(Flag::WantDownSlow))) bytes[0] |= 4;
    if (flags.test(static_cast<size_t>(Flag::SneakInputCurrentlyDown))) bytes[2] |= 0x20;
    const auto& pos = state->mPos;
    implementation.tick(&world, nyx_recovered::Position{pos.x, pos.y, pos.z}, bytes, nullptr);
    flags.set(static_cast<size_t>(Flag::SneakDown), (bytes[0] & 1) != 0);
    flags.set(static_cast<size_t>(Flag::WantDownSlow), (bytes[0] & 4) != 0);
    flags.set(static_cast<size_t>(Flag::SneakInputCurrentlyDown), (bytes[2] & 0x20) != 0);
}

void BdsFlyV2Module::onPacketIn(PacketInEvent& event) {
    if (!event.mPacket) return;
    const auto id = event.mPacket->getId();
    std::lock_guard lock(stateMutex);
    if (id == PacketID::UpdateBlock) {
        auto packet = event.getPacket<UpdateBlockPacket>();
        const auto& p = packet->mPos;
        implementation.onBlockUpdate({p.x, p.y, p.z}, static_cast<std::uint32_t>(packet->mLayer));
    } else if (id == PacketID::ChangeDimension || id == PacketID::Disconnect || id == PacketID::StartGame) {
        implementation.onWorldReset(nullptr);
    }
}
