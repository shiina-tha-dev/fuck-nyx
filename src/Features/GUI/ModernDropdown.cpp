#include "ModernDropdown.hpp"
#include <map>
#include <Features/Modules/Visual/ClickGui.hpp>
#include <Utils/FontHelper.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/ImRenderUtils.hpp>
#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdio>
#include <Windows.h>

namespace {
float nyxUnit(float x) { return std::clamp(x, 0.f, 1.f); }
float nyxLerp(float a, float b, float f) { return std::lerp(a, b, nyxUnit(f)); }
float nyxAnimate(float a, bool enabled, float f) {
    float v = nyxLerp(a, enabled ? 1.f : 0.f, f);
    return v > .995f ? 1.f : v < .005f ? 0.f : v;
}
ImVec4 nyxGray(float v, float a = 1.f) { return {v,v,v,a}; }
ImVec4 nyxTint(ImVec4 c, float a) { c.w *= nyxUnit(a); return c; }
ImVec4 nyxMix(ImVec4 a, ImVec4 b, float t) {
    return {nyxLerp(a.x,b.x,t),nyxLerp(a.y,b.y,t),nyxLerp(a.z,b.z,t),nyxLerp(a.w,b.w,t)};
}
std::string nyxLower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::string nyxKeyName(int key) {
    if (key <= 0) return "None";
    auto name = Keyboard::getKey(key);
    if (name.empty() || nyxLower(name) == "unknown") return std::to_string(key);
    return name;
}
std::string nyxNumber(float number) {
    char text[48]{};
    std::snprintf(text, sizeof(text), "%.3f", static_cast<double>(number));
    std::string result = text;
    while (!result.empty() && result.back() == '0') result.pop_back();
    if (!result.empty() && result.back() == '.') result.pop_back();
    return result;
}
std::string nyxHex(const ColorSetting& c) {
    char out[12]{};
    std::snprintf(out, sizeof(out), "%02X%02X%02X%02X", static_cast<unsigned>(std::lround(nyxUnit(c.mValue[0])*255.f)),static_cast<unsigned>(std::lround(nyxUnit(c.mValue[1])*255.f)),static_cast<unsigned>(std::lround(nyxUnit(c.mValue[2])*255.f)),static_cast<unsigned>(std::lround(nyxUnit(c.mValue[3])*255.f)));
    return out;
}
}

struct NyxClickGuiRenderer::Draw {
    ImDrawList* list;
    ImFont* normal;
    ImFont* bold;
    ImVec2 screen;
    ImVec2 mouse;
    ImVec2 center{};
    float scale = 1.f;
    float unit = 1.f;
    float frames = 1.f;
    float alpha = 1.f;
    bool interactive = false;
    bool consumed = false;
    bool modal = false;
    ImVec4 accent{1,1,1,1};
    std::vector<Rect> clips;
    ImVec2 transform(float x,float y) const { return {center.x+(x-center.x)*scale,center.y+(y-center.y)*scale}; }
    ImU32 color(ImVec4 c) const { return ImGui::ColorConvertFloat4ToU32(nyxTint(c,alpha)); }
    bool inside(Rect r) const {
        if (mouse.x < r.l || mouse.x >= r.r || mouse.y < r.t || mouse.y >= r.b) return false;
        for (auto c : clips) if (mouse.x < c.l || mouse.x >= c.r || mouse.y < c.t || mouse.y >= c.b) return false;
        return true;
    }
    bool hover(Rect r) const { return interactive && !modal && inside(r); }
    bool click(Rect r, int button = 0) {
        if (!consumed && hover(r) && ImGui::IsMouseClicked(button)) { consumed = true; return true; }
        return false;
    }
    void fill(Rect r, ImVec4 c, float radius = 0.f) {
        if (r.width() > 0 && r.height() > 0) list->AddRectFilled(transform(r.l,r.t),transform(r.r,r.b),color(c),radius*scale);
    }
    void outline(Rect r, ImVec4 c, float radius = 0.f, float thickness = 1.f) {
        if (r.width() > 0 && r.height() > 0) list->AddRect(transform(r.l,r.t),transform(r.r,r.b),color(c),radius*scale,0,thickness*scale);
    }
    void line(float x,float y,float xx,float yy,ImVec4 c,float thickness=1.f) {
        list->AddLine(transform(x,y),transform(xx,yy),color(c),thickness*scale);
    }
    void circle(float x,float y,float radius,ImVec4 c) { list->AddCircleFilled(transform(x,y),radius*scale,color(c)); }
    void ring(float x,float y,float radius,ImVec4 c,float thickness=1.f) { list->AddCircle(transform(x,y),radius*scale,color(c),0,thickness*scale); }
    void gradient(Rect r, ImVec4 a, ImVec4 b, ImVec4 c, ImVec4 d) { list->AddRectFilledMultiColor(transform(r.l,r.t),transform(r.r,r.b),color(a),color(b),color(c),color(d)); }
    void push(Rect r) { clips.push_back(r); list->PushClipRect(transform(r.l,r.t),transform(r.r,r.b),true); }
    void pop() { list->PopClipRect(); clips.pop_back(); }
    void text(Rect r,const std::string& s,float size,ImVec4 c,int align=0,bool strong=false) {
        if (s.empty() || r.width() <= 0 || r.height() <= 0 || size <= 0) return;
        auto* font = strong ? bold : normal;
        const float realSize = size*scale;
        ImVec2 dims=font->CalcTextSizeA(realSize,FLT_MAX,0.f,s.c_str());
        auto pos=transform(r.l,NyxClickGuiRenderer::centeredTop(r,dims.y/scale));
        if (align==1) pos.x += (r.width()*scale-dims.x)*.5f;
        else if (align==2) pos.x += r.width()*scale-dims.x;
        const auto a=transform(r.l,r.t), b=transform(r.r,r.b);
        ImVec4 clip(a.x,a.y,b.x,b.y);
        list->AddText(font,realSize,pos,color(c),s.c_str(),nullptr,0.f,&clip);
    }
};

float NyxClickGuiRenderer::centeredTop(Rect r,float height) noexcept { return (r.b-r.t)*.5f+r.t-height*.5f; }
void NyxClickGuiRenderer::constrainPanel(Rect& r,ImVec2 screen,ImVec2 size) noexcept {
    const float height=r.b-r.t;
    r.l=std::clamp(r.l,0.f,std::max(0.f,screen.x-size.x));
    r.t=std::clamp(r.t,0.f,std::max(0.f,screen.y-size.y));
    r.r=r.l+size.x; r.b=r.t+height;
}

void NyxClickGuiRenderer::queueKey(int key) {
    KeyInput event{key,{},false};
    BYTE state[256]{};
    if (GetKeyboardState(state)) {
        event.ctrl = (state[VK_CONTROL] & 0x80) != 0;
        WCHAR chars[8]{};
        auto layout=GetKeyboardLayout(0);
        const int count=ToUnicodeEx(static_cast<UINT>(key),MapVirtualKeyExW(static_cast<UINT>(key),MAPVK_VK_TO_VSC,layout),state,chars,8,4,layout);
        if (count>0) {
            char utf8[32]{};
            const int n=WideCharToMultiByte(CP_UTF8,0,chars,count,utf8,sizeof(utf8),nullptr,nullptr);
            if (n>0) event.text.assign(utf8,n);
        }
    }
    std::scoped_lock lock(inputMutex);
    if (keyQueue.size()<256) keyQueue.push_back(std::move(event));
}
void NyxClickGuiRenderer::resetInput() {
    std::scoped_lock lock(inputMutex);
    keyQueue.clear(); clearInput.store(true);
}
void NyxClickGuiRenderer::processInput(ClickGui& menu) {
    if (clearInput.exchange(false)) {
        binding=nullptr; slider=nullptr; picker=nullptr; pickerDrag=0; hexFocus=false; searchFocus=false; draggedPanel=-1;
    }
    std::vector<KeyInput> keys;
    { std::scoped_lock lock(inputMutex); keys.swap(keyQueue); }
    if (!menu.mEnabled) return;
    for (const auto& input : keys) {
        const int key=input.key;
        if (binding) {
            if (key!=VK_ESCAPE) *binding=key;
            else if (binding!=&menu.mKey) *binding=0;
            binding=nullptr; continue;
        }
        if (picker && hexFocus) {
            if (key==VK_ESCAPE) { hexFocus=false; hexInput=nyxHex(*picker); continue; }
            if (key==VK_BACK && !hexInput.empty()) hexInput.pop_back();
            else if (key==VK_RETURN) {
                if (hexInput.size()==6 || hexInput.size()==8) {
                    auto val=std::stoul(hexInput,nullptr,16);
                    if (hexInput.size()==6) val=(val<<8)|static_cast<unsigned>(std::lround(opacity*255.f));
                    picker->setValue(((val>>24)&255)/255.f,((val>>16)&255)/255.f,((val>>8)&255)/255.f,(val&255)/255.f);
                    ImGui::ColorConvertRGBtoHSV(picker->mValue[0],picker->mValue[1],picker->mValue[2],hue,saturation,brightness);
                    opacity=picker->mValue[3]; hexInput=nyxHex(*picker);
                }
                hexFocus=false;
            } else for (char ch : input.text) if (std::isxdigit(static_cast<unsigned char>(ch)) && hexInput.size()<8) hexInput+=static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            continue;
        }
        if (key==VK_ESCAPE && picker) { picker=nullptr; pickerDrag=0; continue; }
        if (searchFocus) {
            if (key==VK_ESCAPE || key==VK_RETURN) searchFocus=false;
            else if (key==VK_BACK && !search.empty()) { do { const auto c=static_cast<unsigned char>(search.back()); search.pop_back(); if ((c&0xC0)!=0x80) break; } while (!search.empty()); }
            else if (input.ctrl && key=='A') search.clear();
            else if (search.size()<128) for (char ch : input.text) if (static_cast<unsigned char>(ch)>=32 && ch!=127) search+=ch;
            compactScrollTarget=0.f; continue;
        }
        if (key==VK_ESCAPE || key==menu.mKey) menu.setEnabled(false);
    }
}

void NyxClickGuiRenderer::keyRow(Draw& d,Rect r,int& key,const std::string& name,float fontSize) {
    d.fill(r,nyxGray(18.f/255.f));
    if (d.hover(r)) d.fill(r,nyxGray(1.f,.08f));
    d.text({r.l+5*d.unit,r.t,r.l+r.width()*.6f,r.b},name,fontSize,nyxGray(.85f));
    d.text({r.l+r.width()*.6f,r.t,r.r-5*d.unit,r.b},binding==&key ? "Press key" : nyxKeyName(key),fontSize,nyxGray(1),2);
    if (d.click(r)) { binding=&key; searchFocus=false; }
}
float NyxClickGuiRenderer::settingsHeight(Module& m,float row,float fraction) {
    float height=row;
    for (auto* setting : m.mSettings) {
        if (!setting || !setting->mIsVisible() || (setting->mHideOnClickGUI && *setting->mHideOnClickGUI)) continue;
        height+=row*(setting->mType==SettingType::Number || setting->mType==SettingType::Enum ? 2.f : 1.f);
        if (setting->mType==SettingType::Enum && enumOpen[setting]) if (auto options=setting->enumOptions()) height+=row*options->size();
    }
    return height*fraction;
}
void NyxClickGuiRenderer::openPicker(ColorSetting& color,ImVec2 position) {
    picker=&color; pickerPosition=position; pickerDrag=0; pickerExtended=false; hexFocus=false;
    ImGui::ColorConvertRGBtoHSV(color.mValue[0],color.mValue[1],color.mValue[2],hue,saturation,brightness);
    opacity=color.mValue[3]; hexInput=nyxHex(color); searchFocus=false;
}
float NyxClickGuiRenderer::renderSettings(ClickGui& menu,Draw& d,Module& m,Rect bounds,float row,float fraction) {
    float total=settingsHeight(m,row,1.f), shown=total*fraction;
    if (shown<.05f) return 0.f;
    Rect clip{bounds.l,bounds.t,bounds.r,bounds.t+shown};
    d.push(clip);
    const bool previousInteractive=d.interactive;
    d.interactive=d.interactive && fraction>.95f;
    d.fill(clip,nyxGray(12.f/255.f));
    float y=bounds.t;
    const float font=std::min(row*.5f,12.f*d.unit);
    keyRow(d,{bounds.l,y,bounds.r,y+row},m.mKey,&m==&menu ? "Menu Key" : "Keybind",font);
    y+=row;
    for (auto* s : m.mSettings) {
        if (!s || !s->mIsVisible() || (s->mHideOnClickGUI && *s->mHideOnClickGUI)) continue;
        Rect r{bounds.l,y,bounds.r,y+row};
        float pad=5*d.unit;
        d.fill(r,nyxGray(18.f/255.f));
        if (d.hover(r)) d.fill(r,nyxGray(1.f,.045f));
        d.text({r.l+pad,r.t,r.r-pad,r.b},s->mName,font,nyxGray(.85f));
        y+=row;
        if (auto* b=dynamic_cast<BoolSetting*>(s)) {
            float a=settingAnimation[s]=nyxAnimate(settingAnimation[s],b->mValue,d.frames*.3f);
            float h=row*.44f,w=h*1.9f; Rect sw{r.r-pad-w,centeredTop(r,h),r.r-pad,centeredTop(r,h)+h};
            d.fill(sw,nyxMix(nyxGray(.27f),d.accent,a),h*.5f);
            d.circle(nyxLerp(sw.l+h*.5f,sw.r-h*.5f,a),sw.t+h*.5f,h*.35f,nyxGray(.9f));
            if (d.click(r)) b->mValue=!b->mValue;
            
        } else if (auto* n=dynamic_cast<NumberSetting*>(s)) {
            d.text({r.l+r.width()*.64f,r.t,r.r-pad,r.b},nyxNumber(n->mValue),font,nyxGray(1),2);
            Rect bar{r.l+pad,y+row*.35f,r.r-pad,y+row*.65f};
            Rect hit{r.l,y,r.r,y+row};
            if (d.click(hit)) slider=n;
            if (slider==n && ImGui::IsMouseDown(0) && d.interactive && !d.modal) {
                float value=nyxLerp(n->mMin,n->mMax,(d.mouse.x-bar.l)/std::max(1.f,bar.width()));
                if (n->mStep>0) value=n->mMin+std::round((value-n->mMin)/n->mStep)*n->mStep;
                n->mValue=std::clamp(value,n->mMin,n->mMax);
            }
            const float f=n->mMax>n->mMin ? nyxUnit((n->mValue-n->mMin)/(n->mMax-n->mMin)) : 0.f;
            d.fill(bar,nyxGray(.216f),bar.height()*.5f);
            d.fill({bar.l,bar.t,bar.l+bar.width()*f,bar.b},d.accent,bar.height()*.5f);
            d.circle(bar.l+bar.width()*f,(bar.t+bar.b)*.5f,bar.height()*.65f,nyxGray(.92f));
            y+=row;
        } else if (const auto* values=s->enumOptions()) {
            Rect selected{r.l+pad,y+2*d.unit,r.r-pad,y+row-2*d.unit};
            d.fill(selected,nyxGray(.13f));
            auto index=s->enumIndex();
            if (index>=0 && index<static_cast<int>(values->size())) d.text({selected.l+pad,selected.t,selected.r-row*.7f,selected.b},(*values)[index],font,nyxGray(1));
            d.text({selected.r-row*.6f,selected.t,selected.r,selected.b},enumOpen[s]?"-":"+",font,nyxGray(.9f),1);
            if (d.click(selected) || d.click(r)) enumOpen[s]=!enumOpen[s];
            y+=row;
            if (enumOpen[s]) for (int i=0;i<static_cast<int>(values->size());++i) {
                Rect opt{r.l+pad,y,r.r-pad,y+row};
                d.fill(opt,nyxGray(i==index?.22f:.09f));
                if (d.hover(opt)) d.fill(opt,nyxGray(1,.08f));
                d.text({opt.l+pad,opt.t,opt.r-pad,opt.b},(*values)[i],font,i==index?d.accent:nyxGray(.85f));
                if (d.click(opt)) { s->setEnumIndex(i); enumOpen[s]=false; }
                y+=row;
            }
        } else if (auto* c=dynamic_cast<ColorSetting*>(s)) {
            Rect sw{r.r-27*d.unit,r.t+row*.2f,r.r-pad,r.b-row*.2f};
            d.fill(sw,c->getAsImVec4()); d.outline(sw,nyxGray(.216f));
            if (d.click(r)) { auto pos=d.transform(r.r,r.t); openPicker(*c,pos); d.modal=true; }
        }
    }
    d.interactive=previousInteractive; d.pop();
    return shown;
}

void NyxClickGuiRenderer::classic(ClickGui& menu,Draw& d) {
    const float s=d.unit,w=240*s,head=32*s,row=24*s,gap=4*s;
    auto& modules=gFeatureManager->mModuleManager->getModules();
    std::array<std::vector<Module*>,5> groups;
    for (auto& m:modules) if (m) { auto i=static_cast<int>(m->mCategory); if(i>=0 && i<5) groups[i].push_back(m.get()); }
    const auto count=std::count_if(groups.begin(),groups.end(),[](auto& g){return !g.empty();});
    if (!count) return;
    bool reset=layoutInvalid.exchange(false);
    if (reset && lastScreen.x>0 && lastScreen.y>0) for(auto& p:panels) if(p.initialized) { p.position.x*=d.screen.x/lastScreen.x; p.position.y*=d.screen.y/lastScreen.y; }
    int index=0;
    for (int i=0;i<5;++i) {
        auto& group=groups[i]; if(group.empty()) continue;
        auto& p=panels[i];
        if(!p.initialized) { p.position={(d.screen.x-(w+12*s)*count+12*s)*.5f+index*(w+12*s),80*s}; p.initialized=true; }
        ++index;
        std::stable_sort(group.begin(),group.end(),[](auto* a,auto* b){return nyxLower(a->mName)<nyxLower(b->mName);});
        float content=0;
        for(auto* m:group) {
            auto& a=expansion[m]; a=nyxAnimate(a,m->showSettings,d.frames*.35f);
            content+=row+settingsHeight(*m,row,a);
        }
        float body=p.collapsed?0.f:std::max(0.f,std::min(content+gap*2,700*s-head));
        body=std::min(body,std::max(0.f,d.screen.y-head));
        Rect panel{p.position.x,p.position.y,p.position.x+w,p.position.y+head+body};
        constrainPanel(panel,d.screen,{w,head+body}); p.position={panel.l,panel.t};
        Rect header{panel.l,panel.t,panel.r,panel.t+head};
        if (d.click(header,1)) p.collapsed=!p.collapsed;
        if (d.click(header)) { draggedPanel=i; dragOffset={d.mouse.x-p.position.x,d.mouse.y-p.position.y}; }
        if (draggedPanel==i && ImGui::IsMouseDown(0) && d.interactive && !d.modal) {
            p.position={d.mouse.x-dragOffset.x,d.mouse.y-dragOffset.y};
            panel={p.position.x,p.position.y,p.position.x+w,p.position.y+head+body};
            constrainPanel(panel,d.screen,{w,head+body}); p.position={panel.l,panel.t}; header={panel.l,panel.t,panel.r,panel.t+head};
        }
        d.fill(panel,nyxGray(12.f/255.f)); d.fill(header,nyxGray(18.f/255.f));
        std::string categoryName=ModuleCategoryNames[i]; if(i==static_cast<int>(ModuleCategory::Visual)) categoryName="Visuals";
        d.text({header.l+5*s,header.t,header.r-22*s,header.b},categoryName+" ("+std::to_string(group.size())+")",15*s,nyxGray(1),0,true);
        d.text({header.r-18*s,header.t,header.r,header.b},p.collapsed?"+":"-",15*s,nyxGray(1),1);
        if(p.collapsed || body<=0) continue;
        Rect bodyRect{panel.l,header.b,panel.r,panel.b};
        const float maxScroll=std::max(0.f,content+gap*2-bodyRect.height());
        if (d.hover(bodyRect) && draggedPanel<0) p.scrollTarget-=ImGui::GetIO().MouseWheel*40*s;
        p.scrollTarget=std::clamp(p.scrollTarget,0.f,maxScroll); p.scroll=nyxLerp(p.scroll,p.scrollTarget,d.frames*.2f);
        d.push(bodyRect); float y=header.b+gap-p.scroll;
        for(auto* m:group) {
            Rect r{panel.l,y,panel.r,y+row};
            d.fill(r,nyxGray(18.f/255.f));
            if(m->mEnabled) { d.fill(r,nyxGray(1,.045f)); d.fill({r.l,r.t,r.l+2*s,r.b},d.accent); }
            if(d.hover(r)) d.fill(r,nyxGray(1,.08f));
            d.text({r.l+5*s,r.t,r.r-20*s,r.b},m->mName,12*s,m->mEnabled?d.accent:nyxGray(200.f/255.f),0,m->mEnabled);
            Rect expand{r.r-25*s,r.t,r.r-8*s,r.b};
            d.text(expand,m->showSettings?"-":"+",15*s,nyxGray(1),1);
            if (draggedPanel<0) {
                if(d.click(expand) || d.click(r,1)) m->showSettings=!m->showSettings;
                else if(d.click(r)) m->setEnabled(!m->mWantedState);
                if(d.click(r,2)) binding=&m->mKey;
            }
            y+=row;
            y+=renderSettings(menu,d,*m,{r.l,y,r.r,y+row},row,expansion[m]);
        }
        d.pop();
    }
}

void NyxClickGuiRenderer::compact(ClickGui& menu,Draw& d) {
    const float s=d.unit,W=d.screen.x,H=d.screen.y;
    const float left=W/2.25f-H*.44444445f;
    Rect window{std::max(4.f,std::round(left)),std::round(H/5.f),std::min(W-4.f,std::round(W-left)),std::round(H-H/5.f)};
    if(window.width()<100 || window.height()<100) return;
    const float ww=window.width(),wh=window.height();
    const float margin=ww*.01689f,sideWidth=ww*.148f,pad=ww*.0317f;
    const float titleY=window.t+wh*.03191f,logo=ww*.05338f;
    auto bg=menu.mBackground.getAsImVec4(); bg.w*=nyxUnit(menu.mBackgroundOpacity.mValue);
    d.fill(window,bg,19*s); d.outline(window,nyxGray(0,.28f),19*s,4*s);
    d.text({window.l+margin,titleY,window.l+margin+logo*3,titleY+logo},"fuck nyx",32*s,nyxGray(1),0,true);
    Rect close{window.r-ww*.02217f-ww*.02323f,window.t+wh*.04432f,window.r-ww*.02217f,window.t+wh*.04432f+ww*.02323f};
    d.line(close.l+3*s,close.t+3*s,close.r-3*s,close.b-3*s,nyxGray(.9f),2*s);
    d.line(close.r-3*s,close.t+3*s,close.l+3*s,close.b-3*s,nyxGray(.9f),2*s);
    if(d.click(close)) menu.setEnabled(false);
    const float searchHeight=wh*.0425f,searchTop=titleY+logo+wh*.0175f;
    Rect searchRect{window.l+margin,searchTop,window.l+margin+ww*.25f,searchTop+searchHeight};
    d.fill(searchRect,nyxGray(.1882353f,.16f),8*s);
    d.outline(searchRect,nyxGray(.72549f,searchFocus?.8f:.25f),8*s,s);
    const float iconX=searchRect.l+searchHeight*.45f,iconY=(searchRect.t+searchRect.b)*.5f;
    d.ring(iconX,iconY-searchHeight*.06f,searchHeight*.17f,nyxGray(.72549f),1.5f*s);
    d.line(iconX+searchHeight*.12f,iconY+searchHeight*.06f,iconX+searchHeight*.26f,iconY+searchHeight*.2f,nyxGray(.72549f),1.5f*s);
    d.text({searchRect.l+searchHeight,searchRect.t,searchRect.r-6*s,searchRect.b},search.empty()?(searchFocus?"":"Search"):search,searchHeight*.5f,nyxGray(.72549f));
    if(d.click(searchRect)) { searchFocus=true; binding=nullptr; }
    else if (d.interactive && ImGui::IsMouseClicked(0) && !d.inside(searchRect) && !d.modal) searchFocus=false;
    const float contentTop=searchRect.b+wh*.034f,contentBottom=window.b-wh*.034f;
    if(contentBottom<=contentTop) return;
    Rect side{window.l+margin,contentTop,window.l+margin+sideWidth,contentBottom};
    d.fill(side,nyxGray(.1882353f,.16f),10*s);
    const std::array<std::pair<const char*,int>,10> cats{{{"Combat",1},{"Movement",9},{"Visuals",2},{"Player",3},{"World",4},{"MISC",5},{"Client",6},{"Editor",7},{"All",0},{"Settings",8}}};
    const float catRow=side.height()/cats.size();
    for(int i=0;i<static_cast<int>(cats.size());++i) {
        Rect r{side.l,side.t+i*catRow,side.r,side.t+(i+1)*catRow};
        d.fill(r,category==cats[i].second?nyxGray(101.f/255.f,.26f):nyxGray(80.f/255.f,.14f),8*s);
        d.text(r,cats[i].first,catRow*.42f,nyxGray(1,.9f),1);
        if(d.click(r)) { category=cats[i].second; compactScrollTarget=0; searchFocus=false; }
    }
    const float contentLeft=window.l+sideWidth+pad, colGap=pad*.5f;
    Rect viewport{contentLeft,contentTop,window.r-margin,contentBottom};
    if(viewport.width()<=0) return;
    d.push(viewport);
    if(category==8) {
        float row=std::max(22*s,wh*.04f);
        float h=settingsHeight(menu,row,1.f);
        compactScrollTarget=std::clamp(compactScrollTarget-ImGui::GetIO().MouseWheel*40*s*(d.hover(viewport)?1.f:0.f),0.f,std::max(0.f,h-viewport.height()));
        compactScroll=nyxLerp(compactScroll,compactScrollTarget,d.frames*.2f);
        renderSettings(menu,d,menu,{viewport.l,viewport.t-compactScroll,viewport.r,viewport.b},row,1.f);
        d.pop(); return;
    }
    const float colWidth=(ww-(pad*3.f+sideWidth))/3.f;
    const float cardH=wh*.08f;
    if(colWidth<=1.f || cardH<=1.f) {d.pop(); return;}
    auto moduleCat=[&menu](Module* m) { if(m==&menu) return 6; switch(m->mCategory) {case ModuleCategory::Combat:return 1;case ModuleCategory::Movement:return 9;case ModuleCategory::Visual:return 2;case ModuleCategory::Player:return 3;case ModuleCategory::Misc:return 5;}return 6; };
    std::vector<Module*> mods;
    for(auto& m:gFeatureManager->mModuleManager->getModules()) if(m && (!category || category==moduleCat(m.get())) && (search.empty() || nyxLower(m->mName).find(nyxLower(search))!=std::string::npos)) mods.push_back(m.get());
    std::stable_sort(mods.begin(),mods.end(),[](auto* a,auto* b){return nyxLower(a->mName)<nyxLower(b->mName);});
    columnHeights.fill(0.f);
    for(size_t i=0;i<mods.size();++i) {
        auto* m=mods[i]; int col=static_cast<int>(i%3);
        auto& expand=expansion[m]; expand=nyxAnimate(expand,m->showSettings,d.frames*.3f);
        auto& active=activation[m]; active=nyxAnimate(active,m->mEnabled,d.frames*.3f);
        const float row=std::max(18*s,cardH*.44f);
        const float x=viewport.l+col*(colWidth+colGap),y=viewport.t+columnHeights[col]-compactScroll;
        const float extra=expand*(row+settingsHeight(*m,row,1.f)+cardH*.25f);
        Rect card{x,y,x+colWidth,y+cardH+extra};
        Rect title{x,y,x+colWidth,y+cardH};
        d.fill(card,nyxGray(.26666668f,.22f),cardH*.22f);
        d.outline(card,nyxTint(d.accent,active),cardH*.22f,s);
        float swW=colWidth*.143f,swH=cardH*(1.f-2*.249f);
        Rect sw{title.r-cardH*.249f-swW,title.t+cardH*.249f,title.r-cardH*.249f,title.b-cardH*.249f};
        d.fill(sw,nyxMix(nyxGray(.27f),d.accent,active),swH*.5f);
        d.circle(nyxLerp(sw.l+swW*.27f,sw.r-swW*.27f,active),centeredTop(sw,0),swH*.35f,nyxGray(185.f/255.f));
        Rect arrow{title.l+cardH*.4f,title.t+cardH*.4f,title.l+cardH*.7f,title.b-cardH*.4f};
        float mid=(arrow.l+arrow.r)*.5f;
        if(m->showSettings) {d.line(arrow.l,arrow.b,mid,arrow.t,nyxGray(.9f),1.5f*s);d.line(mid,arrow.t,arrow.r,arrow.b,nyxGray(.9f),1.5f*s);}
        else {d.line(arrow.l,arrow.t,mid,arrow.b,nyxGray(.9f),1.5f*s);d.line(mid,arrow.b,arrow.r,arrow.t,nyxGray(.9f),1.5f*s);}
        d.text({title.l+title.width()/6.f,title.t,sw.l-colWidth*.018f,title.b},m->mName,cardH*.4f,nyxGray(1));
        if(d.click(sw)) m->setEnabled(!m->mWantedState);
        else if(d.click(title) || d.click(title,1)) m->showSettings=!m->showSettings;
        if(d.click(title,2)) binding=&m->mKey;
        if(expand>.005f) {
            Rect inner{card.l+colWidth*.04561f,title.b,card.r-colWidth*.04561f,card.b};
            d.push(inner);
            Rect desc{inner.l,inner.t,inner.r,inner.t+row};
            d.text(desc,m->mDescription,row*.48f,nyxGray(1,.57f));
            renderSettings(menu,d,*m,{inner.l,desc.b,inner.r,inner.b},row,expand);
            d.pop();
        }
        columnHeights[col]+=card.height()+cardH*.2f;
    }
    float limit=std::max(0.f,*std::max_element(columnHeights.begin(),columnHeights.end())-viewport.height());
    if(d.hover(viewport)) compactScrollTarget-=ImGui::GetIO().MouseWheel*40*s;
    compactScrollTarget=std::clamp(compactScrollTarget,0.f,limit);
    compactScroll=nyxLerp(compactScroll,compactScrollTarget,d.frames/5.f);
    d.pop();
}

void NyxClickGuiRenderer::colorPicker(ClickGui&,Draw& d) {
    if(!picker) return;
    const float s=d.unit,w=220*s,h=(pickerExtended?360.f:265.f)*s;
    float x=std::clamp(pickerPosition.x,4.f,std::max(4.f,d.screen.x-w-4.f)),y=std::clamp(pickerPosition.y,4.f,std::max(4.f,d.screen.y-h-4.f));
    Rect r{x,y,x+w,y+h};
    d.modal=false;
    if(d.interactive && ImGui::IsMouseClicked(0) && !d.inside(r) && !d.consumed) { picker=nullptr;pickerDrag=0;hexFocus=false;return; }
    d.fill(r,nyxGray(12.f/255.f)); d.outline(r,nyxGray(55.f/255.f));
    Rect sv{x+12*s,y+12*s,x+w-12*s,y+162*s};
    Rect hr{sv.l,sv.b+12*s,sv.r,sv.b+26*s};
    Rect ar{hr.l,hr.b+12*s,hr.r,hr.b+26*s};
    if(d.click(sv)) pickerDrag=1; else if(d.click(hr)) pickerDrag=2; else if(d.click(ar)) pickerDrag=3;
    if(ImGui::IsMouseDown(0)) {
        if(pickerDrag==1) {saturation=nyxUnit((d.mouse.x-sv.l)/sv.width());brightness=1.f-nyxUnit((d.mouse.y-sv.t)/sv.height());}
        if(pickerDrag==2) hue=nyxUnit((d.mouse.x-hr.l)/hr.width());
        if(pickerDrag==3) opacity=nyxUnit((d.mouse.x-ar.l)/ar.width());
        if(pickerDrag) { ImGui::ColorConvertHSVtoRGB(hue,saturation,brightness,picker->mValue[0],picker->mValue[1],picker->mValue[2]);picker->mValue[3]=opacity;hexInput=nyxHex(*picker); }
    } else pickerDrag=0;
    ImVec4 pure=ImColor::HSV(hue,1,1).Value;
    d.gradient(sv,nyxGray(1),pure,pure,nyxGray(1)); d.gradient(sv,nyxGray(0,0),nyxGray(0,0),nyxGray(0),nyxGray(0)); d.outline(sv,nyxGray(.216f));
    for(int i=0;i<6;++i) {
        float a=i/6.f,b=(i+1)/6.f;
        auto ca=ImColor::HSV(a,1,1).Value,cb=ImColor::HSV(b,1,1).Value;
        d.gradient({hr.l+hr.width()*a,hr.t,hr.l+hr.width()*b,hr.b},ca,cb,cb,ca);
    }
    auto c=picker->getAsImVec4(); auto opaque=c;opaque.w=1;auto transparent=c;transparent.w=0;
    for(float xx=ar.l;xx<ar.r;xx+=7*s) for(int i=0;i<2;++i) d.fill({xx,ar.t+i*ar.height()*.5f,std::min(ar.r,xx+7*s),ar.t+(i+1)*ar.height()*.5f},nyxGray((static_cast<int>((xx-ar.l)/(7*s))+i)%2?.4f:.7f));
    d.gradient(ar,transparent,opaque,opaque,transparent);
    d.ring(sv.l+saturation*sv.width(),sv.b-brightness*sv.height(),5*s,nyxGray(1),1.5f*s);
    d.outline({hr.l+hue*hr.width()-2*s,hr.t-2*s,hr.l+hue*hr.width()+2*s,hr.b+2*s},nyxGray(1),0,1.5f*s);
    d.outline({ar.l+opacity*ar.width()-2*s,ar.t-2*s,ar.l+opacity*ar.width()+2*s,ar.b+2*s},nyxGray(1),0,1.5f*s);
    Rect more{sv.l,ar.b+10*s,sv.l+54*s,ar.b+26*s};
    d.outline({more.l,centeredTop(more,11*s),more.l+11*s,centeredTop(more,11*s)+11*s},nyxGray(1,pickerExtended?1:.8f));
    if(pickerExtended) d.fill({more.l+2*s,centeredTop(more,11*s)+2*s,more.l+9*s,centeredTop(more,11*s)+9*s},nyxGray(1));
    d.text({more.l+15*s,more.t,more.r,more.b},"RGBA",11*s,nyxGray(1));
    if(d.click(more)) {pickerExtended=!pickerExtended;hexFocus=false;}
    if(pickerExtended) {
        Rect hex{sv.l,more.b+8*s,sv.r,more.b+30*s};
        d.fill(hex,nyxGray(.12f));d.outline(hex,nyxGray(.216f));
        d.text({hex.l+4*s,hex.t,hex.r-4*s,hex.b},"#"+hexInput,12*s,nyxGray(1));
        if(d.click(hex)) {hexFocus=true;hexInput.clear();}
        d.text({sv.l,hex.b+4*s,sv.r,hex.b+23*s},"R "+nyxNumber(c.x*255)+"  G "+nyxNumber(c.y*255)+"  B "+nyxNumber(c.z*255),11*s,nyxGray(.9f));
        d.text({sv.l,hex.b+25*s,sv.r,hex.b+44*s},"Alpha "+nyxNumber(opacity*100)+"%",11*s,nyxGray(.9f));
        d.fill({sv.l,hex.b+48*s,sv.r,hex.b+63*s},c);
    }
}

void NyxClickGuiRenderer::render(ClickGui& menu) {
    processInput(menu);
    auto& io=ImGui::GetIO(); const ImVec2 screen=io.DisplaySize;
    if(screen.x<=0 || screen.y<=0) return;
    const float frames=std::clamp(io.DeltaTime*60.f,0.f,6.f);
    const int mode=menu.mMode.mValue==ClickGui::Compact?ClickGui::Compact:ClickGui::Classic;
    if(mode!=lastMode) { picker=nullptr;pickerDrag=0;binding=nullptr;slider=nullptr;draggedPanel=-1;searchFocus=false;hexFocus=false;lastMode=mode; }
    if(!ImGui::IsMouseDown(0)) {slider=nullptr;draggedPanel=-1;pickerDrag=0;}
    compactAnimation=nyxAnimate(compactAnimation,menu.mEnabled,frames*.2f);
    if(!menu.mEnabled && (mode==ClickGui::Classic || compactAnimation<.03f)) return;
    auto* list=ImGui::GetBackgroundDrawList();
    if(menu.mMenuBlur.mValue) ImRenderUtils::addBlur({0,0,screen.x,screen.y},7.f*(menu.mEnabled?1.f:compactAnimation),0.f,list);
    if(!menu.mEnabled) return;
    ImFont* normal=FontHelper::getFont(false,false,true); ImFont* bold=FontHelper::getFont(false,true,true);
    if(mode==ClickGui::Classic && menu.mFont.mValue==1) {
        auto n=FontHelper::Fonts.find("mojangles"),b=FontHelper::Fonts.find("mojangles_bold");
        if(n!=FontHelper::Fonts.end() && n->second) normal=n->second;
        if(b!=FontHelper::Fonts.end() && b->second) bold=b->second;
    }
    if(!normal) normal=ImGui::GetFont(); if(!bold) bold=normal;
    Draw d{list,normal,bold,screen,io.MousePos};
    d.unit=screen.x/1920.f; d.frames=frames; d.interactive=menu.mEnabled;d.modal=picker!=nullptr;
    d.accent=menu.mAccent.getAsImVec4();
    if(mode==ClickGui::Classic) {
        d.accent=nyxGray(1);
        if(menu.mRgbAccent.mValue) {
            float phase=static_cast<float>(std::fmod(ImGui::GetTime()/4.0,1.0));
            if(phase>=.5f) phase=1.f-phase;
            d.accent=nyxMix(ImColor::HSV((phase*360.f+180.f)/360.f,.88f,1.f).Value,nyxGray(1),.16f);
        }
        d.fill({0,0,screen.x,screen.y},nyxGray(0,.2f));
        if(lastScreen.x!=screen.x || lastScreen.y!=screen.y) layoutInvalid.store(true);
        classic(menu,d); lastScreen=screen;
    } else {
        d.center={screen.x*.5f,screen.y*.5f};d.scale=std::max(.03f,compactAnimation);
        d.mouse={d.center.x+(io.MousePos.x-d.center.x)/d.scale,d.center.y+(io.MousePos.y-d.center.y)/d.scale};
        compact(menu,d);
    }
    if(picker) {
        Draw popup{ImGui::GetForegroundDrawList(),normal,bold,screen,io.MousePos};
        popup.unit=d.unit;popup.frames=frames;popup.accent=d.accent;popup.interactive=menu.mEnabled;popup.consumed=d.consumed;
        colorPicker(menu,popup);
    }
}
