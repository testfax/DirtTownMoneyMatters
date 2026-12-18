#include "rental_delivery.hpp"

// The active rental borrows the native station's SHOP page for one draw.
// Its category and selection are private. Never lend a C++ std::string
// allocated by the DLL to the game's string assignment/destructor.
struct RentalPass;
static thread_local RentalPass* stationRental=nullptr;
struct RentalPass {
    Ptr menu=0;
    uint8_t shop=0,other=0,category=0;
    Str original{};
    string startKey;
    bool startParts=false,clipped=false,drawn=false,leaving=false;
    ImVec2 a{},b{};
    const RentalCompany* nextCompany=nullptr;
    float tabHeight=0;
    ImU32 tabInk=IM_COL32_BLACK;
    MLImGui ctx{};
    const Layout::RentalLayout& r=layout.rental;
    uint8_t& field(U offset){return *reinterpret_cast<uint8_t*>(menu+offset);}
    Str* selected(){return reinterpret_cast<Str*>(menu+r.selection);}
    bool enter(Ptr ptr){
        if(!running || !rentalNative || !rt.view.rentalPage || normalShop() || !rt.g.armed() || !rt.g.book->stage ||
           !ptr || stationRental || !bindUI(ctx))return false;
        menu=ptr;
        if(!copy(&original,(const void*)selected(),sizeof original) ||
           !copy(&shop,(const void*)(ptr+r.shop),1) || !copy(&other,(const void*)(ptr+r.other),1) ||
           !copy(&category,(const void*)(ptr+r.category),1) || shop>1 || other>1 || category>2 ||
           original.len>4096 || !original.data)return false;
        startParts=rt.view.partsPage;startKey=rt.view.rentalKey();
        stationRental=this;
        // The native shop tab values differ from the registry enumeration:
        // Attachments is zero and Machines is one (see BoardData::add).
        field(r.shop)=1;field(r.other)=0;field(r.category)=startParts?0:1;
        auto tmp=selected();
        *tmp={};tmp->data=tmp->extra;
        if(!startKey.empty())code<void(*)(Str*,const char*,size_t)>(menu::binding.stringInit)(tmp,startKey.c_str(),startKey.size());
        return true;
    }
    void unclip(){
        if(clipped){ImGui::PopClipRect();clipped=false;}
    }
    void finish(){
        // An explicit choice on the order ticket takes priority over an
        // unchanged left-hand grid (e.g. clicking an available copy).
        if(stationRental!=this || leaving)return;
        // Prices and the order ticket were built together for the current
        // company. Discard the old grid selection before the next draw.
        if(nextCompany){rt.view.selectCompany(*nextCompany);return;}
        auto key=keyOf(Ptr(selected()));
        bool parts=field(r.category)==0;
        if(rt.view.company->empty())return;
        if(rt.view.company->byPrice()){
            auto it=rt.g.items.find(key);
            if(it==rt.g.items.end() || it->second.group!=(parts?Category::Attachments:Category::Vehicles) ||
               !rt.g.rentalOffer(*rt.view.company,it->second))key.clear();
        }else if(!rt.view.company->offers(parts?Category::Attachments:Category::Vehicles,key))key.clear();
        if(parts!=startParts || key!=startKey)rt.view.selectedOffer(parts,key,&rt.g);
    }
    ~RentalPass(){
        if(stationRental!=this)return;
        unclip();
        code<void(*)(Str*)>(layout.destroy)(selected());
        *selected()=original;
        field(r.category)=category;
        if(!leaving){field(r.shop)=shop;field(r.other)=other;}
        rt.shown.clear(); // a transient rental quote cannot justify a subsequent purchase
        stationRental=nullptr;
    }
};

using ShopFill=void(*)(ImDrawList*,const ImVec2&,const ImVec2&,ImU32,float,int);
using Gradient=void(*)(ImDrawList*,const ImVec2&,const ImVec2&,ImU32,ImU32,ImU32,ImU32);
static Gradient oldTicket=nullptr;
static ShopFill oldRail=nullptr,oldShopFill=nullptr;
static JobHint oldFooter=nullptr,oldShopLabel=nullptr;
static contract::MenuControls::Row oldShopTab=nullptr;
static void ticketPaper(ImDrawList* list,const ImVec2& a,const ImVec2& b,ImU32 c0,ImU32 c1,ImU32 c2,ImU32 c3){
    oldTicket(list,a,b,c0,c1,c2,c3);
    auto p=stationRental;
    if(!p || p->clipped || p->drawn || list!=ImGui::GetWindowDrawList())return;
    p->a=a;p->b=b;
    // Exclude the entire native purchase form from hit testing and rendering.
    // Its backdrop, parent, header and close control remain native.
    ImGui::PushClipRect({-2,-2},{-1,-1},false);p->clipped=true;
}
static void stationRail(ImDrawList* list,const ImVec2& a,const ImVec2& b,ImU32 c,float radius,int flags){
    auto p=stationRental;
    if(p && p->clipped){
        p->unclip();p->drawn=true;
        auto& v=rt.view;
        v.black=(ImFont*)p->ctx.font_black;v.mono=(ImFont*)p->ctx.font_mono_bold;
        v.nativeButton=code<ui::View::GameButton>(layout.button);
        v.measureButton=code<ui::View::MeasureButton>(layout.measureButton);
        v.drawDelivery=p->r.deliverySettings.to?rentalDelivery::draw:nullptr;
        v.rentalTicket(rt.g,p->a,p->b,p->ctx.scale,(ImFont*)p->ctx.font_regular,(ImFont*)p->ctx.font_bold,shopPictures(rt.renderer));
    }
    oldRail(list,a,b,c,radius,flags);
}
static void stationFooter(Ptr list,int style,ImVec2 pos,const char* label,float wrap,ImU32 ink){
    if(stationRental && !stationRental->leaving)label=rt.view.company->footer;
    oldFooter(list,style,pos,label,wrap,ink);
}
static bool stationShop(const char* label,uint64_t packed,bool* hot,unsigned flags){
    bool hit=oldShopTab(label,packed,hot,flags);
    if(auto p=stationRental){
        // The game has already processed Vehicles / Attachments / Trailers.
        // A real top-level tab click exits Rental in the same board pass.
        if(hit || !p->field(p->r.shop)){
            p->leaving=true;rt.view.closeRental();
        }else p->field(p->r.shop)=0; // draw SHOP with its inactive face
    }
    return hit;
}
static void shopFill(ImDrawList* list,const ImVec2& a,const ImVec2& b,ImU32 fill,float radius,int flags){
    oldShopFill(list,a,b,fill,radius,flags);
    if(running && rentalNative)rt.shopFace={list,a,b,fill};
}
static void shopLabel(Ptr raw,int style,ImVec2 pos,const char* label,float wrap,ImU32 ink){
    oldShopLabel(raw,style,pos,label,wrap,ink);
    if(stationRental && !stationRental->leaving)stationRental->field(stationRental->r.shop)=1;
    if(!running || !rentalNative)return;
    auto face=rt.shopFace;rt.shopFace={};
    if(!raw || Ptr(face.list)!=raw || !label || normalShop() || !rt.g.book->stage || !rt.g.armed())return;
    MLImGui ctx{};
    if(!bindUI(ctx))return;
    auto win=ImGui::GetCurrentWindow();
    if(!win || win->SkipItems || win->DrawList!=face.list)return;
    auto measure=code<ui::View::MeasureButton>(layout.measureButton);
    auto widthOf=[&](const char* text){
        auto bits=measure(style,text,0.f);
        float width;memcpy(&width,&bits,sizeof width);return width;
    };
    float h=face.b.y-face.a.y,pad=face.b.x-face.a.x-widthOf(label);
    float width=widthOf("RENTAL")+pad;
    if(!(h>0 && h<200 && pad>=0 && width>0 && width<800) || !std::isfinite(pos.x+pos.y))return;
    if(stationRental){stationRental->tabHeight=h;stationRental->tabInk=ink;}
    float em=std::clamp(pad/1.4f,h*.5f,h*.8f),gap=std::round(em*.84f);
    constexpr ImU32 chosen=IM_COL32(232,100,30,255),idle=IM_COL32(205,182,128,255);
    float offset=em*.18f;
    if(face.color==chosen){
        face.color=idle;
        face.a.x-=offset;face.b.x-=offset;pos.x-=offset;
        face.a.y-=offset;face.b.y-=offset;pos.y-=offset;
    }
    float right=face.b.x+gap;
    ImVec2 a{right+width<=win->ClipRect.Max.x?right:face.a.x-gap-width,face.a.y};
    ImVec2 b{a.x+width,face.b.y};
    if(a.x<win->ClipRect.Min.x)return;
    // Same native cursor and row operation as SHOP. Use one stable ID
    // and a stationary hit rectangle even while the selected face is inset.
    auto position=code<contract::MenuControls::Position>(menu::binding.position);
    ImVec2 dims{width+.64f*em,h+.30f*em};uint64_t packed;memcpy(&packed,&dims,sizeof packed);
    auto cursor=ImGui::GetCursorScreenPos();
    position({a.x-.32f*em,a.y-.10f*em});
    bool hot=false;
    bool open=oldShopTab("##mmRentalTab",packed,&hot,0);
    position(cursor);
    if(open && !rt.view.rentalPage){
        rt.view.rentalPage=true;rt.view.history=false;rt.g.refreshRoster=true;
    }
    auto list=face.list;
    if(rt.view.rentalPage){
        a.x+=offset;b.x+=offset;a.y+=offset;b.y+=offset;
        pos.y+=offset;face.color=chosen;
    }else list->AddRectFilled({a.x+offset,a.y+offset},{b.x+offset,b.y+offset},ink);
    list->AddRectFilled(a,b,face.color);
    list->AddRect(a,b,hot?ImGui::GetColorU32(ui::orange):ink,0,(hot?2.8f:2.f)*std::max(1.f,.08f*em));
    oldShopLabel(raw,style,{a.x+(pos.x-face.a.x),pos.y},"RENTAL",wrap,ink);
}

// Split only the rental catalog. SHOP retains the entire native area.
static contract::MenuControls::Begin oldRentalGrid=nullptr;
static float companyTabs(RentalPass& pass,ImVec2 origin,ImVec2 bounds,std::span<const RentalCompany> companies){
    const float h=pass.tabHeight;
    if(!(h>0 && bounds.x>=4*h && bounds.y>=3*h) || companies.empty())return 0;
    auto position=code<contract::MenuControls::Position>(menu::binding.position);
    auto measure=code<ui::View::MeasureButton>(layout.measureButton);
    auto extent=[&](const char* text){
        auto bits=measure(1,text,0.f);
        ImVec2 size;memcpy(&size,&bits,sizeof size);return size;
    };
    float widest=0,combined=0;
    size_t active=0;
    for(size_t i=0;i<companies.size();++i){
        if(rt.view.company==&companies[i])active=i;
        auto measured=extent(companies[i].tab).x;
        widest=std::max(widest,measured);combined+=measured+h;
    }
    const float gap=std::round(h*.24f),offset=std::round(h*.10f);
    const float left=origin.x+gap,right=origin.x+bounds.x-gap;
    const float width=widest+h;
    bool paged=combined+gap*(companies.size()-1)>right-left;
    bool compact=!paged && companies.size()*(width+gap)>right-left+gap;
    const float space=right-left-(paged?2*(h+gap):0);
    size_t count=paged?std::max<size_t>(1,size_t((space+gap)/(width+gap))):companies.size();
    const size_t first=(active/count)*count,last=std::min(first+count,companies.size());
    auto list=ImGui::GetWindowDrawList();
    auto ink=pass.tabInk;
    auto button=[&](const char* id,const char* text,float x,float w,bool selected,bool enabled){
        ImVec2 a{x,origin.y+gap},size{w,h};
        uint64_t packed;memcpy(&packed,&size,sizeof packed);
        position(a);
        bool hot=false;
        bool pressed=enabled && oldShopTab(id,packed,&hot,0);
        auto face=selected?IM_COL32(232,100,30,255):IM_COL32(205,182,128,255);
        if(selected){a.x+=offset;a.y+=offset;}
        else if(enabled)list->AddRectFilled({a.x+offset,a.y+offset},{a.x+w+offset,a.y+h+offset},ink);
        auto edge=enabled?ink:IM_COL32(121,110,89,150);
        list->AddRectFilled(a,{a.x+w,a.y+h},face);
        list->AddRect(a,{a.x+w,a.y+h},hot?ImGui::GetColorU32(ui::orange):edge,0,0,std::max(1.f,h*(hot?.082f:.056f)));
        auto label=extent(text);
        list->PushClipRect(a,{a.x+w,a.y+h},true);
        oldShopLabel(Ptr(list),1,{a.x+std::max(0.f,(w-label.x)/2),a.y+(h-label.y)/2},text,0,edge);
        list->PopClipRect();
        return pressed;
    };
    ImGui::PushID("##mmCompanies");
    if(paged){
        if(button("##prev","<",left,h,false,first>0))pass.nextCompany=&companies[first-1];
        if(button("##next",">",right-h,h,false,last<companies.size()))pass.nextCompany=&companies[last];
    }
    float x=left+(paged?h+gap:0);
    for(size_t i=first;i<last;++i){
        auto& c=companies[i];
        float w=compact?extent(c.tab).x+h:std::min(width,space);
        if(button(c.id,c.tab,x,w,i==active,true) && i!=active)pass.nextCompany=&c;
        x+=w+gap;
    }
    ImGui::PopID();
    float used=h+2*gap+offset;
    list->AddLine({left,origin.y+used},{right,origin.y+used},ink,std::max(1.f,h*.035f));
    position({origin.x,origin.y+used});
    return used;
}
static bool stationGrid(const char* label,const ImVec2& size,ImGuiChildFlags child,ImGuiWindowFlags window){
    auto p=stationRental;
    if(!p || p->leaving || !label || strcmp(label,"magnets") || ImGui::GetCurrentWindow()->SkipItems)
        return oldRentalGrid(label,size,child,window);
    auto origin=ImGui::GetCursorScreenPos();
    float used=companyTabs(*p,origin,size,rentalCompanies);
    auto& pending=ImGui::GetCurrentContext()->NextWindowData;
    auto saved=pending;pending.ClearFlags();
    ImVec2 bounds{size.x,size.y-used};
    float funding=rt.view.rentalFunding(rt.g,{origin.x,origin.y+used},bounds,p->ctx.scale,
        (ImFont*)p->ctx.font_regular,(ImFont*)p->ctx.font_bold);
    pending=saved;
    // Preserve independent native scrolling, including when the attachment
    // catalog extends below the viewport. No cards sit behind the form.
    return oldRentalGrid(rt.view.company->id,{bounds.x,bounds.y-funding},child,window);
}
