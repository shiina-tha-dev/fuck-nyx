#pragma once
#include <Features/FeatureManager.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <Features/Events/WindowResizeEvent.hpp>
#include <Features/Events/MouseEvent.hpp>
#include <Features/Events/KeyEvent.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/GUI/ModernDropdown.hpp>

class ClickGui : public ModuleBase<ClickGui> {
public:
    enum Mode { Compact = 0, Classic = 1 };
    EnumSetting mMode{"Mode", "Choose the menu layout.", Classic, "Compact GUI", "Classic GUI"};
    BoolSetting mMenuBlur{"Menu Blur", "Blur the background behind menus.", true};
    ColorSetting mAccent{"Accent Color", "Menu accent color.", 1.f, 99.f/255.f, 202.f/255.f, 1.f};
    ColorSetting mBackground{"Menu Background Color", "The color of the Click GUI background.", 7.f/255.f, 7.f/255.f, 7.f/255.f, 1.f};
    NumberSetting mBackgroundOpacity{"Menu Background Opacity", "The opacity of the Click GUI background.", .75f, 0.f, 1.f, .01f};
    BoolSetting mRgbAccent{"RGB Accent", "Cycle the menu accent color.", false};
    EnumSetting mFont{"Font", "Choose the menu font.", 0, "Normal", "Mojangles"};
    ClickGui();
    void onEnable() override;
    void onDisable() override;
    void onWindowResizeEvent(WindowResizeEvent& event);
    void onMouseEvent(MouseEvent& event);
    void onKeyEvent(KeyEvent& event);
    void onRenderEvent(RenderEvent& event);
    void onBaseTickEvent(BaseTickEvent& event);
    std::string getSettingDisplay() override;
private:
    NyxClickGuiRenderer renderer;
    bool restoreGrab = false;
};
