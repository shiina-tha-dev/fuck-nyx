#include "ClickGui.hpp"
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Hook/Hooks/ClientInstanceHooks/GrabMouseHook.hpp>

ClickGui::ClickGui() : ModuleBase("ClickGui", "Customize the client menu.", ModuleCategory::Visual, VK_TAB, false) {
    addSettings(&mMode, &mMenuBlur, &mAccent, &mBackground, &mBackgroundOpacity, &mRgbAccent, &mFont);
    mBackground.mIsVisible = [this] { return mMode.mValue == Compact; };
    mBackgroundOpacity.mIsVisible = [this] { return mMode.mValue == Compact; };
    mRgbAccent.mIsVisible = [this] { return mMode.mValue == Classic; };
    mFont.mIsVisible = [this] { return mMode.mValue == Classic; };
    mNames = {{Lowercase,"clickgui"},{LowercaseSpaced,"click gui"},{Normal,"ClickGui"},{NormalSpaced,"Click GUI"}};
    gFeatureManager->mDispatcher->listen<RenderEvent, &ClickGui::onRenderEvent, nes::event_priority::LAST>(this);
    gFeatureManager->mDispatcher->listen<WindowResizeEvent, &ClickGui::onWindowResizeEvent>(this);
}

void ClickGui::onEnable() {
    auto* ci = ClientInstance::get();
    if (!ci) { mEnabled = mWantedState = false; return; }
    restoreGrab = !ci->getMouseGrabbed();
    renderer.resetInput();
    GrabMouseHook::ShitNow = true;
    ci->setDisableInput(true);
    if (restoreGrab) ci->releaseMouse();
    gFeatureManager->mDispatcher->listen<MouseEvent, &ClickGui::onMouseEvent>(this);
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &ClickGui::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->listen<KeyEvent, &ClickGui::onKeyEvent, nes::event_priority::FIRST>(this);
}

void ClickGui::onDisable() {
    gFeatureManager->mDispatcher->deafen<MouseEvent, &ClickGui::onMouseEvent>(this);
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &ClickGui::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->deafen<KeyEvent, &ClickGui::onKeyEvent>(this);
    renderer.resetInput();
    GrabMouseHook::ShitNow = false;
    if (auto* ci = ClientInstance::get()) {
        ci->setDisableInput(false);
        if (restoreGrab) ci->grabMouse();
    }
    restoreGrab = false;
}

void ClickGui::onWindowResizeEvent(WindowResizeEvent&) { renderer.invalidateLayout(); }
void ClickGui::onMouseEvent(MouseEvent& event) { event.mCancelled = true; }
void ClickGui::onKeyEvent(KeyEvent& event) {
    if (event.mPressed) renderer.queueKey(event.mKey);
    event.mCancelled = true;
}
void ClickGui::onBaseTickEvent(BaseTickEvent&) {
    if (auto* ci = ClientInstance::get()) {
        ci->setDisableInput(true);
        if (restoreGrab && !ci->getMouseGrabbed()) ci->releaseMouse();
    }
}
void ClickGui::onRenderEvent(RenderEvent&) {
    if (ImGui::GetCurrentContext()) renderer.render(*this);
}
std::string ClickGui::getSettingDisplay() {
    return mMode.mValue == Compact ? "Compact" : "Classic";
}
