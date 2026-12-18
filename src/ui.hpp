#pragma once
#include "session.hpp"
#include "imgui.h"
#include "imgui_internal.h"
#include "illustrations.hpp"
#include "numbers.hpp"
#include <cctype>
#include <iterator>
namespace money {
namespace ui {
namespace I=ImGui;
using V=ImVec2;
using Color=ImVec4;
constexpr Color rgb(int r,int g,int b){return {r/255.f,g/255.f,b/255.f,1};}
// Both supported builds draw Escape's paper with palette 1, top to bottom.
// Keep RGB values here so no game address or extra renderer hook is needed.
constexpr Color paperTop=rgb(239,224,166),paperBottom=rgb(220,201,127),
    ink=rgb(42,35,24),soft=rgb(89,75,49),line=rgb(168,150,94),
    orange=rgb(196,85,22),mint=rgb(18,108,90),red=rgb(139,46,27),
    teal=rgb(7,76,66),outline=rgb(106,92,68),inset={.165f,.137f,.094f,.065f},
    highlight=rgb(245,206,103),fieldBg=rgb(233,216,151);
struct Theme {
    int colors=0,styles=0;
    void color(ImGuiCol c,Color v){I::PushStyleColor(c,v);++colors;}
    Theme(float s){
        color(ImGuiCol_Text,ink);color(ImGuiCol_TextDisabled,soft);
        color(ImGuiCol_WindowBg,paperBottom);color(ImGuiCol_ChildBg,{0,0,0,0});
        color(ImGuiCol_PopupBg,paperTop);
        color(ImGuiCol_TableHeaderBg,rgb(205,182,107));
        color(ImGuiCol_TableRowBg,{0,0,0,0});color(ImGuiCol_TableRowBgAlt,inset);
        color(ImGuiCol_TableBorderLight,line);color(ImGuiCol_TableBorderStrong,soft);
        color(ImGuiCol_Border,line);color(ImGuiCol_Separator,line);
        color(ImGuiCol_Button,paperBottom);color(ImGuiCol_ButtonHovered,highlight);
        color(ImGuiCol_ButtonActive,line);color(ImGuiCol_Header,highlight);
        color(ImGuiCol_HeaderActive,highlight);color(ImGuiCol_HeaderHovered,paperTop);
        color(ImGuiCol_FrameBg,fieldBg);color(ImGuiCol_FrameBgHovered,paperTop);
        color(ImGuiCol_FrameBgActive,paperTop);color(ImGuiCol_TextSelectedBg,{.75f,.39f,.04f,.36f});
        color(ImGuiCol_CheckboxSelectedBg,highlight);color(ImGuiCol_CheckMark,ink);
        color(ImGuiCol_ScrollbarBg,inset);color(ImGuiCol_ScrollbarGrab,outline);
        color(ImGuiCol_ScrollbarGrabHovered,ink);color(ImGuiCol_ScrollbarGrabActive,mint);
        I::PushStyleVar(ImGuiStyleVar_WindowPadding,V(17*s,15*s));
        I::PushStyleVar(ImGuiStyleVar_ItemSpacing,V(9*s,8*s));
        I::PushStyleVar(ImGuiStyleVar_FramePadding,V(10*s,6*s));
        I::PushStyleVar(ImGuiStyleVar_WindowRounding,2*s);
        I::PushStyleVar(ImGuiStyleVar_FrameRounding,2*s);
        I::PushStyleVar(ImGuiStyleVar_ScrollbarSize,9*s);
        I::PushStyleVar(ImGuiStyleVar_Alpha,1.f);
        I::PushStyleVar(ImGuiStyleVar_SelectableTextAlign,V(.025f,.5f));
        I::PushStyleVar(ImGuiStyleVar_CellPadding,V(6*s,5*s));I::PushStyleVar(ImGuiStyleVar_FrameBorderSize,1*s);
        I::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0.f);
        I::PushStyleVar(ImGuiStyleVar_ChildRounding,0.f);styles=12;
    }
    ~Theme(){I::PopStyleVar(styles);I::PopStyleColor(colors);}
};
inline string jobPayoutHint(int players,int funding){
    string reward="job reward";
    if(funding!=minFunding)reward+=" x "+fundingText(funding).substr(0,4);
    if(players==1)return "Solo payout = "+reward+" + 10%";
    return "Payout per player = ("+reward+" / "+std::to_string(players)+" players) + 10%";
}
inline string lower(string s){for(auto& c:s)c=char(std::tolower((unsigned char)c));return s;}
inline string stamp(int64_t t){
    time_t value=time_t(t);
    tm date{};
#ifdef _WIN32
    if(localtime_s(&date,&value))return "";
#else
    if(!localtime_r(&value,&date))return "";
#endif
    char b[40]{};strftime(b,sizeof b,"%Y-%m-%d   %H:%M:%S",&date);return b;
}
// The game's ImGui context is shared. Its cursor color is independent of
// text color and scaled cursor widths can truncate to zero below 1080p.
constexpr Color caret=rgb(9,25,32);
struct EntryCursor {
    float previousWidth=I::GetStyle().InputTextCursorSize;
    bool previousBlink=I::GetIO().ConfigInputTextCursorBlink;
    explicit EntryCursor(float scale){
        I::PushStyleColor(ImGuiCol_InputTextCursor,caret);
        I::GetStyle().InputTextCursorSize=std::max(2.f,std::round(2.f*scale));
        I::GetIO().ConfigInputTextCursorBlink=true;
    }
    ~EntryCursor(){
        I::GetIO().ConfigInputTextCursorBlink=previousBlink;
        I::GetStyle().InputTextCursorSize=previousWidth;
        I::PopStyleColor();
    }
};
template<size_t N>inline bool entry(const char* label,const char* hint,char (&buf)[N],float scale,
                                   ImGuiInputTextFlags options=0,ImGuiInputTextCallback callback=nullptr){
    EntryCursor cursor(scale);
    bool result=I::InputTextWithHint(label,hint,buf,N,options,callback,buf);
    if(I::IsItemActive()){
        I::GetWindowDrawList()->AddRect(I::GetItemRectMin(),I::GetItemRectMax(),
            I::GetColorU32(teal),I::GetStyle().FrameRounding,std::max(2.f,std::round(1.5f*scale)));
    }
    return result;
}
constexpr auto flags=ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoSavedSettings|
    ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoDocking|ImGuiWindowFlags_NoFocusOnAppearing;
// Keep a full square mouse target while drawing the same red X on
// the host, guest, receipt and operator windows.
inline bool closeButton(float s){
    auto a=I::GetCursorScreenPos();
    const float size=34*s;
    bool hit=I::InvisibleButton("##mmClose",{size,size},ImGuiButtonFlags_EnableNav);
    auto d=I::GetWindowDrawList();
    if(I::IsItemHovered() || I::IsItemActive())
        d->AddRectFilled(a,{a.x+size,a.y+size},I::GetColorU32(I::IsItemActive()?line:highlight),2*s);
    auto c=I::GetColorU32(red);
    const float width=std::max(2.f,4*s);
    d->AddLine({a.x+7*s,a.y+7*s},{a.x+27*s,a.y+27*s},c,width);
    d->AddLine({a.x+7*s,a.y+27*s},{a.x+27*s,a.y+7*s},c,width);
    if(I::IsItemHovered())I::SetTooltip("Close");
    return hit;
}
struct View {
    // This view also serves the main-menu contract editor. Only the
    // in-game F2 instance exposes the local player's display preferences.
    bool inGame=false,playerSettings=false,vehicleNumbers=false,tagsAvailable=false;
    bool admin=false,rules=false,history=false,players=false,compact=false;
    struct KickNotice {
        Id at=0,until=0;
        vector<string> guests;
        string text;
    };
    std::deque<KickNotice> kickNotices;
    void kickedForMissingMod(const string& guest,Id now){
        // Guests can finish joining a few network frames apart. Give a
        // separate, later group its own full five seconds on screen.
        if(kickNotices.empty() || now-kickNotices.back().at>500)
            kickNotices.push_back({now,0,{},{}});
        auto& notice=kickNotices.back();
        notice.guests.push_back(guest);
        notice.until=0;
        notice.text.clear();
        for(size_t i=0;i<notice.guests.size();++i){
            if(i)notice.text+=i+1==notice.guests.size()?" and ":", ";
            notice.text+=notice.guests[i];
        }
        notice.text+=notice.guests.size()==1?" was kicked":" were kicked";
        notice.text+=" because the Money Matters mod was not detected.";
    }
    vector<uint32_t> match;
    string previousFilter;
    size_t indexed=0;
    uint32_t indexedNames=0;
    void index(const Session& g,const string& f){
        auto &b=*g.book;
        if(f!=previousFilter || indexed>b.history.size() || (!f.empty() && indexedNames!=b.nameRevision)){
            match.clear();indexed=0;previousFilter=f;
        }
        indexedNames=b.nameRevision;
        for(;indexed<b.history.size();++indexed){
            auto idx=b.history[indexed];auto &r=b.journal[idx];
            if(!f.empty()){
                auto i=g.items.find(r.key);
                string label=i==g.items.end()?string(r.key):i->second.title;
                if(lower(string(b.buyerName(r))+" "+label+" "+r.key).find(f)==string::npos)continue;
            }
            match.push_back(idx);
        }
    }
    Id player=0;
    string selected,focus;
    char search[80]{},amount[64]{},filter[80]{};
    float s=1;
    ImFont *bold=nullptr,*black=nullptr,*mono=nullptr;
    ImFont* heavy()const{return black?black:bold;}
    ImFont* type()const{return mono?mono:bold;}
    void section(const char* label,Color color=teal){
        I::PushFont(type(),16*s);
        I::TextColored(color,"%s",label);
        I::PopFont();
    }
    using GameButton=bool(*)(const char*,int,bool,float,const char*,float);
    using MeasureButton=uint64_t(*)(int,const char*,float);
    GameButton nativeButton=nullptr;
    MeasureButton measureButton=nullptr;
    bool control(const char* id,float w,float h,bool primary,bool selected=false,int count=-1){
        if(w<0)w=std::max(1.f,I::GetContentRegionAvail().x+w);
        string label=id;
        for(auto& c:label)c=char(std::toupper((unsigned char)c));
        if(count>=0)label+="  "+std::to_string(count);
        V a=I::GetCursorScreenPos();
        bool clicked=false,native=false;
        // The station computes its control height as 1.45 em. The extra
        // horizontal padding parameter is in em as well. Use role 7 to
        // measure with the exact font used by the native caption.
        I::PushID(id);
        if(nativeButton && measureButton){
            I::PushFont(heavy(),h/1.45f);
            auto pair=measureButton(7,label.c_str(),0.f);
            float textWidth=0;memcpy(&textWidth,&pair,sizeof textWidth);
            if(std::isfinite(textWidth) && textWidth>0 && textWidth<=w-2*s && I::GetFontSize()>0){
                clicked=nativeButton(label.c_str(),primary?1:0,primary,
                    (w-textWidth)/I::GetFontSize(),nullptr,0.f);
                native=true;
            }
            I::PopFont();
        }
        auto d=I::GetWindowDrawList();
        if(!native){
            // Station palette and square outline for the offline renderer
            // and for builds without a verified native button.
            clicked=I::InvisibleButton("##control",{w,h});
            bool held=I::IsItemActive(),hover=I::IsItemHovered();
            auto bg=held?line:hover?highlight:primary?ink:paperTop;
            auto edge=hover?outline:ink;
            V b{a.x+w,a.y+h};
            d->AddRectFilled(a,b,I::GetColorU32(bg));
            d->AddRect(a,b,I::GetColorU32(edge),0,std::max(1.f,1.8f*s));
            I::PushFont(heavy(),std::min(16*s,h*.58f));
            auto size=I::CalcTextSize(label.c_str());
            d->AddText({a.x+(w-size.x)/2,a.y+(h-size.y)/2+(held?s:0)},I::GetColorU32(primary && !held && !hover?paperTop:ink),label.c_str());
            I::PopFont();
        }
        if(selected){
            auto b=I::GetItemRectMax();
            d->AddRectFilled({a.x,b.y-3*s},b,I::GetColorU32(count<0?orange:mint));
        }
        I::PopID();
        return clicked;
    }
    bool action(const char* label,float w,float h,bool primary=true){return control(label,w,h,primary);}
    bool tab(const char* label,float w,float h,bool selected,int count=-1){
        return control(label,w,h,selected,selected,count);
    }
    void rule(Color col,float thickness=2){
        auto a=I::GetCursorScreenPos();
        I::GetWindowDrawList()->AddRectFilled(a,{a.x+I::GetContentRegionAvail().x,a.y+thickness*s},I::GetColorU32(col));
        I::Dummy({0,thickness*s});
    }
    void title(const char* t,float size=22){
        I::PushFont(bold,size*s);I::TextUnformatted(t);I::PopFont();
    }
    void lineText(const string& t,float w,Color col){
        float n=I::CalcTextSize(t.c_str()).x;
        if(n<=w){I::TextColored(col,"%s",t.c_str());return;}
        auto p=I::GetCursorScreenPos();
        I::PushClipRect(p,{p.x+w,p.y+I::GetTextLineHeight()},true);
        I::TextColored(col,"%s",t.c_str());I::PopClipRect();
        if(I::IsItemHovered())I::SetTooltip("%s",t.c_str());
    }
    void pair(const string& label,const string& value,Color c=teal,Color labelColor=ink){
        float x=I::GetCursorPosX()+I::GetContentRegionAvail().x-I::CalcTextSize(value.c_str()).x;
        lineText(label,std::max(8.f,x-I::GetCursorPosX()-9*s),labelColor);I::SameLine(x);I::TextColored(c,"%s",value.c_str());
    }
    bool field(Session& g,Cash value,Kind kind,const string& name,Id id=0,const string& key={}){
        if(focus!=name){
            focus=name;put(amount,amountText(value));
        }
        I::PushFont(type(),20*s);
        I::AlignTextToFramePadding();I::TextUnformatted("$");I::SameLine();
        I::SetNextItemWidth(-1);I::PushID(name.c_str());
        bool submit=entry("##money",nullptr,amount,s,
                          ImGuiInputTextFlags_EnterReturnsTrue|ImGuiInputTextFlags_CallbackCharFilter|
                          ImGuiInputTextFlags_CallbackEdit,editAmount);
        I::PopID();I::PopFont();
        Cash v=0;bool valid=parse(amount,kind==Price?g.settings.priceMax:g.settings.startMax,v);
        I::BeginDisabled(!valid || !g.ready() || bool(g.io));
        I::PushFont(heavy(),17*s);
        const char* caption=kind!=Price?"SAVE STARTING FUNDS":valid && v==0?"REMOVE FROM SHOP":"SAVE PRICE";
        bool click=action(caption,-1,39*s);
        I::PopFont();
        I::EndDisabled();
        if(!valid){
            if(kind==Start)I::TextColored(red,"Manual limit %s",cash(g.settings.startMax).c_str());
            else I::TextColored(red,"Example %s    Max %s",amountText(123456).c_str(),cash(g.settings.priceMax).c_str());
        }
        if(valid && (click || submit) && g.ready() && !g.io){
            if(!g.edit(kind,v,id,key))g.tell("Could not apply the change.");
            return true;
        }
        return false;
    }
    void status(Session &g){
        if(g.failure)I::TextColored(red,"Save unavailable. Purchases paused.");
        else if(!g.ready())I::TextColored(soft,"%s",g.host?"Opening map ledger...":"Syncing with host...");
        else if(g.sent || g.io)I::TextColored(soft,"%s",g.host?"Saving...":"Waiting for host...");
        else if(g.current-g.noticeAt<5500 && !g.notice.empty())I::TextWrapped("%s",g.notice.c_str());
    }
    void escapePaper(){
        // One continuous gradient. Transparent child windows let the same
        // paper show through even while their contents scroll independently.
        auto d=I::GetWindowDrawList();
        auto a=I::GetWindowPos(),size=I::GetWindowSize();
        V b{a.x+size.x,a.y+size.y};
        const auto top=I::GetColorU32(paperTop),bottom=I::GetColorU32(paperBottom);
        d->PushClipRect(a,b,false);
        d->AddRectFilledMultiColor(a,b,top,top,bottom,bottom);
        d->AddRect(a,b,I::GetColorU32(outline),0,std::max(1.f,s));
        d->PopClipRect();
    }
    void funds(Session &g,V screen){
        I::SetNextWindowPos(V(screen.x-12*s,12*s),ImGuiCond_Always,V(1,0));
        auto &b=*g.book;
        bool notice=g.failure || !g.ready() || g.sent || g.io || (g.current-g.noticeAt<5500 && !g.notice.empty());
        float extra=notice?46*s:0;
        float h=std::min(screen.y*.59f,(119+25*std::min(8,int(b.people.size())))*s+extra);
        float edge=(screen.x-std::min(screen.x*.94f,std::min(screen.x*.62f,screen.y*.90f)*1.52f))*.5f;
        float width=std::clamp(edge-20*s,205*s,292*s);
        I::SetNextWindowSize({width,compact?55*s:h});
        if(I::Begin("Player funds##dmm",nullptr,flags)){
            escapePaper();
            section("PLAYER FUNDS",ink);I::SameLine(width-42*s);
            if(action(compact?"+":"-",25*s,23*s,false))compact=!compact;
            if(compact){I::End();return;}
            rule(red);
            I::PushFont(type(),16*s);
            if(I::BeginChild("accounts",V(0,-42*s-extra))){
                for(int pass=0;pass<2;pass++)for(auto &[i,p]:b.people){
                    if((i==g.self)!=(pass==0))continue;
                    pair(p.name+(i==g.self?" (you)":""),cash(p.cash),p.cash?ink:red);
                    auto a=I::GetItemRectMin(),z=I::GetItemRectMax();
                    if(i==g.self)I::GetWindowDrawList()->AddLine({a.x,z.y+2*s},{z.x,z.y},I::GetColorU32(red),1.8f*s);
                }
            }I::EndChild();
            I::PopFont();
            I::PushFont(bold,16*s);
            if(action("Purchased Items",-1,34*s))history=!history;
            I::PopFont();
            status(g);
        }I::End();
    }
    void playerOptions(){
        I::Spacing();section("PLAYER SETTINGS",teal);rule(mint);
        if(I::BeginTable("##localDisplay",2,ImGuiTableFlags_BordersInnerV|ImGuiTableFlags_PadOuterX)){
            I::TableSetupColumn("Show",ImGuiTableColumnFlags_WidthFixed,60*s);
            I::TableSetupColumn("Setting",ImGuiTableColumnFlags_WidthStretch);
            I::TableNextRow();I::TableSetBgColor(ImGuiTableBgTarget_RowBg0,I::GetColorU32(inset));
            I::TableNextColumn();
            I::PushFont(heavy(),22*s);
            I::SetCursorPosX(I::GetCursorPosX()+12*s);
            I::Spacing();
            I::PushStyleColor(ImGuiCol_CheckMark,ink);
            I::Checkbox("##vehicleNumbers",&vehicleNumbers);
            I::PopStyleColor();I::PopFont();
            I::TableNextColumn();I::Indent(10*s);I::Spacing();
            I::PushFont(heavy(),21*s);
            I::TextWrapped("Display vehicle number above vehicle");
            I::PopFont();
            I::TextWrapped("Show Rented Items numbers above rental vehicles and loose attachments within %.12g m of you. Only you can see these tags.",rentalTagDistance);
            if(!tagsAvailable)I::TextColored(red,"Rental tags are unavailable on this build.");
            I::Spacing();I::Unindent(10*s);
            I::EndTable();
        }
        rule(line,1);
    }
    void header(const char* label,bool& open,Session* controls=nullptr,bool settings=false){
        escapePaper();
        auto a=I::GetCursorScreenPos();
        auto d=I::GetWindowDrawList();
        float w=I::GetContentRegionAvail().x;
        auto left=I::GetWindowPos(),size=I::GetWindowSize();
        d->AddRectFilled(left,{left.x+size.x,left.y+5*s},I::GetColorU32(orange));
        float extra=settings ? 193*s : 0;
        if(w>600*s+extra){
            I::PushFont(heavy(),22*s);
            d->AddText({a.x,a.y+7*s},I::GetColorU32(ink),"FORWARD STATION");
            float start=I::CalcTextSize("FORWARD STATION").x+18*s;
            I::PopFont();
            d->AddRectFilled({a.x+start,a.y+6*s},{a.x+start+2*s,a.y+31*s},I::GetColorU32(orange));
            I::PushFont(type(),19*s);
            d->AddText({a.x+start+18*s,a.y+9*s},I::GetColorU32(red),label);
            float labelEnd=start+18*s+I::CalcTextSize(label).x;
            I::PopFont();
            if(controls){
                string id=controls->contractNumber?"Contract #"+std::to_string(controls->contractNumber):"No contract";
                I::PushFont(bold,18*s);
                float x=w-61*s-extra-I::CalcTextSize(id.c_str()).x;
                if(x>labelEnd+8*s)d->AddText({a.x+x,a.y+9*s},I::GetColorU32(teal),id.c_str());
                I::PopFont();
            }
        }else{
            I::PushFont(heavy(),22*s);d->AddText({a.x,a.y+6*s},I::GetColorU32(ink),label);I::PopFont();
        }
        I::Dummy({w-45*s-extra,36*s});I::SameLine();
        if(settings){
            if(tab(playerSettings?"Back":"Player Settings",184*s,36*s,playerSettings)){
                playerSettings=!playerSettings;focus.clear();
            }
            I::SameLine();
        }
        if(closeButton(s)){open=false;admin=rules=playerSettings=false;}
        rule(ink);
    }
    void log(Session& g,V screen){
        auto &b=*g.book;
        I::SetNextWindowPos({screen.x*.5f,screen.y*.51f},ImGuiCond_Always,{.5f,.5f});
        I::SetNextWindowSize({std::min(850*s,.94f*screen.x),std::min(566*s,.82f*screen.y)});
        if(I::Begin("Purchased Items##dmm",nullptr,flags)){
            header("PURCHASED ITEMS",history);
            I::SetNextItemWidth(315*s);
            entry("##searchp","Find a player or item",filter,s);
            I::SameLine();
            if(b.priorCount)I::TextColored(soft,"%zu this job   /   %zu forwarded",b.history.size()-b.priorCount,b.priorCount);
            else I::TextColored(soft,g.inContract()?"%zu purchases in this contract":"%zu purchases this job",b.history.size());
            string f=lower(filter);
            if(I::BeginTable("ledger",b.priorCount?5:4,ImGuiTableFlags_RowBg|ImGuiTableFlags_ScrollY|ImGuiTableFlags_PadOuterX|
                         ImGuiTableFlags_BordersInnerH,V(0,-1))){
                I::TableSetupColumn("Time",ImGuiTableColumnFlags_WidthFixed,198*s);
                I::TableSetupColumn("Buyer");I::TableSetupColumn("Item",ImGuiTableColumnFlags_WidthStretch,1.3f);
                I::TableSetupColumn("Paid",ImGuiTableColumnFlags_WidthFixed,134*s);
                if(b.priorCount)I::TableSetupColumn("Job",ImGuiTableColumnFlags_WidthFixed,109*s);
                I::TableSetupScrollFreeze(0,1);I::TableHeadersRow();
                index(g,f);
                ImGuiListClipper clip;
                clip.Begin((int)match.size());
                while(clip.Step())for(int row=clip.DisplayStart;row<clip.DisplayEnd;row++){
                    auto &r=b.journal[match[match.size()-1-row]];
                    auto a=g.items.find(r.key);
                    string label=a==g.items.end()?string(r.key):a->second.title;
                    I::TableNextRow(0,30*s);
                    if(I::TableSetColumnIndex(0))I::TextUnformatted(stamp(r.when).c_str());
                    if(I::TableSetColumnIndex(1)){
                        const char* buyer=b.buyerName(r);
                        I::TextUnformatted(buyer);
                        if(I::IsItemHovered())I::SetTooltip("%s / %llu",buyer,(unsigned long long)r.user);
                    }
                    if(I::TableSetColumnIndex(2)){I::TextUnformatted(label.c_str());if(I::IsItemHovered())I::SetTooltip("%s",r.key);}
                    if(I::TableSetColumnIndex(3))I::TextColored(teal,"%s",cash(r.money).c_str());
                    if(b.priorCount && I::TableSetColumnIndex(4)){
                        bool prior=Book::inherited(r.kind);
                        I::TextColored(prior?soft:teal,"%s",prior?"Forwarded":"Current");
                        if(prior && I::IsItemHovered())I::SetTooltip("%s",r.kind==PriorDelivery?
                            "Delivered on a previous job. Receipt only.":"Already paid on a previous job.");
                    }
                }
                if(match.empty()){I::TableNextRow();I::TableSetColumnIndex(0);I::TextDisabled("%s",f.empty()?"No purchases yet":"No matches");}
                I::EndTable();
            }
        }I::End();
    }
    void loading(const char* pending,float scale,ImFont* body,ImFont* heavy){
        V screen=I::GetIO().DisplaySize;
        s=std::clamp(std::min({scale,screen.x/910,screen.y/664}),.58f,1.9f);
        bold=heavy;
        Theme theme(s);I::PushFont(body,17*s);
        I::SetNextWindowPos({screen.x*.5f,screen.y*.5f},ImGuiCond_Always,{.5f,.5f});
        I::SetNextWindowSize({std::min(540*s,.95f*screen.x),0});
        if(I::Begin("Money Matters##loading",nullptr,flags)){
            header("MONEY MATTERS",admin);
            I::TextWrapped("%s",pending);
            I::TextDisabled("Host controls will open automatically.");
            if(I::IsKeyPressed(ImGuiKey_Escape,false))admin=false;
        }I::End();
        I::PopFont();
    }
    Category page=Category::Vehicles;
    using Tab=Category;
    static constexpr const char* names[]={"Vehicles","Attachments","Trailers","Materials","Other","Mods","All"};
    static bool includes(const Item& item,Tab which){
        return item.available && (which==Tab::All || (which==Tab::Mods?item.modded:item.group==which));
    }
    static std::array<int,7> categoryCounts(const Catalog& catalog){
        std::array<int,7> counts{};
        for(auto &[k,item]:catalog){
            if(!includes(item,Tab::All))continue;
            ++counts[int(item.group)];
            ++counts[int(Tab::All)];
            if(item.modded)++counts[int(Tab::Mods)];
        }
        return counts;
    }
    bool categories(const Catalog& catalog){
        auto counts=categoryCounts(catalog);
        if(page==Tab::Other && !counts[int(Tab::Other)])page=Tab::All;
        bool changed=false;
        int n=counts[int(Tab::Other)]?7:6;
        float space=I::GetStyle().ItemSpacing.x;
        float total=I::GetContentRegionAvail().x;
        const int cols=total>n*138*s?n:(n+1)/2;
        float width=std::floor((total-(cols-1)*space)/cols);
        int i=0;
        for(Tab tab:{Tab::All,Tab::Vehicles,Tab::Attachments,Tab::Trailers,Tab::Materials,Tab::Other,Tab::Mods}){
            auto idx=int(tab);
            if(tab==Tab::Other && !counts[idx])continue;
            if(i++%cols)I::SameLine();
            string label=names[idx];
            for(char &c:label)c=char(std::toupper((unsigned char)c));
            if(this->tab(label.c_str(),width,36*s,tab==page,counts[idx])){
                page=tab;search[0]=0;focus.clear();changed=true;
            }
        }
        return changed;
    }
    vector<const Item*> matches(const Catalog& items)const{
        vector<const Item*> result;
        string query=lower(search);
        for(auto &[k,item]:items){
            if(!includes(item,page))continue;
            if(!query.empty() && lower(k+" "+item.title).find(query)==string::npos)continue;
            result.push_back(&item);
        }
        std::stable_sort(result.begin(),result.end(),[](const Item* a,const Item* b){
            if(a->group!=b->group)return a->group<b->group;
            return a->title<b->title;
        });
        return result;
    }
    template<class Draw>void tile(const Item& item,const Book& book,float width,float height,Draw& draw){
        if(itemTile(item,book,width,height,draw,selected,-1))selected=item.key;
    }
    template<class Draw>bool itemTile(const Item& item,const Book& book,float width,float height,Draw& draw,const string& choice,Cash quote){
        auto a=I::GetCursorScreenPos();
        I::PushID(item.key.c_str());
        bool clicked=I::InvisibleButton("##offer",V(width,height));
        if(I::IsItemVisible()){
            bool active=choice==item.key || clicked,hover=I::IsItemHovered();
            auto list=I::GetWindowDrawList();
            V b(a.x+width,a.y+height);
            auto bg=active?rgb(202,209,146):hover?highlight:paperTop;
            list->AddRectFilled({a.x+s,a.y+3*s},{b.x+s,b.y+3*s},IM_COL32(38,30,13,38),4*s);
            list->AddRectFilled(a,b,I::GetColorU32(bg),4*s);
            V pic(a.x,a.y),end(b.x,b.y-51*s);
            list->PushClipRect(pic,end,true);
            draw(item,list,pic,end);
            list->PopClipRect();
            if(item.modded){
                I::PushFont(type(),13*s);
                V at{a.x+7*s,a.y+7*s},size=I::CalcTextSize("MOD");
                list->AddRectFilled(at,{at.x+size.x+10*s,at.y+size.y+5*s},IM_COL32(42,35,24,240),1*s);
                list->AddText({at.x+5*s,at.y+2*s},I::GetColorU32(paperTop),"MOD");
                I::PopFont();
            }
            if(active || hover){
                list->AddRect(a,b,I::GetColorU32(active?mint:orange),4*s,2.8f*s);
            }
            float x=a.x+10*s;
            I::PushFont(bold,17*s);
            string label=item.title;
            if(I::CalcTextSize(label.c_str()).x>width-20*s){
                auto prefix=label.size();
                while(prefix && I::CalcTextSize(label.data(),label.data()+prefix).x>width-20*s-I::CalcTextSize("...").x){
                    --prefix;while(prefix && (label[prefix]&0xc0)==0x80)--prefix;
                }
                label.resize(prefix);label+="...";
            }
            list->AddText({x,b.y-46*s},I::GetColorU32(ink),label.c_str());
            I::PopFont();
            I::PushFont(type(),16*s);
            auto cost=quote>=0?quote:book.price(item);
            bool native=quote<0 && !item.autoPriced() && !item.hasDefault() && !book.hasPrice(item);
            string price=native?"Game default":cost?cash(cost):book.hasPrice(item)||!item.autoPriced()?"Off sale":"Pending";
            list->AddText({x,b.y-25*s},I::GetColorU32(native?soft:cost?teal:red),price.c_str());
            I::PopFont();
            if(hover)I::SetTooltip("%s\n%s  /  %s",item.title.c_str(),names[int(item.group)],item.key.c_str());
        }
        I::PopID();return clicked;
    }
#include "rental_ui.hpp"
    template<class Draw>void grid(Session& g,Draw& draw){
        auto rows=matches(g.items);
        if(rows.empty()){
            selected.clear();focus.clear();
            I::TextDisabled("%s",search[0]?"No matching items.":"No items in this category.");
            return;
        }
        if(std::none_of(rows.begin(),rows.end(),[&](auto p){return p->key==selected;}))
            selected=rows.front()->key;
        float avail=I::GetContentRegionAvail().x;
        int cols=std::clamp(int(avail/(182*s)),1,3);
        float w=std::floor((avail-(cols-1)*I::GetStyle().ItemSpacing.x)/cols);
        float h=std::floor(w*.52f+51*s);
        ImGuiListClipper clip;
        clip.Begin((int(rows.size())+cols-1)/cols,h+I::GetStyle().ItemSpacing.y);
        while(clip.Step())for(int y=clip.DisplayStart;y<clip.DisplayEnd;++y){
            for(int x=0;x<cols && y*cols+x<int(rows.size());++x){
                if(x)I::SameLine();
                tile(*rows[y*cols+x],*g.book,w,h,draw);
            }
        }
    }
    void ruleTimer(int64_t left){
        char clock[32];
        snprintf(clock,sizeof clock,"%02lld:%02lld:%02lld",(long long)(left/3600),
                 (long long)(left/60%60),(long long)(left%60));
        I::PushFont(type(),16*s);
        rulePair("Unlocks in",clock,red);
        I::PopFont();
    }
    bool ruleCheckbox(const char* label,bool& checked,bool editable){
        I::PushFont(bold,17*s);
        I::PushStyleColor(ImGuiCol_Border,ink);
        I::PushStyleVar(ImGuiStyleVar_FrameRounding,0.f);
        I::PushStyleVar(ImGuiStyleVar_FrameBorderSize,std::max(1.f,1.8f*s));
        I::BeginDisabled(!editable);
        const bool changed=I::Checkbox(label,&checked);
        I::EndDisabled();
        I::PopStyleVar(2);I::PopStyleColor();I::PopFont();
        return editable && changed;
    }
    void ruleToggles(Session& g){
        const auto now=g.now();
        const bool manage=g.configurable() && admin && g.ready();
        auto toggle=[&](Kind kind,const char* label){
            const bool enabled=g.book->ruleEnabled(kind);
            const auto deadline=g.book->ruleDeadline(kind);
            const auto saving=manage?g.pendingSetting(kind):nullptr;
            const bool supported=g.ruleSupported(kind);
            const auto left=enabled && deadline>now?deadline-now:0;
            bool checked=saving?saving->money!=0:enabled;
            if(ruleCheckbox(label,checked,manage && !saving && !left && (supported || enabled))){
                if(checked){
                    warningRule=kind;ruleWarning=true;warningEpoch=g.epoch;warningContract=g.contractNumber;
                }else if(!g.edit(kind,0))g.tell(reason(Busy));
            }
            if(!ruleWarning && I::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)){
                if(!manage)I::SetTooltip("Only the host can change this rule.");
                else if(left)I::SetTooltip("You can turn this off at %s (local time).",stamp(deadline).c_str());
                else if(!supported && !enabled)I::SetTooltip("%s",kind==AttachmentRule?
                    "The attachment menu could not be verified on this build.":"Vehicle positions or recovery controls could not be verified on this build.");
                else if(enabled)I::SetTooltip("%s",kind==AttachmentRule?"Turn this off to restore quick changes for everyone.":
                    kind==Spawner?"Turn this off to restore F10 spawning.":"Turning this off cancels active rescue timers.");
                else {
                    const char* help=kind==AttachmentRule?"Disables the quick attachment wheel for everyone. Bring your attachments with you.\n":
                        kind==Spawner?"Blocks F10 for everyone. The shop trailer stays available.\n":"";
                    I::SetTooltip("%s%s",help,g.settings.lockText().c_str());
                }
            }
            if(left)ruleTimer(left);
            else if(saving)I::TextDisabled("Saving...");
            else if(manage && enabled)I::TextColored(teal,"You can turn this off now.");
        };
        toggle(Spawner,"Disable F10 spawning");
        toggle(RescueRule,"No Rescue get expensive");
        toggle(AttachmentRule,"I'm Attached");
        if(!manage)return;
        if(!g.attachmentSupported)words("Attachment menu control unavailable on this build.");
        const auto pending=g.pendingSetting(Spawner);
        const bool off=pending?pending->money!=0:g.book->disableSpawner;
        if(!g.rescueSupported)words("Rescue tracking unavailable on this build.");
        if(!g.book->spawnerSerial && !pending)return;
        int guests=0,confirmed=0;
        string details;
        for(int i=1;i<slots;++i)if(g.online[i]){
            ++guests;bool ok=g.confirmed(i);confirmed+=ok;
            auto person=g.book->people.find(g.online[i]);
            auto label=person==g.book->people.end()?"Guest":person->second.name;
            details+="Slot "+std::to_string(i)+"   "+label+"   "+(ok?(off?"Blocked":"Allowed"):"Unconfirmed")+"\n";
        }
        if(guests){
            I::AlignTextToFramePadding();
            I::PushFont(bold,16*s);
            I::TextColored(guests==confirmed?teal:red,"F10   %d/%d confirmed",confirmed,guests);
            I::PopFont();
            if(I::IsItemHovered())I::SetTooltip("F10 guest confirmations\n%s",details.c_str());
        }
    }
    int fundingEdit=minFunding;
    bool fundingDragging=false;
    void fundingSlider(Session& g){
        section("FUNDING MULTIPLIER",red);rule(orange);
        auto pending=g.pendingSetting(FundingMultiplier);
        if(!fundingDragging)fundingEdit=pending?int(pending->money):g.book->fundingTenths;
        I::BeginDisabled(pending || !g.ready());
        I::PushStyleColor(ImGuiCol_SliderGrab,ink);
        I::PushStyleColor(ImGuiCol_SliderGrabActive,orange);
        I::PushStyleVar(ImGuiStyleVar_GrabMinSize,14*s);
        I::SetNextItemWidth(std::max(80*s,I::GetContentRegionAvail().x-84*s));
        bool changed=I::SliderInt("##fundingMultiplier",&fundingEdit,minFunding,maxFunding,"",
                                  ImGuiSliderFlags_NoInput|ImGuiSliderFlags_AlwaysClamp);
        bool finished=I::IsItemDeactivatedAfterEdit();
        fundingDragging=I::IsItemActive();
        auto a=I::GetItemRectMin(),b=I::GetItemRectMax();
        float half=2+std::max(14*s,(b.x-a.x-4)/41)*.5f;
        for(int i=0;i<=maxFunding-minFunding;++i){
            float x=a.x+half+(b.x-a.x-2*half)*i/(maxFunding-minFunding);
            I::GetWindowDrawList()->AddLine({x,b.y},{x,b.y+(i%10?3:6)*s},I::GetColorU32(i%10?outline:ink));
        }
        if(I::IsItemHovered())I::SetTooltip("Applies to job rewards and material sales for every player.");
        I::PopStyleVar();I::PopStyleColor(2);I::EndDisabled();
        I::SameLine();I::AlignTextToFramePadding();
        I::TextColored(teal,"%s",fundingText(fundingEdit).c_str());
        I::Dummy({0,4*s});
        // Preview a drag locally. Commit only the released tick.
        if(!pending && (finished || (changed && !fundingDragging)) &&
           fundingEdit!=g.book->fundingTenths && !g.edit(FundingMultiplier,fundingEdit))g.tell(reason(Busy));
    }
    template<class Draw>void setup(Session& g,V screen,Draw draw){
        I::SetNextWindowPos({screen.x*.5f,screen.y*.5f},ImGuiCond_Always,{.5f,.5f});
        I::SetNextWindowSize(playerSettings?V(std::min(810*s,.95f*screen.x),0):V(std::min(1220*s,.95f*screen.x),std::min(804*s,.92f*screen.y)));
        if(I::Begin("DirtTownMoneyMatters##dmm",nullptr,flags)){
            header("MONEY MATTERS",admin,&g,inGame);
            if(playerSettings){playerOptions();I::End();return;}
            if(tab("SHOP PRICES",174*s,37*s,!rules && !players)){rules=players=false;focus.clear();}
            I::SameLine();
            if(tab("FUNDING",204*s,37*s,!rules && players)){rules=false;players=true;focus.clear();}
            I::SameLine();
            if(tab("SHOP RULES",204*s,37*s,rules)){rules=true;players=false;focus.clear();}
            if(rules)rulesContent(g);
            else editContent(g,draw);
        }I::End();
    }
    template<class Draw>void editContent(Session& g,Draw draw){
        auto& b=*g.book;
        I::BeginDisabled(!g.accepting() || !g.configurable());
        bool refresh=false;
        if(!players){
            I::SameLine();
            float left=I::GetContentRegionAvail().x;
            float searchW=std::min(left,407*s);
            I::SetCursorPosX(I::GetCursorPosX()+left-searchW);
            I::SetCursorPosY(I::GetCursorPosY()+3*s);I::SetNextItemWidth(searchW);
            refresh=entry("##find","Search equipment",search,s);
            refresh=categories(g.items) || refresh;
        }
        auto w=I::GetContentRegionAvail().x;
        I::PushStyleColor(ImGuiCol_ChildBg,inset);
        I::PushStyleVar(ImGuiStyleVar_WindowPadding,V(11*s,11*s));
        I::PushStyleVar(ImGuiStyleVar_ItemSpacing,V(12*s,11*s));
        if(refresh)I::SetNextWindowScroll(V(0,0));
        if(I::BeginChild(players?"people":"items",V(w*(players?.43f:.635f),-31*s),ImGuiChildFlags_AlwaysUseWindowPadding,
                         players?0:ImGuiWindowFlags_AlwaysVerticalScrollbar)){
            if(players){
                I::PushFont(type(),16*s);pair("PLAYER","STARTING FUNDS",soft);I::PopFont();
                rule(ink,1);
                auto person=[&](Id i,const string& name,Cash starting){
                    I::PushID(std::to_string(i).c_str());
                    V a=I::GetCursorScreenPos();
                    float full=I::GetContentRegionAvail().x;
                    if(I::Selectable("##name",player==i,0,V(0,33*s)))player=i;
                    auto list=I::GetWindowDrawList();
                    I::PushFont(type(),17*s);
                    string value=cash(starting);
                    float x=a.x+full-8*s-I::CalcTextSize(value.c_str()).x;
                    list->AddText({x,a.y+7*s},I::GetColorU32(teal),value.c_str());I::PopFont();
                    list->PushClipRect(a,{x-12*s,a.y+32*s},true);
                    if(b.held.count(i))list->AddText({a.x+5*s,a.y+7*s},I::GetColorU32(red),"!");
                    list->AddText({a.x+(b.held.count(i)?20:7)*s,a.y+7*s},I::GetColorU32(ink),name.c_str());
                    list->PopClipRect();
                    if(i && I::IsItemHovered())I::SetTooltip("%s  /  %llu",name.c_str(),(unsigned long long)i);
                    I::PopID();
                };
                person(0,"New players",g.settings.startMax);
                I::Separator();
                for(auto &[i,p]:b.people)person(i,p.name,p.start);
            }else grid(g,draw);
        }I::EndChild();I::PopStyleVar(2);I::PopStyleColor();
        I::SameLine();
        if(I::BeginChild(players?"fundsEditor":"priceEditor",V(0,-31*s),ImGuiChildFlags_Borders)){
            if(players){
                fundingSlider(g);
                section("STARTING FUNDS",red);rule(orange);
                auto pending=g.pendingSetting(Forward);
                bool forward=pending?pending->money!=0:g.forwardEnabled();
                I::PushFont(bold,17*s);
                I::PushStyleColor(ImGuiCol_Border,ink);
                I::PushStyleVar(ImGuiStyleVar_FrameRounding,0.f);
                I::PushStyleVar(ImGuiStyleVar_FrameBorderSize,std::max(1.f,1.8f*s));
                I::BeginDisabled(pending!=nullptr);
                if(I::Checkbox("Forward Funds to Next Job",&forward) && !g.edit(Forward,forward?1:0))g.tell(reason(Busy));
                I::EndDisabled();I::PopStyleVar(2);I::PopStyleColor();I::PopFont();
                if(g.inContract())words(forward?"Balances and equipment unlocks carry over.":
                    "Each new job resets balances to starting funds and clears equipment unlocks.");
                // Local balance protection is independent of objective completion.
                if(!g.profileSupported)I::TextColored(red,"Local balance protection unavailable");
                I::Separator();
                auto it=b.people.find(player);
                if(it==b.people.end())player=0;
                if(player){
                    auto &p=it->second;
                    title(p.name.c_str());pair("Current balance",cash(p.cash));pair("Starting funds",cash(p.start));
                    pair("Equipment unlocked",std::to_string(p.owns.size()));I::Separator();
                    pair("Steam ID",std::to_string(player));
                    if(b.carried.count(player))I::TextWrapped("Forwarded %s from %s.",cash(b.carried.at(player)).c_str(),b.sourceMap.c_str());
                    I::Spacing();
                    if(g.startingFundsLocked(player)){
                        section("STARTING FUNDS LOCKED",red);
                        words("This player made their first purchase on this map. As host, you can no longer edit their starting funds.");
                    }else{
                        section("CHANGE STARTING FUNDS",ink);
                        words("Set up to "+cash(g.settings.startMax)+" before this player makes their first purchase on this map.");
                        field(g,std::max<Cash>(0,p.start),Start,std::to_string(player),player);
                    }
                    if(b.held.count(player)){
                        I::Separator();auto &r=b.held.at(player);
                        I::TextColored(red,"Review delivery");
                        I::TextWrapped("%s  /  %s. Check the station before continuing.",r.key,cash(r.money).c_str());
                        I::BeginDisabled(bool(g.io) || !g.todo.empty());
                        if(action("Delivered",130*s,33*s))g.resolve(player,true);
                        I::SameLine();if(action("Refund",115*s,33*s,false))g.resolve(player,false);
                        I::EndDisabled();
                    }
                }else{
                    title("New players");pair("Starting funds",cash(g.settings.startMax));I::Separator();
                    if(g.contractNumber || b.stage)words("New operators start with "+cash(g.settings.startMax)+".");
                    else words("Each player starts with "+cash(g.settings.startMax)+" unless your previous map forwarded a balance for their Steam ID.");
                    if(!launchMap.empty() || !b.mapName.empty()){
                        I::Spacing();section(launchMap.empty()?"CURRENT MAP":"LAUNCH MAP",ink);
                        words(launchMap.empty()?b.mapName:launchMap);
                    }
                    if(!b.sourceMap.empty()){I::Spacing();section("FORWARDED FROM",ink);I::TextWrapped("%s",b.sourceMap.c_str());}
                    I::Spacing();words("Select a player to view their Steam ID. Starting funds lock after their first purchase on this map.");
                    if(!b.held.empty())words("Select the player to review an interrupted delivery.");
                }
            }else if(g.items.count(selected) && g.items.at(selected).available){
                auto& item=g.items.at(selected);
                string what=string("THE SHOP   /   ")+names[int(item.group)];
                for(char &c:what)c=char(std::toupper((unsigned char)c));
                section(what.c_str());rule(mint);
                auto pos=I::GetCursorScreenPos();
                V size{I::GetContentRegionAvail().x,202*s};I::Dummy(size);
                V end{pos.x+size.x,pos.y+size.y};
                I::GetWindowDrawList()->AddRectFilled(pos,end,I::GetColorU32(inset),5*s);
                draw(item,I::GetWindowDrawList(),pos,end);
                I::PushFont(heavy(),24*s);I::TextWrapped("%s",item.title.c_str());I::PopFont();
                if(I::IsItemHovered())I::SetTooltip("%s",item.key.c_str());
                const auto automatic=g.automatic.find(selected);
                Cash amountNow=b.price(item);
                bool waiting=item.autoPriced() && !b.hasPrice(item) && !amountNow;
                bool native=!item.autoPriced() && !item.hasDefault() && !b.hasPrice(item);
                if(native)I::TextDisabled("No game price. Set a price to list this item.");
                else if(waiting)I::TextDisabled("Calculating price...");
                else if(!amountNow)I::TextColored(red,"Off sale. Set a price to list this item.");
                else I::TextDisabled("%s",item.supply()?"One delivery per purchase":"Only the buyer can spawn this item.");
                rule(line,1);
                I::PushFont(type(),18*s);
                const char* priceLabel=!b.hasPrice(item)?(item.preset()?"Default price":"Current price"):b.generated.count(selected)?"Automatic price":"Host price";
                pair(priceLabel,native?"Game default":waiting?"...":cash(amountNow),native?soft:amountNow?teal:red);I::PopFont();
                I::Dummy({0,2*s});
                I::PushFont(type(),16*s);
                pair("NEW PRICE","Max "+cash(g.settings.priceMax),soft,ink);
                I::PopFont();
                if(waiting)focus.clear();
                I::BeginDisabled(waiting);
                field(g,amountNow,Price,"item/"+selected,0,selected);
                I::EndDisabled();
                if(!item.autoPriced()){
                    string caption=item.preset()?"Restore default":"Restore game default";
                    if(item.hasDefault())caption+="   "+cash(item.defaultPrice(g.settings.priceMax));
                    I::BeginDisabled(!g.ready() || bool(g.io) || !b.hasPrice(item));
                    if(action(caption.c_str(),-1,34*s,false) && g.restoreGame(selected))
                        put(amount,amountText(item.defaultPrice(g.settings.priceMax)));
                    I::EndDisabled();
                    I::TextDisabled("Automatic pricing is off for this item.");
                }else if(automatic!=g.automatic.end()){
                    auto& q=automatic->second;
                    auto caption=string("Use automatic price   ")+cash(q.price);
                    I::BeginDisabled(!g.ready() || bool(g.io));
                    if(action(caption.c_str(),-1,34*s,false) && g.restoreAutomatic(selected))
                        put(amount,amountText(q.price));
                    I::EndDisabled();
                    const auto& m=q.spec;
                    const char* source=m.massRead && m.sizeRead?"Measured":m.massRead||m.sizeRead?"Partly estimated":"Estimated";
                    I::PushFont(type(),14*s);
                    string details=string(source)+"   "+amountText(Cash(std::llround(m.kg))*100)+" kg";
                    lineText(details,I::GetContentRegionAvail().x,soft);
                    auto dim=[](double n){return amountText(Cash(std::llround(n*100)));};
                    lineText(dim(m.length)+" x "+dim(m.width)+" x "+dim(m.height)+" m",I::GetContentRegionAvail().x,soft);
                    I::PopFont();
                }
            }else I::TextWrapped("Choose an item to set its price.");
        }I::EndChild();
        I::EndDisabled();
        if(!players){
            I::PushFont(bold,17*s);
            I::TextUnformatted("Set $0 to remove an item from SHOP.");
            I::PopFont();I::SameLine(0,25*s);
        }
        if(!g.configurable())I::TextDisabled("Choose a contract on the main menu.");
        else status(g);
    }
    // ImGui normally allows character breaks in long words and after
    // punctuation. Measure the actual font and insert breaks only at spaces.
    static string wrapWords(const string& text,float width){
        string result;
        size_t start=0;
        while(start<text.size()){
            size_t at=start,accepted=start;
            while(at<text.size() && text[at]!='\n'){
                // Measure Steam ID and its trailing punctuation as one unit.
                auto end=text.find_first_of(" \n",text.compare(at,8,"Steam ID")==0 ? at+8 : at);
                if(end==string::npos)end=text.size();
                if(accepted>start && I::CalcTextSize(text.data()+start,text.data()+end).x>width)break;
                accepted=end;
                if(end==text.size() || text[end]=='\n')break;
                at=end+1;
            }
            result.append(text,start,accepted-start);
            if(accepted==text.size())break;
            result+='\n';start=accepted+1;
        }
        return result;
    }
    static void paragraph(const string& text,float scale){
        string lines=wrapWords(text,std::max(1.f,I::GetContentRegionAvail().x-3*scale));
        I::PushTextWrapPos(-1.f);
        I::TextUnformatted(lines.data(),lines.data()+lines.size());
        I::PopTextWrapPos();
    }
    void words(const string& text){paragraph(text,s);}
    void rulePair(const string& label,const string& value,Color color=teal){
        if(I::CalcTextSize(label.c_str()).x+I::CalcTextSize(value.c_str()).x+14*s<=I::GetContentRegionAvail().x){
            pair(label,value,color);return;
        }
        words(label);
        I::PushStyleColor(ImGuiCol_Text,color);words(value);I::PopStyleColor();
    }
    // Main-menu task counts describe the selected launch map. They must
    // never be used to certify live completion or change the ledger.
    string launchMap,launchObjectives;
    string objectiveText(const Session& g)const{
        if(!launchObjectives.empty())return launchObjectives;
        const Book& b=*g.book;
        if(!g.verifiedObjectives())return "Unverified";
        return std::to_string(b.done())+" / "+std::to_string(b.tasks());
    }
    void guestRules(Session& g,V screen){
        I::SetNextWindowPos({screen.x*.5f,screen.y*.5f},ImGuiCond_Always,{.5f,.5f});
        I::SetNextWindowSize(playerSettings?V(std::min(810*s,.95f*screen.x),0):V(std::min(976*s,.95f*screen.x),std::min(674*s,.92f*screen.y)));
        if(I::Begin("Shop Rules##dtmm",nullptr,flags)){
            header("SHOP RULES",rules,nullptr,inGame);
            if(playerSettings)playerOptions();else rulesContent(g);
        }I::End();
    }
    void rulesContent(Session& g){
        auto& b=*g.book;
        I::PushStyleColor(ImGuiCol_ChildBg,inset);
        if(I::BeginChild("MapRules",{std::min(302*s,I::GetContentRegionAvail().x*.35f),0},ImGuiChildFlags_Borders,ImGuiWindowFlags_HorizontalScrollbar)){
            section(launchMap.empty()?"CURRENT MAP":"LAUNCH MAP",red);rule(ink,1);
            I::PushFont(heavy(),21*s);
            words(g.unconfirmedGuest()?"Regular Dirt Town":!g.ready()?"Syncing with host":!launchMap.empty()?launchMap:b.mapName.empty()?"Current job":b.mapName);
            I::PopFont();I::Spacing();
            if(g.unconfirmedGuest() || (g.ready() && !g.armed())){
                section("MONEY MATTERS OFF",soft);
                words("Dirt Town's normal shop and spawning rules apply. The saved rules on the right are inactive.");
                if(g.host && admin)words("Enable Money Matters and select a contract on the main menu.");
            }else if(g.ready()){
                ruleToggles(g);
                I::Spacing();section("NEXT JOB",red);rule(ink,1);
                if(!g.host){
                    bool forward=g.forwardEnabled();
                    ruleCheckbox("Forward funds",forward,false);
                }else if(g.inContract())rulePair("Forward funds",b.contractForward?"On":"Off");
                else rulePair("Forward funds",!g.verifiedObjectives()?"Unavailable":b.forward?"On":"Off");
                rulePair("Objectives",objectiveText(g));
                if(g.inContract())words(b.contractForward?"Your balance and equipment unlocks carry over to the next map.":
                    "You start each new job with your starting funds and no equipment unlocks.");
                else if(!g.verifiedObjectives())words("Objectives unverified. No purchases transfer. Everyone starts with "+cash(g.settings.startMax)+".");
                else if(b.eligible())words("All objectives complete. Each returning player keeps their funds and purchases.");
                else if(!b.forward)words("Forwarding is off. No purchases transfer. Everyone starts with "+cash(g.settings.startMax)+".");
                else words("Finish all objectives to keep funds and purchases. Otherwise everyone starts with "+cash(g.settings.startMax)+".");
                I::Spacing();section("YOUR ACCOUNT",red);rule(ink,1);
                rulePair("Funding multiplier",fundingText(b.fundingTenths));
                rulePair("Starting funds",cash(b.people.at(g.self).start));
                rulePair("Current funds",cash(b.balance(g.self)));
                if(!g.profileSupported)I::TextColored(red,"Local balance protection unavailable");
            }else words("Map settings and your balance appear when the host finishes syncing.");
        }I::EndChild();I::PopStyleColor();I::SameLine();
        if(I::BeginChild("RulesText",{0,0},ImGuiChildFlags_Borders,ImGuiWindowFlags_HorizontalScrollbar)){
            auto guide=[&](const char* label,const string& text){
                section(label);rule(orange,1);words(text);
            };
            guide("AT THE SHOP TRAILER","SHOP hides $0 items. Player Funds shows all balances. Purchased Items lists each buyer, item, price and time.");
            if(g.inContract()){
                guide("MAP EQUIPMENT","Solo play leaves all map equipment in place.");
                words("In multiplayer, the pickup truck, Forward Station trailer, loose attachments and special equipment such as conveyors, feeders, crushers and screeners stay. You keep equipment you spawn.");
                words("Other map vehicles and trailers stay only while an unfinished task requires them. A Find task can require every vehicle of one type.");
                words("In multiplayer, map-supplied dozers, excavators and articulated haulers are removed even if a job names one. This can make that job impossible to finish.");
            }
            guide("BUYING AND SPAWNING","Only the buyer pays and can spawn the equipment. Everyone can use it once spawned. Materials are single deliveries. Refused deliveries are refunded.");
            if(g.inContract())guide("VEHICLE RENTALS","Anyone can add to the pool, rent or spawn. You can donate up to your current balance. Rentals cost 50% plus 5 percentage points per extra player. Additional copies cost 25% less. Near Forward Station rents a loose tool on its own timer. Choose a ready machine to use its timer instead. Mounted tools appear under their current machine. Detach a tool to move it separately. Despawn stores it at the station. Spawn delivers it loose there. A normal Despawn keeps the clock running. The rescue rule hides Respawn and charges rental recoveries to the pool, even below zero. At "+timeLabel(g.settings.rentalSeconds)+" of use, the driver steps out and the rental returns.");
            guide("I'M ATTACHED","When enabled, the host and all guests must bring their attachments to the job. The quick attachment wheel is disabled. Use the attachment lock to pick up or release equipment.");
            guide("PLAYER FUNDS","You start with "+cash(g.settings.startMax)+" or your forwarded balance. The host can set up to "+cash(g.settings.startMax)+" until your first purchase on this map. At completion, the crew splits the job reward equally. Each player gets a 10% bonus on their share. The funding multiplier applies to jobs and material sales.");
            guide("NO RESCUE GET EXPENSIVE","Flooding and rollovers start a 15-minute timer. If a wheel is off the ground and you spin without progress for 3 seconds, you have 15 seconds to regain contact or move 3 m before the timer starts. Over 200,000 kg gets 30 minutes. Clear the flooded engine even if the vehicle is upright. Flooding and tipping share one timer and one fee. For personal vehicles, the original driver pays "+cash(rescueFee)+" at expiry or accepts the fee to recover early. For rentals, the Rental Money Pool pays the fee, even if it goes negative. Any operator can confirm an early rental recovery.");
            if(g.inContract())guide("NEXT JOB","Forward Funds to Next Job carries your balance and equipment unlocks to the next map. With it off, you start each new job with your starting funds and must buy equipment again. Leaving restores your regular Dirt Town balance.");
            else guide("NEXT JOB","Complete every objective with Forward Funds to Next Job enabled. On the next job with this host, your Steam ID keeps your funds and purchased equipment. Materials are delivered only once.");
            guide("PRICES AND SAVES","Modded vehicle prices use size and weight. Host prices take priority. The shop limit is "+cash(g.settings.priceMax)+" per item.");
            guide("F2 AND F10","F2 opens Shop Rules for guests and controls for the host. Disabling F10 blocks the shortcut for everyone. You can still spawn purchased equipment at the shop trailer. Each rule has its own timer. "+g.settings.lockText());
        }I::EndChild();
    }
    bool recoveryPopup=false,ruleWarning=false,versionPopup=false;
    Id warningEpoch=0;
    Kind warningRule=RescueRule;
    unsigned warningContract=0;
    static constexpr char warningId[]="Confirm shop rule##dtmm";
    static constexpr auto panel=rgb(37,40,39),light=rgb(250,246,231),muted=rgb(211,214,204);
    static constexpr auto amber=rgb(255,209,77),warm=rgb(255,150,86),edge=rgb(108,112,103);
    // Use the same game-style controls and modal behavior for all warnings.
    template<class Content> bool modalDialog(const char* id,bool show,V screen,Content content){
        if(show && !I::IsPopupOpen(id))I::OpenPopup(id);
        if(!I::IsPopupOpen(id))return false;
        I::SetNextWindowPos({screen.x*.5f,screen.y*.5f},ImGuiCond_Always,{.5f,.5f});
        I::SetNextWindowSize({std::min(558*s,.94f*screen.x),0});
        I::PushStyleColor(ImGuiCol_PopupBg,panel);
        I::PushStyleColor(ImGuiCol_WindowBg,panel);
        I::PushStyleColor(ImGuiCol_Text,light);
        I::PushStyleColor(ImGuiCol_Separator,edge);
        I::PushStyleColor(ImGuiCol_Border,muted);
        I::PushStyleColor(ImGuiCol_FrameBg,rgb(54,58,56));
        I::PushStyleColor(ImGuiCol_FrameBgHovered,rgb(85,87,77));
        I::PushStyleColor(ImGuiCol_FrameBgActive,rgb(102,91,56));
        I::PushStyleColor(ImGuiCol_CheckboxSelectedBg,amber);
        I::PushStyleColor(ImGuiCol_ModalWindowDimBg,Color(0.025f,0.029f,0.03f,.56f));
        auto button=[&](const char* label,float width,bool primary,bool enabled){
            auto bg=primary && enabled?amber:rgb(57,61,58);
            I::PushStyleColor(ImGuiCol_Button,bg);
            I::PushStyleColor(ImGuiCol_ButtonHovered,primary?rgb(255,222,124):rgb(85,90,86));
            I::PushStyleColor(ImGuiCol_ButtonActive,primary?rgb(224,164,43):rgb(101,106,97));
            I::PushStyleColor(ImGuiCol_Text,primary && enabled?ink:light);
            I::PushStyleColor(ImGuiCol_Border,primary && enabled?amber:edge);
            I::PushFont(heavy(),16*s);
            bool pressed=I::Button(label,{width,40*s});
            I::PopFont();I::PopStyleColor(5);
            return pressed;
        };
        bool open=true;
        if(I::BeginPopupModal(id,nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
            ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoDocking)){
            if(!show || content(button)){I::CloseCurrentPopup();open=false;}
            I::EndPopup();
        }
        I::PopStyleColor(10);
        return open;
    }
    static constexpr char versionId[]="Money Matters version##dtmm";
    void versionSheet(Session& g,V screen,bool show){
        versionPopup=modalDialog(versionId,show && g.versionPrompt(),screen,[&](auto button){
            title("MONEY MATTERS");
            rule(orange);
            words("Your Money Matters version differs from the host's version.");
            I::PushFont(heavy(),18*s);
            I::TextColored(amber,"HOST: Version %s",g.hostVersion.text().c_str());
            I::Text("Yours: Version %s",g.version.text().c_str());
            I::PopFont();
            rule(edge,1);
            words("You will be removed from the game, please update.");
            if(!button("OK",I::GetContentRegionAvail().x,true,true))return false;
            g.versionAccepted=true;g.lastTry=0;
            return true;
        });
    }
    void ruleSheet(Session& g,V screen){
        const bool rescue=warningRule==RescueRule,attached=warningRule==AttachmentRule;
        const bool active=ruleWarning && warningEpoch==g.epoch && warningContract==g.contractNumber &&
            rules && admin && g.configurable() && g.ready() && g.accepting() &&
            g.ruleSupported(warningRule) && !g.book->ruleEnabled(warningRule) &&
            !g.pendingSetting(warningRule) && !g.recovery.serial;
        ruleWarning=modalDialog(warningId,active,screen,[&](auto button){
            title(attached?"I'M ATTACHED":rescue?"NO RESCUE GET EXPENSIVE":"DISABLE F10 SPAWNING");
            rule(orange);
            I::PushFont(bold,19*s);
            I::PushStyleColor(ImGuiCol_Text,amber);
            words(g.settings.lockText());
            I::PopStyleColor();
            I::PopFont();
            if(attached){
                words("This disables the quick attachment wheel for everyone. Bring your attachments to the job and use the attachment lock to pick them up or release them.");
                words("The lock applies only to this contract. Time away counts toward any lock.");
            }else if(rescue){
                words("Rescue fees cover tipped, flooded and stuck vehicles on this contract. Other contracts and saves are unaffected.");
                rule(edge,1);
                I::PushFont(type(),18*s);
                pair("Recovery fee",cash(rescueFee),warm,light);
                I::PopFont();
            }else{
                words("This blocks F10 for the host and all guests. You can still spawn your equipment at the Forward Station.");
                words("Money Matters stays on for this contract only. Time away counts toward any lock. Other contracts and saves are unaffected.");
            }
            rule(edge,1);
            float half=(I::GetContentRegionAvail().x-I::GetStyle().ItemSpacing.x)*.5f;
            bool cancel=button("CANCEL",half,false,true) || I::IsKeyPressed(ImGuiKey_Escape,false);
            I::SameLine();
            bool enable=button(attached?"ENABLE I'M ATTACHED":rescue?"ENABLE RESCUE FEES":"DISABLE F10",half,true,true);
            if(cancel)return true;
            if(enable && !g.edit(warningRule,1))g.tell(reason(Busy));
            return enable;
        });
    }
    void recoverySheet(Session& g,V screen){
        auto& pending=g.recovery;
        auto t=g.incident();
        recoveryPopup=modalDialog("Vehicle recovery##dtmm",t!=nullptr,screen,[&](auto button){
            bool close=false;
            auto lease=g.book->leaseFor(t->key);
            bool mine=t->user==g.self || (pending.lease && pending.lease==lease);
            bool waiting=pending.submitted!=0;
            int left=int(std::clamp<int64_t>(t->when+t->money-g.now(),0,t->money));
            char clock[16];snprintf(clock,sizeof clock,"%02d:%02d",left/60,left%60);
            auto fee=cash(rescueFee);
            if(!strcmp(t->name,"flooded"))title(pending.despawn?"DESPAWN FLOODED VEHICLE?":"RESPAWN FLOODED VEHICLE?");
            else title(pending.despawn?"DESPAWN VEHICLE?":"RESPAWN VEHICLE?");
            rule(orange);
            string label=pending.key;
            auto split=label.rfind('_');
            auto model=g.items.find(label);
            if(model!=g.items.end())label=model->second.title;
            else if(split!=string::npos && split+1<label.size() && label.find_first_not_of("0123456789",split+1)==string::npos){
                auto base=g.items.find(label.substr(0,split));
                if(base!=g.items.end())label=base->second.title+"  #"+label.substr(split+1);
            }
            if(lease){
                const auto& key=g.book->leases.at(lease).model;
                auto item=g.items.find(key);
                label=(item!=g.items.end()?item->second.title:key)+"  "+rentalNumber(lease);
            }
            lineText(label,I::GetContentRegionAvail().x,muted);
            I::PushFont(type(),20*s);
            pair("Time left to recover",clock,left>60?amber:warm,light);
            pair("Recovery fee",fee,warm,light);
            if(lease){
                auto after=g.book->pool-rescueFee;
                pair("Rental Money Pool after fee",cash(after),after<0?warm:amber,light);
            }
            I::PopFont();
            I::Separator();
            if(waiting || !left){
                words(waiting?"Waiting for the host to save the recovery fee.":"Time is up. Waiting for the host to confirm the result.");
            }else if(mine){
                if(lease)words("If you "+string(pending.verb())+" now, the Rental Money Pool will pay "+fee+". The pool can go negative.");
                else words("If you "+string(pending.verb())+" now, you will be charged "+fee+". Recover the vehicle yourself before time runs out to avoid the fee.");
                I::PushStyleColor(ImGuiCol_CheckMark,ink);
                I::Checkbox(("I accept the "+fee+" recovery fee").c_str(),&pending.checked);
                I::PopStyleColor();
            }else{
                words("Only the original driver can accept the recovery fee. You can still help recover this vehicle.");
                lineText(g.book->people.at(t->user).name,I::GetContentRegionAvail().x,amber);
            }
            if(!waiting){
                rule(edge,1);
                bool canAct=mine && left;
                float width=I::GetContentRegionAvail().x;
                float half=(width-I::GetStyle().ItemSpacing.x)*.5f;
                close=button("CANCEL",canAct?half:width,false,true) || I::IsKeyPressed(ImGuiKey_Escape,false);
                if(canAct){
                    I::SameLine();
                    bool enabled=pending.checked && g.ready() && !close;
                    I::BeginDisabled(!enabled);
                    bool pressed=button(pending.despawn?"DESPAWN":"RESPAWN",half,true,enabled);
                    I::EndDisabled();
                    if(pressed && enabled && g.confirmRecovery() && !pending.serial)close=true;
                }
            }
            if(close)pending={};
            return close;
        });
        if(!t)pending={};
    }
    // Draw directly onto the HUD. This pass never creates an input window
    // or takes mouse or keyboard focus, even with every menu closed.
    float kickBanner(const Session& g,V screen,float available){
        if(!g.host || !g.armed()){kickNotices.clear();return 0;}
        if(!kickNotices.empty() && kickNotices.front().until && g.current>=kickNotices.front().until)
            kickNotices.pop_front();
        if(kickNotices.empty())return 0;
        auto& notice=kickNotices.front();
        if(!notice.until)notice.until=g.current+5000;
        const float fontSize=21*s,pad=16*s,wrap=std::max(1.f,available-4*pad);
        auto font=bold?bold:I::GetFont();
        auto size=font->CalcTextSizeA(fontSize,FLT_MAX,wrap,notice.text.c_str());
        const float x=std::min((screen.x-size.x)*.5f,available-size.x-pad),y=9*s;
        auto list=I::GetForegroundDrawList();
        list->AddRectFilled({x-pad,y},{x+size.x+pad,y+size.y+20*s},IM_COL32_BLACK);
        list->AddText(font,fontSize,{x,y+10*s},IM_COL32_WHITE,notice.text.c_str(),nullptr,wrap);
        return size.y+26*s;
    }
    void countdowns(const Session& g,V screen,float offset,float available){
        if(g.book->incidents.empty())return;
        const auto now=g.now();
        auto list=I::GetForegroundDrawList();
        auto font=heavy();
        int count=0;
        for(const auto& [k,t]:g.book->incidents)count+=t.kind==Overturn;
        if(!count)return;
        int cols=std::clamp(int((available-12)/(310*s)),1,std::min(4,count));
        float w=std::min(340*s,(available-12)/cols),h=36*s;
        int maxRows=std::max(1,int(screen.y*.30f/h)),n=0;
        auto cell=[&](const char* title,const char* time,bool urgent){
            int row=n/cols,col=n%cols;
            float rowWidth=std::min(cols,count-row*cols)*w;
            float x=std::min((screen.x-rowWidth)*.5f,available-rowWidth)+col*w,y=9*s+offset+row*h;
            list->AddRectFilled({x+2*s,y},{x+w-2*s,y+h-3*s},IM_COL32(38,43,45,236),3*s);
            list->AddRectFilled({x+2*s,y},{x+6*s,y+h-3*s},urgent?IM_COL32(246,88,36,255):IM_COL32(248,192,38,255));
            list->PushClipRect({x+12*s,y},{x+w-78*s,y+h},true);
            list->AddText(font,17*s,{x+13*s,y+8*s},IM_COL32(255,250,236,255),title);
            list->PopClipRect();
            list->AddText(font,20*s,{x+w-71*s,y+6*s},urgent?IM_COL32(255,144,96,255):IM_COL32(255,210,64,255),time);
            ++n;
        };
        for(int mine=1;mine>=0;--mine)for(const auto& [key,t]:g.book->incidents){
            if(t.kind!=Overturn || (t.user==g.self)!=bool(mine))continue;
            if(n==cols*maxRows-1 && count>n+1){
                char extra[48];snprintf(extra,sizeof extra,"+ %d more rescues",count-n);cell(extra,"",false);return;
            }
            bool grace=!strncmp(t.name,"stuck ",6) && t.when>now;
            int left=grace?int(std::min<int64_t>(15,t.when-now)):int(std::clamp<int64_t>(t.when+t.money-now,0,t.money));
            char clock[12],title[240];
            snprintf(clock,sizeof clock,"%02d:%02d",left/60,left%60);
            const char* cause=!strncmp(t.name,"stuck ",6)?"STUCK":!strcmp(t.name,"flooded")?"FLOODED":"TIPPED";
            snprintf(title,sizeof title,"%s   %s   /   %s",cause,t.user==g.self?"You":g.book->people.at(t.user).name.c_str(),key.c_str());
            if(grace)snprintf(title,sizeof title,"%s  /  Regain grip or move 3 m",t.user==g.self?"You":g.book->people.at(t.user).name.c_str());
            if(auto id=g.book->leaseFor(key)){
                snprintf(title,sizeof title,"%s   /   Rental #%u",grace?"Regain grip or move 3 m":cause,id);
            }
            cell(title,clock,left<=60);
        }
    }
    template<class Draw> void frame(Session& g,bool station,float scale,ImFont* body,ImFont* heavy,Draw draw){
        V screen=I::GetIO().DisplaySize;
        if(screen.x<480 || screen.y<320)return;
        s=std::clamp(std::min({scale,screen.x/910,screen.y/664}),.58f,1.9f);bold=heavy;
        if(g.mismatch()){
            closeRental();admin=rules=history=false;
            Theme theme(s);I::PushFont(body,17*s);
            versionSheet(g,screen,true);
            I::PopFont();return;
        }
        if(!g.host)admin=false;
        if(rules && !admin)s=std::clamp(std::min({scale,screen.x/1040,screen.y/740}),.58f,1.9f);
        else if(admin)s=std::clamp(std::min({scale,screen.x/1290,screen.y/881}),.58f,1.9f);
        station=station && g.armed();
        if(!station || admin || rules)history=false;
        if(!station)compact=false;
        float available=drivingTime(g,screen,scale);
        if(!station || rules || admin || (g.recovery.serial && !g.recovery.lease))closeRental();
        // The rental ticket is rendered inside the native board pass.
        float reserved=kickBanner(g,screen,available);
        if(g.ready() && g.rescueActive())countdowns(g,screen,reserved,available);
        if(g.recovery.serial || recoveryPopup){
            Theme theme(s);I::PushFont(body,17*s);
            if(ruleWarning){ruleWarning=false;ruleSheet(g,screen);}
            recoverySheet(g,screen);
            I::PopFont();return;
        }
        if(!station && !admin && !rules && !ruleWarning)return;
        Theme theme(s);I::PushFont(body,17*s);
        if(!ruleWarning && I::IsKeyPressed(ImGuiKey_Escape,false)){if(playerSettings)playerSettings=false;else if(rules || admin)rules=admin=false;else history=false;}
        if(admin)setup(g,screen,draw);
        else if(rules)guestRules(g,screen);
        else if(station && !rentalPage){funds(g,screen);if(history)log(g,screen);}
        if(ruleWarning || I::IsPopupOpen(warningId))ruleSheet(g,screen);
        I::PopFont();
    }
};
}
}
