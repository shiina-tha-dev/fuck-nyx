#pragma once
#include <Features/Modules/Module.hpp>
#include <mutex>
#include <safetyhook/mid_hook.hpp>
#include "NyxModules.hpp"

class BaseTickEvent;
class PacketInEvent;

class RecoveredHookHost final : public nyx_recovered::HookHost {
    std::array<void*, 4> installed{};
    std::array<safetyhook::MidHook, 4> contextHooks{};
public:
    bool available(nyx_recovered::HookRole) const noexcept override;
    bool armorItemHelperAvailable() const noexcept override;
    bool install(nyx_recovered::HookRole) override;
    void remove(nyx_recovered::HookRole) noexcept override;
};

class AllowOffhandModule final : public ModuleBase<AllowOffhandModule> {
    RecoveredHookHost host;
    nyx_recovered::AllowOffhand implementation{host};
public:
    AllowOffhandModule();
    void onEnable() override;
    void onDisable() override;
};

class AllowArmorModule final : public ModuleBase<AllowArmorModule> {
    RecoveredHookHost host;
    nyx_recovered::AllowArmor implementation{host};
public:
    AllowArmorModule();
    void onEnable() override;
    void onDisable() override;
};

class BdsFlyV2Module final : public ModuleBase<BdsFlyV2Module> {
    nyx_recovered::BdsFlyV2 implementation;
    std::mutex stateMutex;
public:
    BdsFlyV2Module();
    void onEnable() override;
    void onDisable() override;
    void onBaseTick(BaseTickEvent&);
    void onPacketIn(PacketInEvent&);
};
