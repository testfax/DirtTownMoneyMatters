#pragma once
#include "contracts.hpp"
#include "ui.hpp"
#include "imgui_internal.h"

namespace money::contract {
namespace I=ImGui;
using V=ImVec2;
using C=ImU32;
// Site Register and the More Options slip share these four calls. The
// size argument of the game's row helper is an ImVec2 by value (Win64).
struct MenuControls {
    using Position=void(*)(const V&);
    using Begin=bool(*)(const char*,const V&,ImGuiChildFlags,ImGuiWindowFlags);
    using End=void(*)();
    using Row=bool(*)(const char*,uint64_t,bool*,unsigned);
    Position position=I::SetCursorScreenPos;
    Begin begin=I::BeginChild;
    End end=I::EndChild;
    Row row=nullptr;
};
struct Sheet {
    // The game scales its register in units of screen height. Fit narrower
    // windows as well and keep both panels clear of the Job Ticket.
    float s=1;
    V origin{};
    ImFont *bold=nullptr,*regular=nullptr,*mono=nullptr;
    bool muted=false,configure=false,closeRequested=false;
    bool (*loadCatalog)(Catalog&)=nullptr;
    static constexpr C dark=IM_COL32(47,38,23,255),quiet=IM_COL32(102,87,63,255),
        red=IM_COL32(158,57,38,255),paper=IM_COL32(249,241,213,255),
        faint=IM_COL32(113,113,113,255),gold=IM_COL32(245,202,85,255);
    static constexpr float W=708,H=858;
    void geometry(V screen){
        s=std::min(screen.y/1152.f,screen.x/1580.f);
        float right=screen.x*.965f-487*s;
        // Use the actual register child when present (including UI scaling).
        for(auto w:I::GetCurrentContext()->Windows){
            if(w->Active && w->Pos.x>screen.x*.5f && !strncmp(w->Name,"start screen/register_",22)){
                right=std::min(right,w->Pos.x-45*s);break;
            }
        }
        s=std::min(s,(right-8)/W);
        origin={std::floor(right-W*s),std::floor(7*s)};
    }
    V point(float x,float y)const{return {origin.x+x*s,origin.y+y*s};}
    MenuControls controls;
    // Just as for "register" and "chit", let the start screen own this
    // child, its focus, its clipping and its draw list. Preserve the parent
    // line and pending layout data for the game's following menu items.
    struct Scope {
        ImGuiContext& ctx=*I::GetCurrentContext();
        ImGuiWindowTempData& dc=ctx.CurrentWindow->DC;
        ImGuiLastItemData last=ctx.LastItemData;
        ImGuiNextItemData item=ctx.NextItemData;
        ImGuiNextWindowData window=ctx.NextWindowData;
        V cursor=dc.CursorPos,previous=dc.CursorPosPrevLine,maximum=dc.CursorMaxPos;
        V line=dc.CurrLineSize,prior=dc.PrevLineSize;
        float base=dc.CurrLineTextBaseOffset,prevBase=dc.PrevLineTextBaseOffset;
        bool same=dc.IsSameLine,positioned=dc.IsSetPos;
        MenuControls::End endChild;
        bool show;
        explicit Scope(Sheet& sheet,bool tab=false):endChild(sheet.controls.end){
            ctx.NextItemData.ClearFlags();ctx.NextWindowData.ClearFlags();
            // The preceding site list can leave a list-only clip. Scope
            // this sibling to the start screen and restore the list clip.
            const auto& bounds=ctx.CurrentWindow->InnerClipRect;
            I::PushClipRect(bounds.Min,bounds.Max,false);
            sheet.controls.position(sheet.origin);
            show=sheet.controls.begin(tab?"MoneyMattersTab":"DirtTownMoneyMatters",
                {(tab?182.f:W)*sheet.s,(tab?48.f:H)*sheet.s},
                ImGuiChildFlags_NavFlattened,ImGuiWindowFlags_NoBackground|
                ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
        }
        ~Scope(){
            endChild();
            I::PopClipRect();
            dc.CursorPos=cursor;dc.CursorPosPrevLine=previous;dc.CursorMaxPos=maximum;
            dc.CurrLineSize=line;dc.PrevLineSize=prior;
            dc.CurrLineTextBaseOffset=base;dc.PrevLineTextBaseOffset=prevBase;
            dc.IsSameLine=same;dc.IsSetPos=positioned;
            ctx.LastItemData=last;ctx.NextItemData=item;ctx.NextWindowData=window;
        }
    };
    // Use only sizes already baked by the game. ImGui scales those glyphs
    // to the requested height. Do not enqueue a dozen new font sizes in
    // the shared atlas on the first register frame or after a resize.
    struct Face {
        ImFont* font;
        ImFontFlags flags;
        explicit Face(ImFont* wanted):font(I::GetFont()){
            if(wanted && wanted!=font && wanted->OwnerAtlas==font->OwnerAtlas &&
               ImFontAtlasBakedGetClosestMatch(wanted->OwnerAtlas,wanted,0.f,wanted->CurrentRasterizerDensity))
                font=wanted;
            flags=font->Flags; font->Flags|=ImFontFlags_LockBakedSizes;
        }
        ~Face(){font->Flags=flags;}
    };
    static bool over(V a,V b){
        return I::IsWindowHovered() && I::IsMouseHoveringRect(a,b);
    }
    ImRect enableBox()const{return {point(29,100),point(278,132)};}
    struct Hit {bool pressed=false,hover=false,down=false;};
    Hit target(const char* id,float x,float y,float w,float h,bool enabled){
        return target(id,ImRect(point(x,y),point(x+w,y+h)),enabled);
    }
    Hit target(const char* id,ImRect box,bool enabled){
        if(!enabled || muted || !box.Overlaps(I::GetCurrentWindow()->ClipRect))return {};
        controls.position(box.Min);
        V size=box.GetSize();
        bool hover=false,pressed=false;
        if(controls.row){
            uint64_t packed;
            static_assert(sizeof packed==sizeof size);
            memcpy(&packed,&size,sizeof size);
            pressed=controls.row(id,packed,&hover,0);
        }else{
            // Same context, cursor and ID scope on a future build whose
            // custom row routine cannot be verified.
            pressed=I::InvisibleButton(id,size,ImGuiButtonFlags_EnableNav);
            hover=I::IsItemHovered();
        }
        return {pressed,hover,I::IsItemActive()};
    }
    ImS64 queueScroll=0,siteScroll=0;
    // Scroll two clipped regions in the existing draw list. Offsets use
    // design units, so changing DPI does not skip rows.
    struct Region {
        Sheet& sheet;
        V anchor;
        int first,last;
        Region(Sheet& a,const char* id,ImS64& offset,int y,int height,int step,int count)
            :sheet(a),anchor(a.origin){
            I::PushID(id);
            int full=step*count;
            auto p=a.point(28,float(y)),q=a.point(674,float(y+height));
            if(full>height && !a.muted){
                if(a.over(p,q))
                    offset-=ImS64(std::round(I::GetIO().MouseWheel*step*2));
                offset=std::clamp<ImS64>(offset,0,full-height);
                I::PushStyleColor(ImGuiCol_ScrollbarBg,ui::inset);
                I::PushStyleColor(ImGuiCol_ScrollbarGrab,ui::outline);
                I::PushStyleColor(ImGuiCol_ScrollbarGrabHovered,ui::ink);
                I::PushStyleColor(ImGuiCol_ScrollbarGrabActive,ui::mint);
                I::ScrollbarEx({a.point(661,float(y)),q},I::GetID("##scroll"),ImGuiAxis_Y,&offset,height,full,ImDrawFlags_RoundCornersNone);
                I::PopStyleColor(4);
            }else offset=0;
            first=int(offset)/step;
            last=std::min(count,(int(offset)+height+step-1)/step);
            I::PushClipRect(p,q,true);
            a.origin={p.x,p.y-float(offset)*a.s};
        }
        ~Region(){sheet.origin=anchor;I::PopClipRect();I::PopID();}
    };
    ImDrawList* draw()const{return I::GetWindowDrawList();}
    C color(C c)const{return muted?faint:c;}
    void line(float x,float y,float end,C c,float weight=1){
        draw()->AddLine(point(x,y),point(end,y),color(c),std::max(1.f,s*weight));
    }
    void text(float x,float y,float w,const string& t,ImFont* font,float size,C c=dark,int align=0){
        if(!font)font=I::GetFont();
        float h=size*s;
        auto measure=[&](const string& v){return font->CalcTextSizeA(h,FLT_MAX,0,v.c_str()).x;};
        string label=t;
        float width=measure(label);
        if(width>w*s){
            auto n=font->CalcWordWrapPosition(h,t.c_str(),t.c_str()+t.size(),std::max(1.f,w*s-measure("...")));
            size_t i=std::min(size_t(n-t.c_str()),t.size());
            while(i && i<t.size() && (t[i]&0xc0)==0x80)--i;
            label=t.substr(0,i)+"...";width=measure(label);
            if(!muted && over(point(x,y),point(x+w,y+size+2)))
                I::SetTooltip("%s",t.c_str());
        }
        auto p=point(x,y);
        p.x+=align==1?(w*s-width)*.5f:align==2?w*s-width:0;
        draw()->AddText(font,h,p,color(c),label.c_str());
    }
    bool button(const char* id,float x,float y,float w,float h,const char* label,
                bool active=true,bool primary=false,float size=16){
        auto [hit,hover,down]=target(id,x,y,w,h,active);
        C edge=active?dark:IM_COL32(185,173,147,255);
        if(!muted && active && (primary || hover || down))
            draw()->AddRectFilled(point(x,y),point(x+w,y+h),hover?gold:dark);
        draw()->AddRect(point(x,y),point(x+w,y+h),color(edge),0,std::max(1.f,s*(active?2.1f:1.2f)));
        C fg=primary && !hover?paper:edge;
        if((label[0]=='+' || label[0]=='-') && !label[1]){
            float cx=x+w/2,cy=y+h/2;
            line(cx-6,cy,cx+6,fg,2.2f);
            if(*label=='+')draw()->AddLine(point(cx,cy-6),point(cx,cy+6),color(fg),std::max(1.f,2.2f*s));
        }else text(x+3,y+(h-size)*.5f-1,w-6,label,bold,size,fg,1);
        return hit;
    }
    void panel(){
        auto d=draw();
        for(int i=1;i<=6;i++)d->AddRectFilled(point(12-i,38-i*.25f),point(701+i,851+i),
                                              IM_COL32(24,22,13,15),2*s);
        d->AddRectFilled(point(10,31),point(700,850),IM_COL32(116,86,52,255),5*s);
        constexpr C top=IM_COL32(249,243,221,255),bottom=IM_COL32(230,216,181,255);
        d->AddRectFilledMultiColor(point(6,31),point(695,845),top,top,bottom,bottom);
        d->AddRectFilled(point(299,14),point(410,50),IM_COL32(40,35,28,65),5*s);
        d->AddRectFilled(point(296,9),point(407,45),IM_COL32(99,94,84,255),4*s);
        d->AddRectFilledMultiColor(point(297,10),point(406,42),IM_COL32(186,181,169,255),
            IM_COL32(185,182,172,255),IM_COL32(125,119,108,255),IM_COL32(149,143,133,255));
        d->AddRectFilled(point(304,17),point(399,23),IM_COL32(92,86,77,255),3*s);
        line(297,40,406,IM_COL32(199,193,178,255));
    }
    void number(Desk& desk){
        string id="Contract #"+std::to_string(desk.plan.number);
        auto number=target("##number",224,52,176,32,!desk.busy());
        if(number.pressed)I::OpenPopup("##plans");
        if(number.hover)draw()->AddRectFilled(point(224,52),point(400,84),gold);
        text(228,60,149,id,mono,16,red);
        draw()->AddTriangleFilled(point(380,65),point(391,65),point(385.5f,71),red);
        if(!I::IsPopupOpen("##plans"))return;
        ui::Theme theme(s);
        I::SetNextWindowSizeConstraints({235*s,0},{340*s,334*s});
        if(I::BeginPopup("##plans")){
            if(I::Selectable("New contract")){desk.fresh();}
            I::Separator();
            for(auto n:desk.numbers){
                string label="Contract #"+std::to_string(n);
                if(I::Selectable(label.c_str(),n==desk.plan.number)){
                    if(!desk.open(n))desk.note="Unable to read this contract for the current player.";
                    break;
                }
            }
            I::EndPopup();
        }
    }
    struct Operator {
        string name;
        vector<string> vehicles,missing;
        Cash spent=0,accrued=0,balance=0;
        bool host=false;
    };
    vector<Operator> roster;
    void collect(const Desk& desk){
        roster.clear();
        if(!desk.created)return;
        auto& saved=desk.editor.book->unlockInfo;
        auto& catalog=desk.editor.items;
        for(const auto& [id,a]:desk.editor.book->people){
            Operator row;
            row.name=a.name.empty()?std::to_string(id):a.name;
            row.host=id==desk.owner;
            row.spent=a.spent;row.accrued=a.accrued;row.balance=a.cash;
            for(auto& key:a.owns){
                const Item* item=nullptr;
                if(auto it=saved.find(key);it!=saved.end())item=&it->second;
                else if(auto it=catalog.find(key);it!=catalog.end())item=&it->second;
                if(!item)row.missing.push_back(key);
                else if(item->group==Category::Vehicles)
                    row.vehicles.push_back(item->title.empty()?key:item->title);
            }
            std::stable_sort(row.vehicles.begin(),row.vehicles.end(),[](const string& a,const string& b){
                return ui::lower(a)<ui::lower(b);
            });
            roster.push_back(std::move(row));
        }
        std::stable_sort(roster.begin(),roster.end(),[](const Operator& a,const Operator& b){
            return a.host!=b.host?a.host:a.name<b.name;
        });
    }
    int hoverRow=-1,firstVehicle=0,hoverFrame=-2;
    void vehicleCount(const Operator& row,int index,float scale){
        const int known=int(row.vehicles.size()),total=known+int(row.missing.size());
        if(!total){I::TextUnformatted("None");return;}
        string label=std::to_string(known)+(known==1?" vehicle":" vehicles");
        if(!row.missing.empty())label+="  + "+std::to_string(row.missing.size())+" unavailable";
        const auto pos=I::GetCursorScreenPos();
        const V size{I::GetContentRegionAvail().x,I::GetTextLineHeight()};
        I::ItemSize(size);
        // A non-interactive table cell. Give the wheel to the list only
        // while it has more rows than fit and the cursor is over this cell.
        I::PushID(index);
        const auto id=I::GetID("##unlocks");
        I::PopID();
        const ImRect cell(pos,{pos.x+size.x,pos.y+size.y});
        if(!I::ItemAdd(cell,id, nullptr,ImGuiItemFlags_NoNav))return;
        const bool hover=I::ItemHoverable(cell,id,I::GetCurrentContext()->LastItemData.ItemFlags);
        I::GetWindowDrawList()->AddText(pos,I::GetColorU32(hover?ui::red:ui::teal),label.c_str());
        if(!hover)return;
        if(hoverRow!=index || hoverFrame+1!=I::GetFrameCount())firstVehicle=0;
        hoverRow=index;hoverFrame=I::GetFrameCount();
        const auto screen=I::GetIO().DisplaySize;
        const float width=std::min(440*scale,screen.x*.82f);
        const float budget=screen.y*.55f;
        auto entry=[&](int i){
            return i<known ? row.vehicles[i] : "Unavailable  /  "+row.missing[i-known];
        };
        auto height=[&](const string& text){
            return I::CalcTextSize(text.c_str(),nullptr,false,width).y+I::GetStyle().ItemSpacing.y;
        };
        // Measure only the last page, so scrolling stops with a full list.
        int last=total;
        for(float used=0;last>0;){
            used+=height(entry(last-1));
            if(used>budget && last<total)break;
            --last;
        }
        if(last && I::SetItemKeyOwner(ImGuiKey_MouseWheelY)){
            const float delta=I::GetIO().MouseWheel;
            if(delta)firstVehicle+=(delta>0?-1:1)*std::max(1,int(std::abs(delta)*3));
        }
        firstVehicle=std::clamp(firstVehicle,0,last);
        if(I::BeginTooltip()){
            I::PushTextWrapPos(I::GetCursorPosX()+width);
            I::PushFont(bold,17*scale);
            I::TextUnformatted(row.name.c_str());
            I::PopFont();I::Separator();
            int end=firstVehicle;
            float used=0;
            for(;end<total;++end){
                auto title=entry(end);
                used+=height(title);
                if(used>budget && end>firstVehicle)break;
                I::TextUnformatted(title.c_str());
            }
            I::PopTextWrapPos();
            if(last){
                I::Separator();
                I::Text("%d-%d of %d   /   Scroll for more",firstVehicle+1,end,total);
            }
            I::EndTooltip();
        }
    }
    void operators(Desk& desk){
        constexpr auto id="Operators##MMOperators";
        if(button("##operators",406,50,106,34,"Operators",desk.created && !desk.busy())){
            // Older journals have only item keys. Consult the local shop
            // for those keys only. Never query the current session roster.
            collect(desk);
            if(loadCatalog && std::any_of(roster.begin(),roster.end(),[](auto& row){return !row.missing.empty();})){
                loadCatalog(desk.editor.items);
                collect(desk);
            }
            I::OpenPopup(id);
        }
        if(!I::IsPopupOpen(id)){hoverRow=-1;return;}
        auto screen=I::GetIO().DisplaySize;
        float scale=std::min({s*1.22f,screen.x/1120,screen.y/732});
        ui::Theme theme(scale);
        I::SetNextWindowPos({screen.x*.5f,screen.y*.5f},ImGuiCond_Always,{.5f,.5f});
        I::SetNextWindowSize({1040*scale,580*scale});
        if(!I::BeginPopupModal(id,nullptr,ui::flags))return;
        I::PushFont(bold,23*scale);
        I::TextUnformatted("OPERATORS");
        I::SameLine(0,25*scale);
        I::TextColored(ui::red,"Contract #%u",desk.plan.number);
        I::PopFont();I::SameLine();
        I::SetCursorPosX(I::GetWindowWidth()-51*scale);
        I::PushFont(bold,17*scale);
        if(ui::closeButton(scale) || I::IsKeyPressed(ImGuiKey_Escape,false))I::CloseCurrentPopup();
        I::Separator();
        constexpr auto flags=ImGuiTableFlags_RowBg|ImGuiTableFlags_ScrollY|ImGuiTableFlags_SizingStretchProp|
                             ImGuiTableFlags_BordersInnerH|ImGuiTableFlags_PadOuterX;
        I::PushStyleVar(ImGuiStyleVar_CellPadding,{9*scale,10*scale});
        if(I::BeginTable("##crew",5,flags,{0,-38*scale})){
            I::TableSetupScrollFreeze(0,1);
            I::TableSetupColumn("Operator",0,19);
            I::TableSetupColumn("Vehicles unlocked",0,30);
            I::TableSetupColumn("Money spent",0,17);
            I::TableSetupColumn("Money accrued",0,17);
            I::TableSetupColumn("Balance",0,17);
            I::TableHeadersRow();
            for(auto& row:roster){
                I::TableNextRow();I::TableNextColumn();
                I::TextWrapped("%s",row.name.c_str());
                I::TableNextColumn();I::PushFont(regular,17*scale);
                vehicleCount(row,int(&row-roster.data()),scale);
                I::PopFont();
                auto money=[&](Cash value,ui::Color color){
                    I::TableNextColumn();
                    auto label=ui::cash(value);
                    float width=I::GetContentRegionAvail().x;
                    float pixels=I::CalcTextSize(label.c_str()).x;
                    I::PushFont(bold,17*scale*std::min(1.f,width/std::max(1.f,pixels)));
                    I::TextColored(color,"%s",label.c_str());I::PopFont();
                };
                money(row.spent,ui::red);money(row.accrued,ui::teal);money(row.balance,ui::ink);
            }
            I::EndTable();
        }
        I::PopStyleVar();I::PopFont();I::PushFont(regular,16*scale);
        I::TextDisabled("Hover over a vehicle count to see the list. Spending includes rescue fees. Earnings include job rewards and material sales.");
        I::PopFont();I::EndPopup();
    }
    void heading(float y,const char* name,string counter){
        text(29,y,455,name,bold,22);
        text(485,y+5,186,counter,mono,14,quiet,2);
        line(29,y+30,671,dark,1.8f);
    }
    static constexpr auto deleteWarning="This permanently deletes the contract, its operator history and all its .mm.save files, including saves for removed maps.";
    static constexpr auto deleteKept="Your original saves and other contracts will be kept.";
    unsigned deleteNumber=0;
    std::weak_ptr<Book> deleteBook;
    void deleteDialog(Desk& desk){
        constexpr auto id="Delete Contract##MMDelete";
        if(button("##deleteContract",243,140,158,30,"Delete Contract",desk.created && desk.canEdit())){
            deleteNumber=desk.plan.number;deleteBook=desk.editor.book;
            I::OpenPopup(id);
        }
        if(!I::IsPopupOpen(id))return;
        float scale=std::min(s*1.30f,I::GetIO().DisplaySize.x/610.f);
        ui::Theme theme(scale);
        I::SetNextWindowPos(I::GetMainViewport()->GetCenter(),ImGuiCond_Always,{.5f,.5f});
        I::SetNextWindowSize({550*scale,0});
        if(!I::BeginPopupModal(id,nullptr,ui::flags|ImGuiWindowFlags_AlwaysAutoResize))return;
        bool valid=desk.created && desk.canEdit() && deleteNumber==desk.plan.number &&
                   deleteBook.lock()==desk.editor.book;
        I::PushFont(bold,23*scale);
        I::TextColored(ui::red,"Delete Contract #%u?",deleteNumber);
        I::PopFont();I::Separator();
        I::PushFont(regular,18*scale);
        ui::View::paragraph(deleteWarning,scale);
        ui::View::paragraph(deleteKept,scale);
        I::PopFont();I::Separator();
        I::PushFont(bold,17*scale);
        float width=(I::GetContentRegionAvail().x-I::GetStyle().ItemSpacing.x)*.5f;
        bool cancel=I::Button("Cancel",{width,37*scale}) || I::IsKeyPressed(ImGuiKey_Escape,false);
        I::SetItemDefaultFocus();I::SameLine();
        I::PushStyleColor(ImGuiCol_Button,ui::red);
        I::PushStyleColor(ImGuiCol_ButtonHovered,ui::orange);
        I::PushStyleColor(ImGuiCol_ButtonActive,ui::ink);
        I::PushStyleColor(ImGuiCol_Text,ui::rgb(255,251,225));
        bool confirm=I::Button("Delete Contract",{width,37*scale});
        I::PopStyleColor(4);I::PopFont();
        if(cancel || confirm || !valid){
            if(valid && confirm && !cancel && desk.deleteContract(deleteNumber)){
                siteScroll=queueScroll=0;roster.clear();
            }
            deleteNumber=0;deleteBook.reset();I::CloseCurrentPopup();
        }
        I::EndPopup();
    }
    void queue(Desk& desk,const vector<Site>& rows){
        auto& plan=desk.plan;auto& book=*desk.editor.book;
        size_t remaining=plan.jobs.size();
        auto next=desk.next(),selected=desk.launchIndex();
        heading(145,"Jobs to Complete:",std::to_string(remaining)+(remaining==1?" MAP":" MAPS"));
        text(487,150,77,"JOB %",mono,14,quiet,2);
        {
            Region area(*this,"##queue",queueScroll,180,139,34,int(remaining));
            if(!remaining){
                text(8,12,602,"Use + below to add maps in the order you want to play.",regular,17,quiet);
                for(int j=1;j<=3;++j)line(2,34.f*j+5,636,IM_COL32(181,166,134,155));
            }
            int remove=-1,hovered=-1;
            // Resolve the active row before painting either selection.
            if(desk.created)for(int i=area.first;i<area.last;++i){
                bool eligible=desk.selectable(i,next) && !desk.busy() && !desk.editor.failure;
                I::PushID(plan.jobs[i].key.c_str());
                auto hit=target("##launchMap",0,i*34.f,plan.jobs[i].addedSlot?592:632,33,eligible);
                I::PopID();
                if(hit.pressed && desk.select(i))selected=i;
                if(hit.hover)hovered=i;
            }
            for(int i=area.first;i<area.last;++i){
                size_t pos=size_t(i);
                auto& job=plan.jobs[pos];float y=i*34.f;
                auto chosen=desk.mapFile(pos,rows);
                auto progress=desk.progress(pos);
                bool done=desk.complete(pos);
                bool eligible=desk.selectable(pos,next) && !desk.busy() && !desk.editor.failure;
                I::PushID(job.key.c_str());
                bool active=selected==pos && desk.created;
                if(!muted && (active || hovered==i)){
                    draw()->AddRectFilled(point(0,y),point(632,y+33),hovered==i?gold:IM_COL32(179,95,40,30));
                    if(active)draw()->AddRectFilled(point(0,y),point(3,y+33),red);
                }
                char num[16];snprintf(num,sizeof num,"%02u",unsigned(i+1));
                text(7,y+9,42,num,mono,15,red);
                text(51,y+7,210,job.title,bold,17,active?red:dark);
                text(268,y+9,184,chosen.empty()?(desk.needsSave(pos)?"Save unavailable":"New Save"):saveName(chosen),mono,14,quiet);
                text(458,y+9,77,progress.label(),mono,14,done?IM_COL32(13,87,68,255):dark,2);
                if(!muted && over(point(458,y),point(535,y+33)))I::SetTooltip("%s",progress.details().c_str());
                if(desk.created){
                    bool closed=book.linked(pos) && book.maps[pos].signedOff;
                    auto status=active?"LAUNCH":pos==next?"NEXT":done && eligible?"REPLAY":done || closed?"DONE":"QUEUED";
                    text(537,y+9,job.addedSlot?54:87,status,bold,13,active?red:eligible?dark:quiet,2);
                }
                if(!desk.created || job.addedSlot){
                    if(button("##remove",598,y+4,26,25,"-",desk.removable(pos)))remove=i;
                    if(desk.created && !muted && over(point(598,y+4),point(624,y+29)))removeHint(desk,pos);
                }
                I::PopID();
                line(1,y+33,632,IM_COL32(165,148,113,160));
            }
            if(remove>=0)desk.removeSite(size_t(remove));
        }
    }
    // The register supplies save stems on some builds and paths on
    // others. Add the disk extension only to the user-facing label.
    static string saveName(const string& file){
        auto name=leaf(file);
        return normal(name).ends_with(".save")?name:name+".save";
    }
    static string pickLabel(const Site& row,const string& file,bool){
        if(file.empty())return "New map";
        if(normal(file).ends_with(".mm.save"))return row.title;
        return std::find(row.saves.begin(),row.saves.end(),file)==row.saves.end()?"Save missing":row.title;
    }
    // Use the same full-width click-release rows as the register, with
    // one stable ID per file. Commit the choice before painting either list.
    void choices(Desk& desk,const Site& row,string& file){
        ui::Theme theme(s);
        const float height=std::ceil(30*s),pad=5*s;
        I::PushStyleVar(ImGuiStyleVar_WindowPadding,V(pad,pad));
        I::PushStyleVar(ImGuiStyleVar_ItemSpacing,V(0,0));
        int count=int(row.saves.size())+1;
        I::SetNextWindowSize({370*s,height*std::min(10,count)+2*pad});
        if(I::BeginPopup("##choices")){
            ImGuiListClipper clip;
            clip.Begin(count,height);
            while(clip.Step())for(int j=clip.DisplayStart;j<clip.DisplayEnd;++j){
                const string empty;
                const auto& key=j?row.saves[j-1]:empty;
                I::PushID(j?key.c_str():"##newMap");
                auto a=I::GetCursorScreenPos();
                V b{a.x+I::GetContentRegionAvail().x,a.y+height};
                auto hit=target("##saveChoice",ImRect(a,b),true);
                if(hit.pressed && desk.choose(row,key)){
                    file=key;
                    I::CloseCurrentPopup();
                }
                auto d=draw();
                bool active=key==file;
                if(hit.hover || active)d->AddRectFilled(a,b,hit.hover?gold:IM_COL32(225,210,157,255));
                if(active){
                    float y=a.y+height*.5f;
                    d->AddLine({a.x+6*s,y},{a.x+10*s,y+4*s},dark,2*s);
                    d->AddLine({a.x+10*s,y+4*s},{a.x+17*s,y-5*s},dark,2*s);
                }
                auto label=j?saveName(key):string("New map");
                d->AddText(regular,16*s,{a.x+24*s,a.y+(height-16*s)*.5f},dark,label.c_str());
                if(j && hit.hover && !hit.pressed)I::SetTooltip("%s",key.c_str());
                I::PopID();
            }
            I::EndPopup();
        }
        I::PopStyleVar(2);
    }
    void removeHint(const Desk& desk,size_t pos){
        if(!desk.plan.jobs[pos].addedSlot)I::SetTooltip("Original contract maps are locked.");
        else if(desk.editor.book->played(pos))
            I::SetTooltip("This map is locked because it has been played in this contract.");
        else I::SetTooltip("Remove this map before its first launch. Its private save will be kept.");
    }
    void pick(Desk& desk,const Site& row,string& file,float y,bool editable){
        bool can=editable && !muted && !row.saves.empty();
        auto save=target("##save",231,y+4,180,29,can);
        if(save.pressed)I::OpenPopup("##choices");
        if(can && I::IsPopupOpen("##choices"))choices(desk,row,file);
        if(save.hover)draw()->AddRectFilled(point(231,y+4),point(411,y+33),gold);
        if(can)draw()->AddRect(point(231,y+4),point(411,y+33),color(IM_COL32(150,133,99,255)),0,std::max(1.f,s));
        text(239,y+10,152,pickLabel(row,file,desk.picks.count(row.key)!=0),regular,16);
        if(can)draw()->AddTriangleFilled(point(391,y+16),point(401,y+16),point(396,y+21),dark);
    }
    void filename(float y,const string& name){
        auto font=mono?mono:I::GetFont();
        if(font->CalcTextSizeA(14*s,FLT_MAX,0,name.c_str()).x<=124*s){
            text(430,y+11,124,name,font,14,quiet);return;
        }
        if(regular && regular->CalcTextSizeA(13*s,FLT_MAX,0,name.c_str()).x<=124*s){
            text(430,y+11,124,name,regular,13,quiet);return;
        }
        // Keep the suffix visible even when saves have the same long stem.
        auto end=name.c_str()+name.size();
        auto mid=font->CalcWordWrapPosition(13*s,name.c_str(),end,122*s);
        if(mid<=name.c_str() || mid>=end){text(430,y+11,124,name,font,13,quiet);return;}
        size_t cut=mid-name.c_str();
        while(cut && (name[cut]&0xc0)==0x80)--cut;
        auto ext=name.find_last_of('.');
        if(ext!=string::npos && ext>0 && ext<=cut){
            auto suffix=name.find_last_of('.',ext-1);
            cut=suffix!=string::npos && suffix>3?suffix:ext;
        }
        auto tail=name.substr(cut);
        if(font->CalcTextSizeA(13*s,FLT_MAX,0,tail.c_str()).x>124*s){
            size_t idx=tail.size();
            while(idx && font->CalcTextSizeA(13*s,FLT_MAX,0,tail.c_str()+idx-1).x<98*s)--idx;
            while(idx<tail.size() && (tail[idx]&0xc0)==0x80)++idx;
            tail="..."+tail.substr(idx);
        }
        text(430,y+4,124,name.substr(0,cut),font,13,quiet);
        text(430,y+19,124,tail,font,13,quiet);
        if(!muted && over(point(430,y+2),point(554,y+35)))
            I::SetTooltip("%s",name.c_str());
    }
    void list(Desk& desk,const vector<Site>& rows){
        // Keep native row numbers untouched for the launch call. The
        // visible list has its own scroll range and row-to-site mapping.
        vector<const Site*> choices;
        for(const auto& site:rows)if(site.hasJobs)choices.push_back(&site);
        heading(330,"Contracts to choose from:",std::to_string(choices.size())+(choices.size()==1?" SITE":" SITES"));
        if(!muted)draw()->AddRectFilled(point(29,364),point(671,391),IM_COL32(74,56,25,22));
        text(36,370,205,"Site",bold,15,quiet);
        text(260,370,192,"New map or pick a save",bold,15,quiet);
        text(458,370,118,"Map Save",bold,15,quiet);
        text(590,370,72,"Modify",bold,15,quiet,1);
        {
            Region area(*this,"##sites",siteScroll,393,343,38,int(choices.size()));
            if(choices.empty())text(7,10,602,"No sites with verified jobs are available.",regular,17,quiet);
            for(int i=area.first;i<area.last;++i){
                auto& r=*choices[i];float y=i*38.f;
                int pos=desk.plan.index(r.key);
                I::PushID(r.key.c_str());
                string file=desk.choice(r,pos);
                text(7,y+10,214,r.title,bold,17,pos>=0?red:dark);
                bool edit=desk.canEdit();
                pick(desk,r,file,y,edit && (!desk.created || pos<0));
                string display=file.empty()?"New Save":saveName(file);
                if(desk.created && pos>=0 && desk.needsSave(size_t(pos)) && file.empty())display="Missing";
                filename(y,display);
                if(button("##add",564,y+5,28,27,"+",edit && pos<0)){
                    if(!desk.addSite(r,file) && desk.note.empty())desk.note="Pick an available save for this site.";
                }
                if(!muted && desk.created && pos<0 && over(point(564,y+5),point(592,y+32)))
                    I::SetTooltip("%s",file.empty()?"Append this map to the contract.":"Append this map with a private copy of the selected save.");
                if(desk.created && !muted && pos>=0 && over(point(599,y+5),point(627,y+32)))removeHint(desk,pos);
                if(button("##minus",599,y+5,28,27,"-",pos>=0 && desk.removable(pos)))desk.removeSite(pos);
                line(2,y+37,632,IM_COL32(161,143,108,158));
                I::PopID();
            }
        }
    }
    // If a future game stops exposing a verifiable button row, keep a
    // compact opener in the clipboard's own space, clear of the footer.
    bool openTab(ImFont* heavy){
        geometry(I::GetIO().DisplaySize);
        if(s<.32f)return false;
        origin=point((W-182)*.5f,46);
        Scope scope(*this,true);
        if(!scope.show)return false;
        Face title(heavy);bold=title.font;muted=false;
        draw()->AddRectFilled(point(0,0),point(182,48),paper);
        return button("##mmOpen",5,5,172,38,"Money Matters",true,false,18);
    }
    Choice render(Desk& desk,const vector<Site>& rows,ImFont* body,ImFont* heavy,ImFont* type){
        Choice action;
        configure=closeRequested=false;
        auto screen=I::GetIO().DisplaySize;
        if(screen.x<640 || screen.y<400 || I::GetCurrentWindow()->SkipItems)return {};
        geometry(screen);if(s<.32f)return {};
        Scope scope(*this);
        if(!scope.show)return {};
        Face main(body),title(heavy),typewriter(type?type:body);
        regular=main.font;bold=title.font;mono=typewriter.font;muted=false;
        {
            panel();
            text(28,57,192,"MONEY MATTERS",bold,22);
            number(desk);
            line(29,91,671,dark,2.5f);
            bool locked=desk.editor.now()<desk.editor.book->rulesLockedUntil();
            auto box=enableBox();
            // Keep the same item under the cursor during a saved setting
            // write. Desk::enable enforces the outstanding write and lock.
            auto check=target("##enable",box,true);
            if(check.pressed)desk.enable(!desk.enabled);
            operators(desk);
            configure=button("##configure",521,50,108,34,"Configure",desk.created && desk.canEdit());
            if(!desk.created && over(point(521,50),point(629,84)))
                I::SetTooltip("Save the contract with Create Contract to enable Configure.");
            controls.position(point(638,50));
            closeRequested=ui::closeButton(s);
            auto d=draw();
            d->AddRectFilled(point(30,103),point(55,128),desk.enabled?gold:IM_COL32(237,222,164,255));
            d->AddRect(point(30,103),point(55,128),check.hover?red:dark,0,std::max(1.f,(check.down?3.f:2.f)*s));
            if(desk.enabled){
                d->AddLine(point(35,115),point(41,121),dark,3*s);
                d->AddLine(point(41,121),point(51,109),dark,3*s);
            }
            text(64,106,214,"Enable Money Matters",bold,17,dark);
            if(locked && over(box.Min,box.Max))
                I::SetTooltip("You can leave Money Matters. The last rule lock on this contract expires at %s.",ui::stamp(desk.editor.book->rulesLockedUntil()).c_str());
            if(!desk.enabled)draw()->AddRectFilled(point(7,137),point(694,844),IM_COL32(202,202,202,255));
            muted=!desk.enabled;
            auto keep=desk.editor.book;auto& b=*keep;
            list(desk,rows);queue(desk,rows);
            if(!desk.plan.jobs.empty()){
                auto total=desk.totalProgress();
                text(292,108,220,"TOTAL "+total.label(),mono,14,dark,2);
                if(!muted && over(point(292,101),point(512,129)))
                    I::SetTooltip("%s",total.known && !total.total?"No tasks in this contract.":total.details().c_str());
            }
            auto chosen=desk.launchIndex();
            text(517,108,152,desk.created?(desk.finished()?"COMPLETE":"JOB "+std::to_string(chosen+1)+" OF "+std::to_string(desk.plan.jobs.size())):"DRAFT",mono,14,quiet,2);
            line(29,743,671,dark,1.8f);
            bool ok=!desk.busy() && !desk.editor.failure;
            string hint=desk.note;
            if(!desk.created){
                if(hint.empty())hint="Add maps in play order. Create Contract saves the list.";
                if(button("##create",29,782,642,44,"Create Contract",ok && !desk.plan.jobs.empty(),true,19)){
                    if(!desk.create() && desk.note.empty())desk.note="Unable to create this contract. Choose a new number or check disk space.";
                }
            }else if(chosen==SIZE_MAX){
                if(button("##fresh",29,782,642,44,"New contract",ok,true,19))desk.fresh();
            }else{
                auto solo=desk.resolve(rows,false),host=desk.resolve(rows,true);
                if(hint.empty()){
                    if(!solo.action)hint="Site or save missing. Check the Site Register before launching.";
                    else if(b.complete() && !b.held.empty())hint="Resolve pending deliveries in Funding before the next job.";
                    else if(b.complete() && !b.incidents.empty())hint="Resolve active rescues before the next job.";
                    else if(desk.finished())hint="Contract complete. Select a completed map to replay.";
                    else if(chosen!=desk.next())hint="Replay selected. Select NEXT to resume the contract.";
                    else hint="The next job is selected. Select any 100% map to replay.";
                }
                if(button("##solo",29,782,313,44,desk.launchLabel(false).c_str(),ok && solo.action,true,18))action=solo;
                if(button("##host",358,782,313,44,desk.launchLabel(true).c_str(),ok && host.action,true,18))action=host;
            }
            if(desk.created && desk.note.empty() && chosen+1==b.stage && b.noGoals && !desk.finished() && b.held.empty() && b.incidents.empty()){
                text(30,753,455,"This map has no objectives. Finish when ready.",regular,16,quiet);
                if(button("##signoff",508,748,163,28,"Finish job",ok,false,15))
                    I::OpenPopup("Finish job?");
                if(I::IsPopupOpen("Finish job?")){
                    ui::Theme theme(s);
                    if(I::BeginPopupModal("Finish job?",nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoSavedSettings)){
                        I::Text("Mark %s complete?",b.mapName.c_str());
                        I::TextUnformatted("This closes the job in this contract.");
                        if(I::Button("Cancel",{120*s,35*s}))I::CloseCurrentPopup();
                        I::SameLine(0,15*s);
                        if(I::Button("Finish job",{140*s,35*s})){
                            if(!desk.finish())desk.note="Could not finish this job.";
                            I::CloseCurrentPopup();
                        }
                        I::EndPopup();
                    }
                }
            }else text(30,753,640,hint,regular,16,desk.note.empty()?quiet:red);
            deleteDialog(desk);
        }
        return action;
    }
};
}
