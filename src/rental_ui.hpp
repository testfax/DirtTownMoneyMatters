// Part of View. Use the same game artwork, input formatter and controls as
// SHOP. A pending choice lives only here. The fleet lives in the contract.
bool rentalPage=false,spawnSheet=false,partsPage=false,fitTilt=false;
char contribution[64]{};
string machineChoice,partChoice,fitChoice;
uint32_t leaseChoice=0;
// Points into the static company directory. Changing tabs is local to the
// operator. It never modifies a lease, outstanding request or shared funds.
const RentalCompany* company=&rentalCompanies[0];
void selectCompany(const RentalCompany& next){
    if(company==&next)return;
    company=&next;
    pickRental({},0);
}

static string duration(uint32_t ticks){
    unsigned t=(ticks+rentalHz-1)/rentalHz;
    char label[24];
    snprintf(label,sizeof label,"%u:%02u:%02u",t/3600,t/60%60,t%60);
    return label;
}
// The native pinned Jobs overview is anchored to the top right. Its
// Begin callback and the HUD pass can run in either order. Share one
// size calculation and never accumulate offsets on successive frames.
struct TimerLayout {
    float font,padX,padY,gap;
    float height()const{return font+2*padY;}
};
static TimerLayout timerLayout(V screen,float scale){
    float k=std::clamp(std::min({scale,screen.x/910,screen.y/664}),.58f,1.9f);
    return {std::ceil(19*k),std::ceil(15*k),std::ceil(8*k),std::ceil(6*k)};
}
V jobsInset{12,12};
bool jobsSpacing=false;
static const Rental* timedRental(const Session& g){
    if(!g.drivenLease || !g.armed() || g.mismatch())return nullptr;
    auto it=g.book->leases.find(g.drivenLease);
    if(it==g.book->leases.end() || it->second.instance.empty())return nullptr;
    return &it->second;
}
void reserveTimer(const Session& g,V screen,float scale,ImGuiNextWindowData& n){
    if(screen.x<480 || screen.y<320 || !timedRental(g) ||
       !(n.HasFlags&ImGuiNextWindowDataFlags_HasPos) || n.PosCond!=ImGuiCond_Always ||
       n.PosPivotVal.x!=1 || n.PosPivotVal.y!=0)return;
    V inset{screen.x-n.PosVal.x,n.PosVal.y};
    if(!(inset.x>=0 && inset.x<screen.x*.25f && inset.y>=0 && inset.y<screen.y*.25f))return;
    jobsInset=inset;
    auto box=timerLayout(screen,scale);
    n.PosVal.y=std::ceil(n.PosVal.y+box.height()+box.gap);
}
static string timerLabel(const RentalCompany* owner,uint32_t leaseId,uint32_t ticks){
    return string(owner?owner->tab:"RENTAL")+"  /  "+rentalNumber(leaseId)+"  "+duration(ticks);
}
// Return the available width for rescue and host notices.
float drivingTime(const Session& g,V screen,float scale){
    auto lease=timedRental(g);
    if(!lease)return screen.x;
    uint32_t left=lease->left(g.rentalClock);
    auto label=timerLabel(lease->company,g.drivenLease,left);
    auto box=timerLayout(screen,scale);
    auto font=type()?type():I::GetFont();
    auto size=font->CalcTextSizeA(box.font,FLT_MAX,0,label.c_str());
    float width=std::ceil(size.x)+2*box.padX;
    float right=screen.x-jobsInset.x,top=jobsInset.y;
    // If a changed build removes the verified call, keep the native
    // window untouched and use the nearest free space beside it.
    if(!jobsSpacing){
        auto jobs=I::FindWindowByName("mission");
        if(jobs && (jobs->Active || jobs->WasActive) && jobs->Pos.y<top+box.height()+box.gap){
            if(jobs->Pos.x>=width+box.gap)right=jobs->Pos.x-box.gap;
            else top=jobs->Pos.y+jobs->Size.y+box.gap;
        }
    }
    float x=std::floor(right-width),y=std::floor(top);
    auto d=I::GetForegroundDrawList();
    d->AddRectFilled({x,y},{x+width,y+box.height()},IM_COL32(23,29,28,235),box.padY*.5f);
    d->AddText(font,box.font,{x+box.padX,y+box.padY},
               left<=300*rentalHz?IM_COL32(255,162,85,255):IM_COL32_WHITE,label.c_str());
    return std::max(0.f,x-box.gap);
}
// The native catalog receives only the space above this band. Both
// columns are siblings of the catalog, independent of the order ticket.
float rentalFunding(Session& g,V origin,V bounds,float scale,ImFont* body,ImFont* heading){
    if(company->empty() || !body || !heading || !(bounds.x>=160 && bounds.y>=128 && scale>0))return 0;
    auto& b=*g.book;
    auto saved=I::GetCursorScreenPos();
    auto savedBold=bold;
    float before=s;
    s=std::min({scale,bounds.x/630.f,bounds.y/425.f});
    bold=heading;
    Theme theme(s);
    I::PushFont(body,16*s);
    const float gap=std::ceil(8*s),inset=std::ceil(16*s);
    const float col=std::floor((bounds.x-2*gap-2*inset)/2);
    const float lineHeight=I::GetTextLineHeight();
    const float form=std::ceil(lineHeight+I::GetFrameHeight()+36*s+2*gap+3);
    const float header=std::ceil(lineHeight+s+2*gap+2);
    const float height=header+std::max(form,4*(lineHeight+gap));
    const float reserve=height+4*gap;
    const float top=origin.y+bounds.y-reserve+gap;
    auto d=I::GetWindowDrawList();
    const float left=origin.x+gap,right=left+col+2*inset;
    d->AddLine({left,top},{right+col,top},I::GetColorU32(ink),std::max(1.f,1.7f*s));
    d->AddLine({right-inset,top+inset},{right-inset,top+inset+height},I::GetColorU32(line),std::max(1.f,s));
    constexpr auto fixed=ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse;
    I::SetCursorScreenPos({left,top+inset});
    if(I::BeginChild("##mmPool",{col,height},0,fixed)){
        section("Rental Money Pool",ink);rule(orange,1);
        I::SetCursorPosY(header);
        pair("Available",cash(b.pool),b.pool<0?red:teal);
        I::SetNextItemWidth(-1);
        bool enter=entry("##contribute","Amount",contribution,s,ImGuiInputTextFlags_EnterReturnsTrue|
            ImGuiInputTextFlags_CallbackCharFilter|ImGuiInputTextFlags_CallbackEdit,editAmount);
        Cash v=0;
        bool entered=parse(contribution,ceiling,v) && v>0;
        bool funded=entered && b.canDonate(g.self,v);
        if(entered && !funded){
            I::GetWindowDrawList()->AddRect(I::GetItemRectMin(),I::GetItemRectMax(),I::GetColorU32(red),0,std::max(1.f,s));
            if(I::IsItemHovered())I::SetTooltip("%s",reason(Funds));
        }
        bool ok=g.ready() && !g.sent && g.rentalSupported && g.rentalPlayers() && !spawnSheet &&
            funded && validBalance(v+b.pool);
        I::BeginDisabled(!ok);
        bool submit=action("Add to Pool",-1,36*s);
        I::EndDisabled();
        if(ok && (submit || enter)){g.buy("pool",v,Deposit);contribution[0]=0;}
    }
    I::EndChild();
    I::SetCursorScreenPos({right,top+inset});
    if(I::BeginChild("##mmContributors",{col,height},0,fixed)){
        const auto& rows=b.poolActivity;
        const bool scrolling=rows.size()>4;
        const float gainsRight=col-(scrolling?std::ceil(I::GetStyle().ScrollbarSize)+gap:0.f);
        // Keep the name and the two amounts in separate columns. Reserve
        // the same space for each amount even when the other is blank.
        const float lossesRight=std::floor(gainsRight*.70f);
        const float cellWidth=gainsRight-lossesRight-gap;
        const float nameWidth=lossesRight-cellWidth-2*gap;
        I::PushFont(type(),16*s);
        auto width=[](const char* label){return I::CalcTextSize(label).x;};
        const char* title="Pool Contributors";
        float headerScale=std::min((lossesRight-gap-2)/(width(title)+width("Losses")),
                                   (cellWidth-1)/width("Gains"));
        if(headerScale<1){
            I::PopFont();
            I::PushFont(type(),16*s*headerScale);
        }
        I::TextUnformatted(title);
        I::SameLine(lossesRight-width("Losses"));I::TextUnformatted("Losses");
        I::SameLine(gainsRight-width("Gains"));I::TextUnformatted("Gains");
        I::PopFont();rule(orange,1);
        I::SetCursorPosY(header);
        const float rowHeight=std::floor(I::GetContentRegionAvail().y/4);
        ImGuiWindowFlags scroll=ImGuiWindowFlags_NoSavedSettings;
        if(scrolling)scroll|=ImGuiWindowFlags_AlwaysVerticalScrollbar;
        if(I::BeginChild("##mmActivityRows",{0,4*rowHeight},0,scroll)){
            if(rows.empty())I::TextDisabled("No contributions yet.");
            I::PushStyleVar(ImGuiStyleVar_ItemSpacing,V{gap,0});
            ImGuiListClipper clip;
            clip.Begin(int(rows.size()),rowHeight);
            while(clip.Step()){
                auto row=std::next(rows.begin(),clip.DisplayStart);
                for(int i=clip.DisplayStart;i<clip.DisplayEnd;++i,++row){
                    const auto& [id,entry]=*row;
                    const auto start=I::GetCursorScreenPos();
                    if(!I::IsRectVisible({col,rowHeight})){I::Dummy({0,rowHeight});continue;}
                    auto p=b.people.find(id);
                    auto name=p==b.people.end()?std::to_string(id):p->second.name;
                    const float y=start.y+std::floor((rowHeight-lineHeight)/2);
                    V a{start.x,y},z{start.x+nameWidth,y+lineHeight};
                    auto list=I::GetWindowDrawList();
                    I::RenderTextEllipsis(list,a,z,z.x,name.data(),name.data()+name.size(),nullptr);
                    if(I::IsMouseHoveringRect(a,z) && width(name.c_str())>nameWidth)
                        I::SetTooltip("%s",name.c_str());
                    auto amount=[&](Cash value,float edge,Color color){
                        if(!value)return;
                        const auto text=cash(value);
                        const float w=width(text.c_str());
                        if(w>cellWidth)I::PushFont(body,std::max(1.f,std::floor(16*s*(cellWidth-1)/w)));
                        I::SetCursorScreenPos({start.x+edge-width(text.c_str()),
                            start.y+std::floor((rowHeight-I::GetTextLineHeight())/2)});
                        I::TextColored(color,"%s",text.c_str());
                        if(w>cellWidth){
                            I::PopFont();
                            if(I::IsItemHovered())I::SetTooltip("%s",text.c_str());
                        }
                    };
                    amount(entry.losses,lossesRight,red);
                    amount(entry.gains,gainsRight,teal);
                    const float bottom=start.y+rowHeight-1;
                    list->AddLine({start.x,bottom},{start.x+gainsRight,bottom},I::GetColorU32(ui::inset),std::max(1.f,s));
                    I::SetCursorScreenPos({start.x,start.y+rowHeight});I::Dummy({0,0});
                }
            }
            I::PopStyleVar();
        }
        I::EndChild();
    }
    I::EndChild();
    I::SetCursorScreenPos(saved);I::PopFont();s=before;bold=savedBold;
    return reserve;
}
void pickRental(const string& key,uint32_t id){
    machineChoice=key;leaseChoice=id;partChoice.clear();fitChoice.clear();
    dismissSetup();partsPage=fitTilt=false;
}
void closeRental(){
    dismissSetup();rentalPage=partsPage=fitTilt=false;
}
// The station renders the original category tabs, artwork, selection ring,
// price badges, navigation and scrolling. Only its order ticket changes.
string rentalKey()const{return partsPage?partChoice:machineChoice;}
void selectedOffer(bool parts,const string& key,const Session* session=nullptr){
    string target;
    if(company->byPrice() && !key.empty()){
        if(!session)return;
        auto item=session->items.find(key);
        if(item==session->items.end())return;
        if(parts){
            target=session->forAttachment(*company,key,machineChoice);
            if(target.empty())return;
        }else if(!session->rentalOffer(*company,item->second))return;
    }else if(!key.empty() && !company->offers(parts?Category::Attachments:Category::Vehicles,key))return;
    if(partsPage==parts && rentalKey()==key)return;
    bool entering=parts && !partsPage;
    dismissSetup();fitChoice.clear();partsPage=parts;
    if(entering)leaseChoice=0; // Near Forward Station is the initial destination.
    if(parts){
        partChoice=key;
        if(!key.empty() && !company->byPrice()){
            auto machine=company->machine(machineChoice);
            if(!machine || !machine->fits(key))target=company->forPart(key)->key;
        }
        if(!target.empty() && machineChoice!=target){machineChoice=target;leaseChoice=0;}
    }else pickRental(key,0);
}
// Per-copy inputs to Dirt Town's Delivery Settings popup. These pointers are
// used synchronously, only while the station is drawing this frame.
struct Delivery {
    const Item& machine;
    std::vector<const Item*> tools;
    int selected=-1;
    bool arm=false,tilt=false,enabled=false;
    int gate=-1;
};
using DrawDelivery=bool(*)(Delivery&,V,V);
DrawDelivery drawDelivery=nullptr;
void (*moveRental)(uint32_t,const Rental&,Kind)=nullptr;
ImGuiID rentalPopup=0;
void dismissSetup(){
    spawnSheet=false;
    // The station can disappear while the popup is still open. Only retire
    // our own entry, never an unrelated game popup or an active BeginPopup.
    if(rentalPopup){
        auto ctx=I::GetCurrentContext();
        if(ctx && ctx->OpenPopupStack.Size>ctx->BeginPopupStack.Size &&
           ctx->OpenPopupStack.back().PopupId==rentalPopup)
            I::ClosePopupToLevel(ctx->OpenPopupStack.Size-1,false);
        rentalPopup=0;
    }
}
int fitGate=-1;
void beginSetup(const Rental& lease){
    dismissSetup();
    fitGate=lease.model=="hauler"?(lease.gate<0?1:lease.gate):-1;
    fitChoice=standardTool(lease.model);
    fitTilt=partsPage && partChoice=="tiltrotator" && lease.options.count(partChoice);
    if(partsPage && lease.options.count(partChoice) && lease.allows(partChoice))fitChoice=partChoice;
    spawnSheet=true;
}
void deliveryPopup(Session& g,V a,V b){
    auto entry=g.book->leases.find(leaseChoice);
    auto item=g.items.find(machineChoice);
    if(!spawnSheet || !drawDelivery || entry==g.book->leases.end() || !entry->second.ready() || !entry->second.left(g.rentalClock) ||
       entry->second.model!=machineChoice || item==g.items.end() || entry->second.company!=company ||
       !g.availableMachine(entry->second)){
        dismissSetup();return;
    }
    auto& lease=entry->second;
    Delivery data{item->second,{}};
    auto add=[&](const string& key){
        if(!lease.allows(key) || !g.toolAvailable(machineChoice,key))return;
        if(key==fitChoice)data.selected=int(data.tools.size());
        data.tools.push_back(&g.items.at(key));
    };
    auto standard=standardTool(machineChoice);
    if(!standard.empty())add(string(standard));
    for(auto& [key,number]:lease.options)if(key!=standard)add(key);
    if(company->byPrice() && data.selected<0 && !data.tools.empty()){
        data.selected=0;fitChoice=data.tools.front()->key;
    }
    data.arm=lease.options.count("tiltrotator") && g.toolAvailable(machineChoice,"tiltrotator");
    data.tilt=data.arm && fitTilt;
    if(machineChoice=="hauler" && g.gateSupported)data.gate=fitGate;
    data.enabled=g.ready() && !g.sent && g.rentalSupported && g.rentalPlayers() &&
        (standard.empty() || data.selected>=0) && lease.allows(fitChoice) && data.tilt==fitTilt;
    I::PushID("##mmDelivery");
    I::PushID(int(leaseChoice));
    constexpr auto name="delivery settings";
    auto id=I::GetID(name);
    if(!rentalPopup){
        I::OpenPopup(name);
        rentalPopup=id;
    }
    bool active=id==rentalPopup && I::IsPopupOpen(name);
    bool confirm=active && drawDelivery(data,a,b);
    bool open=active && I::IsPopupOpen(name);
    I::PopID();I::PopID();
    if(data.selected>=0 && size_t(data.selected)<data.tools.size())
        fitChoice=data.tools[data.selected]->key;
    fitTilt=data.arm && data.tilt;
    fitGate=data.gate;
    if(!open || confirm)dismissSetup();
    if(confirm && data.enabled && !open && lease.allows(fitChoice) &&
       (standard.empty() || (data.selected>=0 && size_t(data.selected)<data.tools.size())) &&
       (!fitTilt || lease.options.count("tiltrotator")))
        g.buy(std::to_string(leaseChoice)+"/"+fitChoice+
            (fitTilt?"+tiltrotator":fitGate==1?"+tailgate":fitGate==0?"+no-tailgate":""),0,Dispatch);
}
void rentalHeading(const Session& g){
    I::PushFont(heavy(),16*s);
    float width=I::GetContentRegionAvail().x;
    float gap=I::GetStyle().ItemSpacing.x;
    float swatch=32*s;
    I::PushTextWrapPos(I::GetCursorPosX()+width-swatch-gap);
    I::TextUnformatted(company->name);
    I::PopTextWrapPos();
    if(company->empty()){I::PopFont();return;}
    I::SameLine(0,gap);
    // The fleet color is informational. No button, picker or mouse target.
    auto a=I::GetCursorScreenPos();
    V b{a.x+swatch,a.y+I::GetTextLineHeight()};
    auto d=I::GetWindowDrawList();
    const auto& rgb=g.fleet.color(*company);
    d->AddRectFilled(a,b,I::GetColorU32(Color{rgb[0],rgb[1],rgb[2],1}),2*s);
    d->AddRect(a,b,I::GetColorU32(soft),2*s,std::max(1.f,s));
    I::Dummy({swatch,b.y-a.y});
    I::PopFont();
}
// Use one line for the machine and its ready copies, including when a
// second player rents or dispatches a copy while this ticket is open.
void rentalFitRow(Session& g,const string& machine){
    auto& b=*g.book;
    constexpr auto station="Near Forward Station";
    auto fits=[&](const Rental& l){
        if(l.company!=company || !l.ready() || !l.left(g.rentalClock))return false;
        if(partChoice.empty())return l.model==machineChoice;
        return g.availableMachine(l) && g.toolAvailable(l.model,partChoice);
    };
    auto label=[&](uint32_t id,const Rental& l){
        auto i=g.items.find(l.model);
        auto title=i==g.items.end()?l.model:i->second.title;
        return rentalNumber(id)+"   "+title+"   "+duration(l.left(g.rentalClock));
    };
    auto selected=b.leases.find(leaseChoice);
    if(selected==b.leases.end() || !fits(selected->second))leaseChoice=0;
    string current=leaseChoice?label(leaseChoice,selected->second):station;
    if(!leaseChoice && !machine.empty()){
        auto detail=current+"   /   Fits "+machine;
        if(I::CalcTextSize(detail.c_str()).x+I::GetTextLineHeight()+12*s<I::GetContentRegionAvail().x)current=detail;
    }
    I::PushStyleVar(ImGuiStyleVar_FramePadding,V{4*s,0});
    I::SetNextItemWidth(-1);
    bool open=I::BeginCombo("##readyRental",current.c_str());
    I::PopStyleVar();
    if(open){
        if(I::Selectable(station,!leaseChoice))leaseChoice=0;
        for(auto& [id,l]:b.leases)if(fits(l)){
            auto option=label(id,l)+"###copy"+std::to_string(id);
            if(I::Selectable(option.c_str(),id==leaseChoice)){
                machineChoice=l.model;leaseChoice=id;
            }
        }
        I::EndCombo();
    }
}
// Draw the shortfall within the same control. Never add a layout row
// when the selection, pool balance or player count changes.
bool rentButton(const char* label,bool enabled,Cash shortfall){
    const float height=34*s;
    const bool shortOnFunds=shortfall>0;
    constexpr auto left="Still needed";
    string amount;
    float size=I::GetFontSize();
    bool caption=true;
    if(shortOnFunds){
        amount=cash(shortfall);
        float available=std::max(1.f,I::GetContentRegionAvail().x-1-24*s);
        float a=I::CalcTextSize(left).x,b=I::CalcTextSize(amount.c_str()).x;
        I::PushFont(heavy(),height/1.45f);
        string title=label;
        for(char& c:title)c=char(std::toupper((unsigned char)c));
        float middle=I::CalcTextSize(title.c_str()).x;
        if(measureButton){
            auto metrics=measureButton(7,title.c_str(),0.f);
            float measured;memcpy(&measured,&metrics,sizeof measured);
            if(std::isfinite(measured))middle=std::max(middle,measured);
        }
        I::PopFont();
        // On small boards give the shortfall priority over the caption.
        caption=2*std::max(a,b)+middle+24*s<=available;
        size*=std::min(1.f,available/(a+b+10*s));
    }
    I::BeginDisabled(!enabled);
    bool clicked=action(caption?label:" ",-1,height,enabled);
    I::EndDisabled();
    if(shortOnFunds && I::IsItemVisible()){
        auto a=I::GetItemRectMin(),b=I::GetItemRectMax();
        auto d=I::GetWindowDrawList();
        I::PushFont(I::GetFont(),size);
        float y=std::floor((a.y+b.y-I::GetTextLineHeight())*.5f);
        float right=b.x-10*s-I::CalcTextSize(amount.c_str()).x;
        d->AddText({a.x+10*s,y},I::GetColorU32(ink),left);
        d->AddText({right,y},I::GetColorU32(red),amount.c_str());
        I::PopFont();
    }
    return enabled && clicked;
}
template<class Draw>void rentalOrders(Session& g,Draw& draw){
    auto& b=*g.book;
    auto titleOf=[&](const string& k){auto i=g.items.find(k);return i!=g.items.end()?i->second.title:k;};
    const auto players=g.rentalPlayers();
    const bool usable=g.ready() && !g.sent && g.rentalSupported && players;
    rentalHeading(g);
    if(company->empty())return;
    const auto key=rentalKey();
    auto chosen=b.leases.find(leaseChoice);
    if(chosen==b.leases.end() || chosen->second.company!=company || chosen->second.model!=machineChoice || !chosen->second.ready() || !chosen->second.left(g.rentalClock)){
        dismissSetup();leaseChoice=0;fitChoice.clear();
        if(!partsPage)for(auto& [id,l]:b.leases)if(l.company==company && l.model==machineChoice && l.ready() && l.left(g.rentalClock)){leaseChoice=id;break;}
    }
    auto title=partsPage?"RENTAL  /  ATTACHMENTS":"RENTAL  /  MACHINES";
    section(title,teal);
    if(g.sent || (!g.notice.empty() && g.current-g.noticeAt<4500)){
        I::SameLine();
        lineText(g.sent?"Waiting for the host...":g.notice,I::GetContentRegionAvail().x,soft);
    }
    rule(teal);
    auto item=g.items.find(key);
    auto preview=item;
    if(preview!=g.items.end()){
        V a=I::GetCursorScreenPos(),size{I::GetContentRegionAvail().x,111*s};
        I::Dummy(size);V end{a.x+size.x,a.y+size.y};
        if(I::IsItemVisible()){
            auto list=I::GetWindowDrawList();list->PushClipRect(a,end,true);
            draw(preview->second,list,a,end);list->PopClipRect();
        }
    }
    if(!key.empty() && item!=g.items.end()){
        auto price=b.rentalPrice(item->second,players,company);
        bool included=partsPage && !company->byPrice() && b.includedTool(item->second);
        bool freeExtra=partsPage && b.freeTool(item->second,*company);
        I::PushFont(heavy(),21*s);
        lineText(item->second.title,I::GetContentRegionAvail().x,ink);
        I::PopFont();
        if(partsPage)rentalFitRow(g,titleOf(machineChoice));
        else I::TextWrapped("%s from spawn",timeLabel(g.settings.rentalSeconds," in-game").c_str());
        bool owned=partsPage && leaseChoice && b.leases.at(leaseChoice).options.count(key);
        bool loose=partsPage && !leaseChoice;
        bool eligible=g.rentalOffer(*company,item->second) &&
            (!partsPage || (loose?g.looseToolAvailable(key):g.toolAvailable(machineChoice,key) && !owned));
        pair(!partsPage && b.quantity(key)?"Price (25% off)":"Rental price",included?"Included":freeExtra?"No charge":price?cash(price):"Unavailable");
        bool can=usable && drawDelivery && eligible && (price || freeExtra) && !included && (!price || b.pool>=price);
        Cash shortfall=!owned && !included && price>0 && price>b.pool?price-b.pool:0;
        if(rentButton(included?"Included":owned?"Rented":partsPage?"Rent Attachment":"Rent",can,shortfall)){
            if(loose)g.buy(string(company->id)+"/"+key,price,HireLoose);
            else if(partsPage)g.buy(std::to_string(leaseChoice)+"/"+key,price,HirePart);
            else g.buy(key,price,Hire);
        }
        if(!drawDelivery)I::TextWrapped("Delivery Settings unavailable on this build.");
        // A ready copy adds a control to this slot without moving Rented Items.
        // Anchor the next row even if the native font rounds to a different height.
        float next=I::GetCursorPosY()+std::ceil(34*s+I::GetStyle().ItemSpacing.y);
        if(loose && key=="tiltrotator"){
            lineText("Select a ready excavator to fit the tiltrotator.",I::GetContentRegionAvail().x,soft);
        }else if(loose && !included){
            lineText(timeLabel(g.settings.rentalSeconds," in-game")+" from delivery",I::GetContentRegionAvail().x,soft);
        }else if(leaseChoice && (!partsPage || owned || included)){
            bool spawn=drawDelivery && usable && !spawnSheet && g.availableMachine(b.leases.at(leaseChoice));
            I::BeginDisabled(!spawn);
            if(action("Spawn",-1,34*s,false) && spawn)beginSetup(b.leases.at(leaseChoice));
            I::EndDisabled();
        }
        I::SetCursorPosY(next);
    }else I::TextWrapped("Select a picture on the board to see the rental price and options.");
    I::Spacing();rule(ink,2);I::Spacing();
    section("RENTED ITEMS",ink);rule(orange,1);
    // Keep the hire ID for billing and actions. Only the live carrier
    // determines where a mounted tool appears in the list.
    struct ToolRow {uint32_t hire;string key,label;};
    struct Carrier {string title;vector<string> tools;};
    std::map<uint32_t,vector<string>> mounted,available;
    std::map<string,Carrier> other;
    vector<ToolRow> ground,station;
    vector<string> transient;
    std::set<uint32_t> returning;
    if(b.stage)for(auto& [seq,p]:b.previous)
        if(p.instance.empty() && p.stamp==b.maps[b.stage-1].stamp)returning.insert(p.lease);
    for(auto& [id,l]:b.leases)if(l.company==company){
        auto label=[&](const string& part){return l.toolNumber(id,part)+"   "+titleOf(part);};
        for(auto& [part,number]:l.options)if(!l.tools.count(part)){
            if(part=="tiltrotator" && l.tilt && !l.instance.empty())mounted[id].push_back(label(part));
            else available[id].push_back(label(part));
        }
        for(auto& [part,t]:l.tools){
            auto text=label(part);
            if(l.standalone)text=titleOf(part);
            if(t.instance.empty()){
                if(t.requester || returning.count(id))transient.push_back((l.standalone?rentalNumber(id)+"   ":string{})+text+"   Moving...");
                else station.push_back({id,part,text});
                continue;
            }
            auto at=g.toolLocation?g.toolLocation(id,part,t):ToolLocation{};
            if(l.standalone && at.state!=ToolLocation::Loose)
                text=rentalNumber(id)+"   "+duration(l.left(g.rentalClock))+"   "+text;
            if(at.state==ToolLocation::Loose)ground.push_back({id,part,text});
            else if(at.state==ToolLocation::Mounted){
                auto target=b.leases.find(at.lease);
                if(target!=b.leases.end() && target->second.company==company)
                    mounted[at.lease].push_back(text);
                else{
                    auto& carrier=other[at.instance];
                    carrier.title=at.machine+(at.lease?" "+rentalNumber(at.lease):"");
                    carrier.tools.push_back(text);
                }
            }else transient.push_back(text+"   Locating...");
        }
    }
    auto branch=[&](float& top,float height){
        V p=I::GetCursorScreenPos();
        auto d=I::GetWindowDrawList();
        auto color=I::GetColorU32(line);
        float mid=p.y+height*.5f;
        d->AddLine({p.x-18*s,top},{p.x-18*s,mid},color,std::max(1.f,1.4f*s));
        d->AddLine({p.x-18*s,mid},{p.x-6*s,mid},color,std::max(1.f,1.4f*s));
        top=mid;
    };
    auto children=[&](const vector<string>& tools){
        float top=I::GetCursorScreenPos().y-I::GetStyle().ItemSpacing.y;
        I::Indent(28*s);
        I::PushStyleColor(ImGuiCol_Text,teal);
        for(auto& name:tools){
            branch(top,I::GetTextLineHeight());
            I::TextWrapped("%s",name.c_str());
        }
        I::PopStyleColor();I::Unindent(28*s);
    };
    // Put machine controls on the numbered line. If a narrow ticket needs
    // another line, keep the tool tree directly beneath its parent.
    const float height=29*s,gap=I::GetStyle().ItemSpacing.x;
    I::PushFont(heavy(),height/1.45f);
    float buttonWidth=0;
    for(auto name:{"RESPAWN","DESPAWN","SPAWN"}){
        float width=I::CalcTextSize(name).x;
        if(measureButton){
            auto metrics=measureButton(7,name,0.f);
            float gameWidth;memcpy(&gameWidth,&metrics,sizeof gameWidth);
            if(std::isfinite(gameWidth) && gameWidth>0)width=gameWidth;
        }
        buttonWidth=std::max(buttonWidth,width+18*s);
    }
    I::PopFont();
    auto inlineWidth=[&](const string& text,bool two){
        float controls=two?buttonWidth*2+gap:buttonWidth;
        return I::CalcTextSize(text.c_str()).x+gap+controls<=I::GetContentRegionAvail().x?controls:0.f;
    };
    auto inlineLabel=[&](const string& text,float width,Color color){
        float x=I::GetCursorPosX()+I::GetContentRegionAvail().x-width;
        I::AlignTextToFramePadding();I::TextColored(color,"%s",text.c_str());I::SameLine(x);
    };
    std::set<string> seen;
    for(auto& [first,model]:b.leases){
        if(model.company!=company || model.standalone || !seen.insert(model.model).second)continue;
        if(seen.size()>1)rule(line,1);
        I::PushFont(heavy(),17*s);
        pair(titleOf(model.model),"x"+std::to_string(b.quantity(model.model,company)),teal);
        I::PopFont();
        for(auto& [id,l]:b.leases)if(l.company==company && l.model==model.model){
            I::PushID(int(id));
            auto incident=b.incidents.find(l.instance);
            bool rescue=incident!=b.incidents.end() && incident->second.kind==Overturn;
            auto row=rentalNumber(id)+"   "+duration(l.left(g.rentalClock));
            if(l.ready()){
                I::BeginDisabled(!l.left(g.rentalClock));
                row+=l.offsiteClock?"   Ready (clock running)":"   Ready";
                row+="###rentedCopy";
                if(I::Selectable(row.c_str(),id==leaseChoice))pickRental(l.model,id);
                I::EndDisabled();
            }else if(l.pending)pair(row,"Dispatching",soft);
            if(!l.instance.empty() && !l.pending){
                auto machine=company->machine(l.model);
                bool acceptsTools=machine?(!machine->included.empty() || !machine->parts.empty()):!l.options.empty();
                if(!mounted.count(id) && acceptsTools && g.emptyMount && g.emptyMount(id,l))
                    mounted[id].emplace_back("No Attachment Fitted");
                auto tools=mounted.find(id);
                auto status=rescue?"Rescue needed":"On site";
                auto info=row+"   "+status;
                float width=inlineWidth(info,!g.rescueActive());
                if(width)inlineLabel(info,width,rescue?red:ink);
                else{
                    pair(row,status,rescue?red:soft);
                    if(tools!=mounted.end())children(tools->second);
                }
                bool enabled=usable && !l.movingTool() && !returning.count(id) && !spawnSheet &&
                             l.left(g.rentalClock) && !g.recovery.serial;
                float half=(I::GetContentRegionAvail().x-I::GetStyle().ItemSpacing.x)*.5f;
                I::BeginDisabled(!enabled);
                bool respawn=false;
                if(!g.rescueActive()){
                    respawn=action("Respawn",half,height,false);
                    I::SameLine();
                }
                bool despawn=action("Despawn",-1,height,false);
                I::EndDisabled();
                if(enabled && (respawn || despawn)){
                    Kind kind=respawn?RentalRespawn:RentalDespawn;
                    if(moveRental)moveRental(id,l,kind);
                    else{
                        auto key=std::to_string(id)+"/"+l.instance;
                        if(!g.askRentalRecovery(key,kind))g.buy(key,0,kind);
                    }
                }
                if(width && tools!=mounted.end())children(tools->second);
                I::Spacing();
            }
            if(auto a=available.find(id);a!=available.end()){
                I::PushStyleColor(ImGuiCol_Text,soft);
                for(auto& name:a->second)I::TextWrapped("Available   %s",name.c_str());
                I::PopStyleColor();
            }
            I::PopID();
        }
    }
    if(seen.empty() && ground.empty() && station.empty() && other.empty() && transient.empty())
        I::TextDisabled("No rented items.");
    if(!other.empty()){
        rule(line,1);section("ON OTHER MACHINES",ink);
        for(auto& [instance,carrier]:other){
            I::TextWrapped("%s",carrier.title.c_str());children(carrier.tools);
        }
    }
    auto toolList=[&](const vector<ToolRow>& rows,bool loose){
        if(rows.empty())return;
        rule(line,1);section(loose?"ON THE GROUND":"AT THE STATION",ink);
        uint32_t previous=0;
        float top=0;
        for(auto& row:rows){
            auto& l=b.leases.at(row.hire);
            if(row.hire!=previous){
                auto info=rentalNumber(row.hire)+"   "+duration(l.left(g.rentalClock))+
                          (loose?"   On site":"   At station");
                I::TextUnformatted(info.c_str());
                top=I::GetCursorScreenPos().y-I::GetStyle().ItemSpacing.y;
                previous=row.hire;
            }
            I::Indent(28*s);
            auto& t=l.tools.at(row.key);
            auto key=t.actionKey(row.hire,row.key);
            I::PushID(key.c_str());
            auto width=inlineWidth(row.label,loose && !g.rescueActive());
            branch(top,width?height:I::GetTextLineHeight());
            if(width)inlineLabel(row.label,width,teal);
            else{
                I::PushStyleColor(ImGuiCol_Text,teal);
                I::TextWrapped("%s",row.label.c_str());I::PopStyleColor();
            }
            bool enabled=usable && !l.movingTool() && !returning.count(row.hire) && !spawnSheet &&
                         l.left(g.rentalClock) && !g.recovery.serial;
            I::BeginDisabled(!enabled);
            if(!loose || !g.rescueActive()){
                float half=(I::GetContentRegionAvail().x-I::GetStyle().ItemSpacing.x)*.5f;
                if(action("Spawn",loose?half:-1,height,false) && enabled)g.buy(key,0,ToolRespawn);
                if(loose)I::SameLine();
            }
            if(loose && action("Despawn",-1,height,false) && enabled)g.buy(key,0,ToolDespawn);
            I::EndDisabled();I::PopID();I::Unindent(28*s);I::Spacing();
        }
    };
    toolList(ground,true);toolList(station,false);
    if(!transient.empty()){
        rule(line,1);
        for(auto& text:transient)I::TextWrapped("%s",text.c_str());
    }
    I::Spacing();rule(ink,2);I::Spacing();
    if(players)I::TextWrapped("%u player%s   /   %u%% of shop price. Additional copies cost 25%% less.",players,players==1?"":"s",50+5*(players-1));
    else I::TextDisabled("Updating player count...");
}
template<class Draw>void rentalTicket(Session& g,V a,V b,float scale,ImFont* body,ImFont* heavyFont,Draw draw){
    // The parent is the open native station. Reuse its exact order-paper
    // bounds. Draw Delivery Settings after restoring the native style.
    float width=b.x-a.x,height=b.y-a.y;
    if(width<100 || height<90 || !body || !heavyFont)return;
    auto saved=I::GetCursorScreenPos();
    float before=s;auto savedBold=bold;
    s=std::max(.38f,std::min({scale,width/338.f,height/457.f}));bold=heavyFont;
    {
        Theme theme(s);I::PushFont(body,16*s);
        I::SetCursorScreenPos({a.x+11*s,a.y+11*s});
        I::PushID(company->id);
        if(I::BeginChild("##mmOrder",{width-22*s,height-22*s},0,ImGuiWindowFlags_NoSavedSettings)){
            rentalOrders(g,draw);
        }
        I::EndChild();I::PopID();
        I::SetCursorScreenPos(saved);I::PopFont();s=before;bold=savedBold;
    }
    if(spawnSheet || rentalPopup)deliveryPopup(g,a,b);
}
