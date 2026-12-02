//
// Created by vastrakai on 6/28/2024.
//

#include <build_info.h>
#include <Features/Modules/ModuleManager.hpp>
#include <Utils/OAuthUtils.hpp>
#include <Features/Events/ClientTickEvent.hpp>

#include "Visual/ClickGui.hpp"
#include "Visual/Watermark.hpp"
#include "Recovered/RecoveredModules.hpp"

void ModuleManager::init()
{
    mModules.emplace_back(std::make_shared<ClickGui>());
    mModules.emplace_back(std::make_shared<Watermark>());
    mModules.emplace_back(std::make_shared<AllowArmorModule>());
    mModules.emplace_back(std::make_shared<AllowOffhandModule>());
    mModules.emplace_back(std::make_shared<BdsFlyV2Module>());

    for (auto& module : mModules)
	{
		try
		{
			module->onInit();
		}
		catch (const std::exception& e)
		{
			spdlog::error("Failed to initialize module {}: {}", module->mName, e.what());
		}
		catch (const nlohmann::json::exception& e)

		{
			spdlog::error("Failed to initialize module {}: {}", module->mName, e.what());
		}
		catch (...)
		{
			spdlog::error("Failed to initialize module {}: unknown", module->mName);
		}
	}
}

void ModuleManager::shutdown()
{
	for (auto& module : mModules)
	{
		if (module->mEnabled)
		{
			module->mEnabled = false;
			module->onDisable();
		}
	}

	mModules.clear();
}

void ModuleManager::registerModule(const std::shared_ptr<Module>& module)
{
	mModules.push_back(module);
}

std::vector<std::shared_ptr<Module>>& ModuleManager::getModules()
{
	return mModules;
}

Module* ModuleManager::getModule(const std::string& name) const
{
	for (const auto& module : mModules)
	{
		if (StringUtils::equalsIgnoreCase(module->mName, name))
		{
			return module.get();
		}
	}
	return nullptr;
}

void ModuleManager::removeModule(const std::string& name)
{
	for (auto it = mModules.begin(); it != mModules.end(); ++it)
	{
		if (StringUtils::equalsIgnoreCase((*it)->mName, name))
		{
			mModules.erase(it);
			return;
		}
	}
}

std::vector<std::shared_ptr<Module>>& ModuleManager::getModulesInCategory(int catId)
{
	static std::unordered_map<int, std::vector<std::shared_ptr<Module>>> categoryMap = {};
	if (categoryMap.contains(catId))
	{
		return categoryMap[catId];
	}

	// Cache category
	std::vector<std::shared_ptr<Module>> modules;
	for (const auto& module : mModules)
	{
		if (static_cast<int>(module->mCategory) == catId)
		{
			modules.push_back(module);
		}
	}

	categoryMap[catId] = modules;
	return categoryMap[catId];
}

std::unordered_map<std::string, std::shared_ptr<Module>> ModuleManager::getModuleCategoryMap()
{
	static std::unordered_map<std::string, std::shared_ptr<Module>> map;

	if (!map.empty())
	{
		return map;
	}

	for (const auto& module : mModules)
	{
		map[module->getCategory()] = module;
	}

	return map;
}

void ModuleManager::onClientTick()
{
	for (auto& module : mModules)
	{
		try
		{
			if (module->mWantedState != module->mEnabled)
			{
				module->mEnabled = module->mWantedState;
				spdlog::trace("onClientTick: calling {} on module {}", module->mEnabled ? "onEnable" : "onDisable", module->mName);
				if (module->mEnabled)
				{
					module->onEnable();
				}
				else
				{
					module->onDisable();
				}
			}
		}
		catch (const std::exception& e)
		{
			spdlog::error("Failed to enable/disable module {}: {}", module->mName, e.what());
		}
		catch (const nlohmann::json::exception& e)
		{
			spdlog::error("Failed to enable/disable module {}: {}", module->mName, e.what());
		}
		catch (...)
		{
			spdlog::error("Failed to enable/disable module {}: unknown", module->mName);
		}
	}

	auto holder = nes::make_holder<ClientTickEvent>();
	gFeatureManager->mDispatcher->trigger(holder);
}

nlohmann::json ModuleManager::serialize() const
{
	nlohmann::json j;
	j["client"] = "fuck nyx";
	j["version"] = SOLSTICE_VERSION;
	j["modules"] = nlohmann::json::array();

	for (const auto& module : mModules)
	{
		j["modules"].push_back(module->serialize());
	}

	return j;
}

nlohmann::json ModuleManager::serializeModule(Module* module)
{
	// same as above but only for the specified module
	nlohmann::json j;
	j["client"] = "fuck nyx";
	j["version"] = SOLSTICE_VERSION;
	j["modules"] = nlohmann::json::array();

	j["modules"].push_back(module->serialize());

	return j;
}

void ModuleManager::deserialize(const nlohmann::json& j, bool showMessages)
{
	// Get the version of the config
	const std::string version = j["version"];
	std::string currentVersion = SOLSTICE_VERSION;

	if (version != currentVersion)
	{
		spdlog::warn("Config version mismatch. Expected: {}, Got: {}", currentVersion, version);
		ChatUtils::displayClientMessage("§eWarning: The specified config is from a different version of fuck nyx. §cSome settings may not be loaded§e.");
	}

	int modulesLoaded = 0;
	int settingsLoaded = 0;
	// Get names of all modules in the moduleManager
	std::vector<std::string> moduleNames;
	for (const auto& module : mModules)
	{
		moduleNames.push_back(module->mName);
	}
	for (const auto& module : j["modules"])
	{
		const std::string name = module["name"];
		std::erase(moduleNames, name);
		const bool enabled = module["enabled"];
		const int keybind = module["key"];
		//const bool hideInArraylist = module["hideInArraylist"];

		auto* mod = getModule(name);
		if (mod)
		{
			mod->mWantedState = enabled;
			mod->mKey = keybind;
			//mod->mHideInArraylist = hideInArraylist;
			// Get the settings for the module
			std::vector<std::string> settingNames;
			for (const auto& setting : mod->mSettings)
			{
				settingNames.push_back(setting->mName);
			}
			if (module.contains("settings"))
			{
				for (const auto& setting : module["settings"].items())
				{
					try
					{
						const auto& settingValue = setting.value();
						const std::string settingName = settingValue["name"];
						std::erase(settingNames, settingName);

						auto* set = mod->getSetting(settingName);
						if (set)
						{
							if (set->mType == SettingType::Bool)
							{
								auto* boolSetting = static_cast<BoolSetting*>(set);
								boolSetting->mValue = settingValue["boolValue"];

								if (settingValue.contains("key"))
								{
									boolSetting->mKey = settingValue["key"];
								}
								else
								{
									boolSetting->mKey = -1;
								}
							}
							else if (set->mType == SettingType::Number)
							{
								auto* numberSetting = static_cast<NumberSetting*>(set);
								numberSetting->mValue = settingValue["numberValue"];
							}
							else if (set->mType == SettingType::Enum)
							{
								const auto* options = set->enumOptions();
								const int index = settingValue["enumValue"].get<int>();
								if (options && index >= 0 && index < static_cast<int>(options->size()))
									set->setEnumIndex(index);
								else
								{
									spdlog::warn("Invalid enum value for setting {} in module {}", settingName, name);
									if (showMessages) ChatUtils::displayClientMessage("§cInvalid enum value for setting §6" + settingName + "§c in module §6" + name + "§c.");
								}
							}
							else if (set->mType == SettingType::Color)
							{
								auto* colorSetting = static_cast<ColorSetting*>(set);
								// Get the  settingValue["colorValue"] as a float[4]
								for (int i = 0; i < 4; i++)
								{
									colorSetting->mValue[i] = settingValue["colorValue"][i];
								}
							}

							settingsLoaded++;
						}
						else
						{
							spdlog::warn("Setting {} not found for module {}", settingName, name);
							if (showMessages) ChatUtils::displayClientMessage("§cSetting §6" + settingName + "§c not found for module §6" + name + "§c.");
						}
					}
					catch (const std::exception& e)
					{
						spdlog::warn("Failed to load setting {} for module {}: {}", setting.key(), name, e.what());
						if (showMessages) ChatUtils::displayClientMessage("§cFailed to load setting §6" + setting.key() + "§c for module §6" + name + "§c.");
					}
				}

				modulesLoaded++;
			}

			// If there are any settings left, log it
			for (const auto& settingName : settingNames)
			{
				spdlog::warn("Setting {} not found for module {}, default value will be used", settingName, name);
				if (showMessages) ChatUtils::displayClientMessage("§cSetting §6" + settingName + "§c not found for module §6" + name + "§c, default value will be used.");
			}
		}
		else
		{
			spdlog::warn("Module {} not found", name);
			if (showMessages) ChatUtils::displayClientMessage("§cModule §6" + name + "§c not found.");
		}
	}

	// If there are any modules left, log it
	for (const auto& moduleName : moduleNames)
	{
		spdlog::warn("Module {} not found in config, using default settings", moduleName);
		if (showMessages) ChatUtils::displayClientMessage("§cModule §6" + moduleName + "§c not found in config, using default settings.");
	}

	spdlog::info("Loaded {} modules and {} settings from config", modulesLoaded, settingsLoaded);
}