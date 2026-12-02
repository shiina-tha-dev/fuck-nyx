//
// Created by vastrakai on 6/29/2024.
//

#include "FontHelper.hpp"


#include "Resources.hpp"

void FontHelper::load()
{
    if (ImGui::GetFont()) return; // Already loaded
    ResourceLoader::loadResources();
}

void FontHelper::pushPrefFont(bool large, bool bold, bool mForcePSans)
{
    auto font = getFont(large, bold, mForcePSans);
    if (!font) return;
    ImGui::PushFont(font);
}

ImFont* FontHelper::getFont(bool large, bool bold, bool mForcePSans)
{
    const auto key = large ? (bold ? "product_sans_bold_large" : "product_sans_large") : (bold ? "product_sans_bold" : "product_sans");
    auto it = Fonts.find(key);
    return it != Fonts.end() && it->second ? it->second : ImGui::GetFont();
}

void FontHelper::popPrefFont()
{
    ImGui::PopFont();
}
