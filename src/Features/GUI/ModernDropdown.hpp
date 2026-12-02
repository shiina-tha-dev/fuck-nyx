#pragma once
#include <imgui.h>
#include <array>
#include <atomic>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

class ClickGui;
class Module;
class Setting;
class ColorSetting;
class NumberSetting;

class NyxClickGuiRenderer {
public:
    void render(ClickGui& menu);
    void queueKey(int key);
    void resetInput();
    void invalidateLayout() noexcept { layoutInvalid.store(true); }
private:
    struct Rect { float l{}, t{}, r{}, b{}; float width() const { return r-l; } float height() const { return b-t; } };
    struct Panel { ImVec2 position{}; float scroll{}, scrollTarget{}; bool collapsed{}, initialized{}; };
    struct KeyInput { int key; std::string text; bool ctrl; };
    struct Draw;
    std::array<Panel, 5> panels{};
    std::array<float, 3> columnHeights{};
    std::unordered_map<Module*, float> expansion;
    std::unordered_map<Module*, float> activation;
    std::unordered_map<Setting*, float> settingAnimation;
    std::unordered_map<Setting*, bool> enumOpen;
    std::mutex inputMutex;
    std::vector<KeyInput> keyQueue;
    std::atomic_bool layoutInvalid{true};
    std::atomic_bool clearInput{false};
    int draggedPanel = -1;
    ImVec2 dragOffset{};
    int category = 0;
    float compactScroll{}, compactScrollTarget{}, compactAnimation{};
    int lastMode = -1;
    ImVec2 lastScreen{};
    std::string search;
    bool searchFocus = false;
    int* binding = nullptr;
    NumberSetting* slider = nullptr;
    ColorSetting* picker = nullptr;
    ImVec2 pickerPosition{};
    float hue{}, saturation{}, brightness{}, opacity{};
    int pickerDrag = 0;
    bool pickerExtended = false;
    std::string hexInput;
    bool hexFocus = false;
    void processInput(ClickGui& menu);
    void classic(ClickGui& menu, Draw& draw);
    void compact(ClickGui& menu, Draw& draw);
    void colorPicker(ClickGui& menu, Draw& draw);
    void openPicker(ColorSetting& color, ImVec2 position);
    float settingsHeight(Module& module, float row, float fraction);
    float renderSettings(ClickGui& menu, Draw& draw, Module& module, Rect bounds, float row, float fraction);
    void keyRow(Draw& draw, Rect rect, int& key, const std::string& name, float fontSize);
    static float centeredTop(Rect rect, float height) noexcept;
    static void constrainPanel(Rect& rect, ImVec2 screen, ImVec2 size) noexcept;
};
