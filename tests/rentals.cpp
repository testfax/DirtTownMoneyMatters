#include <random>
#include "ui.hpp"
#include "imgui_internal.h"
#include <fstream>
#include <cassert>
#include <iostream>
using namespace money;
static void flush(Session& g){
    for(unsigned j=0;j<200 && (g.io || !g.todo.empty());++j)g.advance([](int,const Record&){return false;});
    assert(!g.failure && !g.io && g.todo.empty());
}
static void sync(Session& host,Session& guest){
    for(unsigned i=0;i<128;++i){
        guest.current=host.current+=2100;
        Message m;
        if(guest.forHost(m)){
            assert(m.valid(m.size()));host.fromGuest(1,22,m);host.fromGuest(1,22,m);
            flush(host);
        }
        if(host.forGuest(1,m)){
            assert(m.valid(m.size()));host.dispatched(1,m,true);
            guest.fromHost(m);guest.fromHost(m);
        }
        if(!guest.sent && guest.ready() && guest.book->journal.size()==host.book->journal.size())return;
    }
    assert(false);
}
static Catalog fleet(){
    Catalog out;
    for(auto k:{"hauler","dozer","excavator","large_loader","compactor","truck"})out[k]={k,k,1234000};
    for(auto k:{"breaker","rock_claw","loader_planing_bucket","tipper"})out[k]={k,k,100000,Category::Attachments};
    for(auto& m:ironhornFleet){
        for(auto part:m.parts)out[string(part)]={string(part),string(part),100000,Category::Attachments};
        if(!m.included.empty())out[string(m.included)]={string(m.included),string(m.included),0,Category::Attachments,false};
    }
    return out;
}
static ToolLocation location;
static ToolLocation locate(uint32_t,const string&,const RentalTool&){return location;}
static std::map<string,ImVec2> controls;
static bool ticketButton(const char* caption,int,bool,float pad,const char*,float){
    ImVec2 p=ImGui::GetCursorScreenPos();

    auto width=ImGui::CalcTextSize(caption).x+pad*ImGui::GetFontSize();
    auto key=controls.count(caption)?"tool "+string(caption):string(caption);
    controls[key]={p.x+width*.5f,p.y+ImGui::GetFontSize()*.725f};
    return ImGui::InvisibleButton(caption,{width,ImGui::GetFontSize()*1.45f});
}
static uint64_t measure(int,const char* caption,float){
    ImVec2 size=ImGui::CalcTextSize(caption);
    uint64_t word;memcpy(&word,&size,sizeof word);return word;
}
static bool fixturePopup(ui::View::Delivery& data,ImVec2 a,ImVec2 b){
    // Simulate the native callback with a real ImGui popup and mouse input.
    ImGui::SetNextWindowPos(a);ImGui::SetNextWindowSize({b.x-a.x,b.y-a.y});
    if(!ImGui::BeginPopup("delivery settings",ImGuiWindowFlags_NoSavedSettings))return false;
    bool result=false;
    if(ticketButton("##abort",0,false,0,nullptr,0))ImGui::CloseCurrentPopup();
    for(size_t i=0;i<data.tools.size();++i){
        auto& key=data.tools[i]->key;
        if(ticketButton(key.c_str(),0,false,0,nullptr,0))data.selected=int(i);
    }
    if(data.arm){
        if(ticketButton("Coupler",0,false,0,nullptr,0))data.tilt=false;
        if(ticketButton("Tiltrotator",0,false,0,nullptr,0))data.tilt=true;
    }
    if(data.gate>=0){
        assert(data.machine.key=="hauler");
        if(ticketButton("Tailgate",0,false,0,nullptr,0))data.gate=1;
        if(ticketButton("No tailgate",0,false,0,nullptr,0))data.gate=0;
    }
    ImGui::BeginDisabled(!data.enabled);
    if(ticketButton("##order",0,false,0,nullptr,0)){
        assert(data.enabled);
        result=true;ImGui::CloseCurrentPopup();
    }
    ImGui::EndDisabled();
    ImGui::EndPopup();return result;
}
static void stationWindow(Session& g,uint32_t id){
    auto ctx=ImGui::CreateContext();auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;io.DeltaTime=1.f/60;
    auto font=io.Fonts->AddFontDefault();io.Fonts->Build();
    {
        ui::View heading;heading.bold=font;
        io.DisplaySize={960,540};
        for(auto& provider:rentalCompanies){
            heading.selectCompany(provider);
            ImGui::NewFrame();
            ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize(io.DisplaySize);
            ImGui::Begin("company color",nullptr,ui::flags);
            auto list=ImGui::GetWindowDrawList();
            int begin=list->VtxBuffer.Size;
            heading.rentalHeading(g);
            bool yellow=false,fleetRed=false,teal=false,gravel=false;
            for(int i=begin;i<list->VtxBuffer.Size;++i){
                auto color=list->VtxBuffer[i].col;
                yellow|=color==IM_COL32(242,230,46,255);
                fleetRed|=color==IM_COL32(232,0,0,255);
                teal|=color==IM_COL32(43,166,161,255);
                gravel|=color==IM_COL32(201,201,196,255);
            }
            bool blackridge=std::string_view(provider.id)=="blackridge";
            bool redstone=std::string_view(provider.id)=="redstone";
            assert(yellow==blackridge && fleetRed==redstone);
            assert(teal==(std::string_view(provider.id)=="ironhorn"));
            assert(gravel==(std::string_view(provider.id)=="gravel_creek"));
            if(!provider.empty()){
                auto configured=g.fleet;
                assert(g.fleet.set(size_t(&provider-rentalCompanies),"[1.000,0.100,1]"));
                begin=list->VtxBuffer.Size;
                heading.rentalHeading(g);
                bool updated=false;
                for(int j=begin;j<list->VtxBuffer.Size;++j)
                    updated|=list->VtxBuffer[j].col==IM_COL32(255,26,255,255);
                assert(updated);
                g.fleet=configured;
            }
            ImGui::End();ImGui::Render();
        }
        puts("PASS Ironhorn teal, Blackridge yellow, Redstone red, Gravel Creek gray swatches and empty company.");
    }
    ui::View v;v.rentalPage=true;
    v.drawDelivery=fixturePopup;v.nativeButton=ticketButton;v.measureButton=measure;
    std::set<string> drawn;
    string printed;
    float contentBottom=0;
    auto frame=[&](bool station=true){
        controls.clear();ImGui::NewFrame();
        if(station){
            ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize(io.DisplaySize);
            assert(ImGui::Begin("station board",nullptr,ui::flags));
            auto size=io.DisplaySize;
            ImGui::LogToBuffer();
            v.rentalTicket(g,{size.x*.61f,size.y*.1f},{size.x*.95f,size.y*.9f},1,font,font,[&](const Item& item,ImDrawList*,ImVec2,ImVec2){drawn.insert(item.key);});
            printed=ctx->LogBuffer.c_str();ImGui::LogFinish();
            auto ticket=ImGui::GetCurrentWindow()->DC.ChildWindows.front();
            contentBottom=ticket->DC.CursorMaxPos.y-ticket->Pos.y+ticket->Scroll.y;
            assert(printed.find("Rental Money Pool")==string::npos && printed.find("Pool Contributors")==string::npos);
            ImGui::End();
        }
        v.frame(g,station,1,font,font,[](const Item&,ImDrawList*,ImVec2,ImVec2){});
        assert(ctx->OpenPopupStack.Size==int(v.spawnSheet) && ctx->BeginPopupStack.empty());
        ImGui::Render();
    };
    auto click=[&](string control){
        frame();frame();assert(controls.count(control));
        auto pos=controls.at(control);
        io.AddMousePosEvent(pos.x,pos.y);frame();
        io.AddMouseButtonEvent(0,true);frame();frame();assert(!g.sent);
        io.AddMouseButtonEvent(0,false);frame();frame();
    };
    for(auto sz:{ImVec2{1280,720},ImVec2{1920,1080},ImVec2{2560,1440},ImVec2{1024,768},ImVec2{3840,2160}}){
        io.DisplaySize=sz;
        drawn.clear();v.pickRental("excavator",id);frame();frame();
        assert(v.rentalPage && v.leaseChoice==id);
        auto pool=g.book->pool;
        assert(controls.count("SPAWN") && controls.count("RENT"));
        auto spawn=controls.at("SPAWN"),rent=controls.at("RENT");
        auto baseline=contentBottom;
        g.book->pool=0;frame();frame();
        assert(controls.at("SPAWN").y==spawn.y && contentBottom==baseline);
        v.selectedOffer(false,"dozer");frame();frame();
        assert(!controls.count("SPAWN") && controls.at("RENT").y==rent.y && contentBottom==baseline);
        g.book->pool=pool;frame();frame();
        assert(!controls.count("SPAWN") && controls.at("RENT").y==rent.y && contentBottom==baseline);
        g.sent=991;frame();assert(contentBottom==baseline);g.sent=0;
        v.selectedOffer(false,"excavator");frame();frame();
        v.selectedOffer(true,"breaker");frame();frame();assert(v.partsPage && !v.leaseChoice && drawn.count("excavator") && drawn.count("breaker"));
        assert(contentBottom==baseline && !controls.count("SPAWN"));
        click("RENT ATTACHMENT");
        assert(g.sent && g.todo.size()==1 && g.todo.front().row.kind==HireLoose &&
               !strcmp(g.todo.front().row.key,"ironhorn/breaker"));
        g.sent=0;g.todo.clear();v.leaseChoice=id;frame();frame();
        assert(contentBottom==baseline && controls.at("SPAWN").y==spawn.y);
        v.selectedOffer(true,"rock_claw");frame();frame();
        assert(contentBottom==baseline && !controls.count("SPAWN"));
        g.book->pool=0;frame();frame();assert(contentBottom==baseline && !controls.count("SPAWN"));
        g.book->pool=pool;
        v.selectedOffer(false,"excavator");frame();
        click("SPAWN");assert(v.spawnSheet && v.fitChoice=="excavator_bucket" && !g.sent);
        assert(controls.count("##order") && controls.count("excavator_bucket") && controls.count("breaker"));
        assert(!controls.count("rock_claw") && !controls.count("Tiltrotator"));
        click("breaker");assert(v.fitChoice=="breaker" && !g.sent && v.spawnSheet);
        click("##abort");assert(!v.spawnSheet && !g.sent && !v.rentalPopup);
        v.selectedOffer(true,"breaker");v.leaseChoice=id;
        click("SPAWN");assert(v.spawnSheet && v.fitChoice=="breaker" && !g.sent);
        click("##order");
        assert(!v.spawnSheet && g.sent && g.todo.size()==1 && g.todo.front().row.kind==Dispatch);
        assert(g.todo.front().row.key==std::to_string(id)+"/breaker");
        g.todo.clear();g.sent=0;
    }
    puts("PASS stable Rent, Spawn and Rented Items rows across funds, readiness, host messages and attachment selections.");
    auto& lease=g.book->leases.at(id);
    lease.options.emplace("tiltrotator",id+20);
    v.pickRental("excavator",id);click("SPAWN");
    assert(controls.count("Coupler") && controls.count("Tiltrotator"));
    click("Tiltrotator");click("breaker");
    assert(v.fitTilt && !g.sent);
    click("##order");assert(g.todo.size()==1 && g.todo.front().row.key==std::to_string(id)+"/breaker+tiltrotator");
    g.todo.clear();g.sent=0;lease.options.erase("tiltrotator");
    auto old=lease;
    // Only the issuing company's ticket may manage on-site copies.
    assert(!controls.count("RESPAWN") && !controls.count("DESPAWN"));
    lease.instance="excavator_17";lease.part="breaker";lease.tools["breaker"]={"breaker_17",44,0};
    g.toolLocation=locate;location={};
    g.emptyMount=[](uint32_t n,const Rental&){
        return location.state==ToolLocation::Loose || (location.state==ToolLocation::Mounted && location.lease!=n);
    };
    v.selectedOffer(false,"");frame();frame();
    assert(!controls.count("SPAWN") && !controls.count("tool DESPAWN"));
    assert(printed.find("No Attachment Fitted")==string::npos);
    location={ToolLocation::Mounted,id,"Excavator",lease.instance};frame();
    assert(printed.find("No Attachment Fitted")==string::npos);
    assert(!controls.count("SPAWN") && !controls.count("tool DESPAWN") && !controls.count("tool RESPAWN"));
    assert(printed.find("breaker")!=string::npos && printed.find("Locating...")==string::npos);
    auto next=id+100;
    auto& second=g.book->leases[next];
    second.model="excavator";second.instance="excavator_18";
    location={ToolLocation::Mounted,next,"Excavator",second.instance};frame();
    auto child=printed.find("breaker");
    auto placeholder=printed.find("No Attachment Fitted");
    assert(printed.find(rentalNumber(id)+"   ")<placeholder && placeholder<printed.find(rentalNumber(next)+"   ") &&
           printed.find("No Attachment Fitted",placeholder+1)==string::npos);
    assert(printed.find(rentalNumber(id)+"   ")<printed.find(rentalNumber(next)+"   ") &&
           printed.find(rentalNumber(next)+"   ")<child && child!=string::npos &&
           printed.find("breaker",child+1)==string::npos);
    g.book->leases.erase(next);
    location={ToolLocation::Mounted,0,"Excavator · Tim","personal"};frame();
    assert(printed.find("Excavator · Tim")<printed.find("breaker") && printed.find("breaker")!=string::npos);
    assert(!controls.count("SPAWN") && !controls.count("tool DESPAWN"));
    for(auto op:{RentalRespawn,RentalDespawn}){
        click(op==RentalRespawn?"RESPAWN":"DESPAWN");
        assert(g.sent && g.todo.size()==1 && g.todo.front().row.kind==op &&
               g.todo.front().row.key==std::to_string(id)+"/excavator_17");
        g.todo.clear();g.sent=0;
    }
    location={ToolLocation::Loose};
    for(auto op:{ToolRespawn,ToolDespawn}){
        click(op==ToolRespawn?"SPAWN":"tool DESPAWN");
        assert(g.sent && g.todo.size()==1 && g.todo.front().row.kind==op &&
               g.todo.front().row.key==std::to_string(id)+"/breaker/44");
        g.todo.clear();g.sent=0;
    }
    g.book->rescues=true;frame();frame();
    assert(!controls.count("RESPAWN") && !controls.count("SPAWN") && controls.count("DESPAWN") && controls.count("tool DESPAWN"));
    auto start=printed.find("ON THE GROUND");
    assert(printed.find("No Attachment Fitted")<start);
    auto timer=rentalNumber(id)+"   "+ui::View::duration(lease.left(g.rentalClock))+"   On site";
    assert(start!=string::npos && printed.find(timer,start)<printed.find("breaker",start));
    g.rentalClock+=rentalHz;frame();
    assert(printed.find(timer)==string::npos && printed.find(ui::View::duration(lease.left(g.rentalClock)),start)!=string::npos);
    g.rentalClock-=rentalHz;
    lease.tools["breaker"].instance.clear();frame();
    assert(printed.find("AT THE STATION")<printed.find("breaker"));
    assert(controls.count("SPAWN") && !controls.count("tool DESPAWN"));
    click("SPAWN");assert(g.sent && g.todo.front().row.kind==ToolRespawn);
    g.todo.clear();g.sent=0;lease.tools["breaker"].instance="breaker_17";
    g.book->rescues=false;frame();frame();
    assert(controls.count("RESPAWN") && controls.count("DESPAWN"));
    constexpr RentalMachine otherModels[]={{"hauler"}};
    RentalCompany otherCompany{"other","OTHER","Other","Other",otherModels};
    v.selectCompany(otherCompany);frame();frame();
    assert(!controls.count("RESPAWN") && !controls.count("DESPAWN"));
    v.selectCompany(rentalCompanies[0]);lease=old;
    puts("PASS mounted rows follow their carrier once, ground controls, station pickup and company-specific vehicle actions.");
    lease.model="large_loader";lease.options={{"forks",id+20},{"breaker",id+21}};
    v.pickRental("large_loader",id);click("SPAWN");
    assert(v.fitChoice=="large_bucket" && controls.count("large_bucket") && controls.count("forks"));
    assert(!controls.count("breaker") && !controls.count("Tiltrotator"));
    click("forks");assert(!g.sent && v.fitChoice=="forks");
    click("##order");
    assert(g.todo.size()==1 && g.todo.front().row.key==std::to_string(id)+"/forks");
    g.todo.clear();g.sent=0;click("SPAWN");assert(v.spawnSheet);
    // A concurrent spawn must cancel the open popup, never switch its order
    // to a second copy of the same model.
    lease.pending=true;frame();assert(!g.sent && !v.spawnSheet && !v.rentalPopup);
    io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    lease=old;v.pickRental("excavator",id);click("SPAWN");
    assert(v.spawnSheet);
    io.AddKeyEvent(ImGuiKey_Escape,true);frame();
    io.AddKeyEvent(ImGuiKey_Escape,false);frame();
    assert(!v.spawnSheet && !g.sent && !v.rentalPopup);
    lease=old;lease.options.clear();v.pickRental("excavator",id);click("SPAWN");
    assert(v.spawnSheet && !controls.count("breaker"));
    click("##order");assert(g.todo.size()==1 && g.todo.front().row.key==std::to_string(id)+"/excavator_bucket");
    g.todo.clear();g.sent=0;
    for(auto name:{"hauler","compactor","dozer"}){
        lease.model=name;
        v.pickRental(name,id);click("SPAWN");assert(v.spawnSheet);
        click("##order");
        assert(g.todo.size()==1 && g.todo.front().row.key==std::to_string(id)+"/");
        g.todo.clear();g.sent=0;
    }
    g.gateSupported=true;lease.model="hauler";
    for(auto gate:{0,1}){
        v.pickRental("hauler",id);click("SPAWN");
        assert(v.fitGate==1 && controls.count("Tailgate") && controls.count("No tailgate"));
        click(gate?"Tailgate":"No tailgate");assert(v.fitGate==gate && !g.sent);
        click("##order");assert(g.todo.size()==1 && g.todo.front().row.key==std::to_string(id)+(gate?"/+tailgate":"/+no-tailgate"));
        g.todo.clear();g.sent=0;
    }
    puts("PASS Escape, excavator, hauler gate choices, compactor, dozer and detached tool countdown.");
    io.ConfigFlags&=~ImGuiConfigFlags_NavEnableKeyboard;
    lease=old;
    v.pickRental("excavator",id);v.drawDelivery=nullptr;click("SPAWN");
    assert(!g.sent && !v.spawnSheet);
    v.drawDelivery=fixturePopup;click("SPAWN");
    io.DisplaySize={1920,1080};frame();frame();
    auto before=g.online[1];g.online[1]=0;frame();
    io.DeltaTime=1.75f;g.online[1]=before;frame();
    assert(v.rentalPage && v.spawnSheet && v.leaseChoice==id);
    io.DeltaTime=1.f/60;ImGui::NewFrame();ImGui::Render();frame();frame();
    assert(v.rentalPage && v.leaseChoice==id);
    frame(false);frame(false);assert(!v.rentalPage);
    // A vanished station must not prevent a new native screen receiving input.
    auto other=[&]{
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({150,150});ImGui::SetNextWindowSize({300,130});
        ImGui::Begin("replacement station",nullptr,ui::flags);
        bool clicked=ImGui::Button("SHOP",{180,70});
        ImGui::End();ImGui::Render();return clicked;
    };
    io.AddMousePosEvent(200,190);other();other();
    io.AddMouseButtonEvent(0,true);assert(!other());
    io.AddMouseButtonEvent(0,false);assert(other());
    ImGui::DestroyContext(ctx);
}
static void readyCopyWindow(){
    namespace I=ImGui;
    auto ctx=I::CreateContext();
    auto& io=I::GetIO();
    io.IniFilename=nullptr;io.DeltaTime=1.f/60;
    auto font=io.Fonts->AddFontDefault();io.Fonts->Build();
    Session g;ui::View v;
    v.pickRental("large_loader",34);
    io.DisplaySize={640,640};
    ImVec2 hit;
    float h=0;
    auto frame=[&]{
        I::NewFrame();
        I::SetNextWindowPos({0,0});I::SetNextWindowSize(io.DisplaySize);
        I::Begin("ready",nullptr,ui::flags);
        I::SetCursorPos({25,35});I::PushFont(font,16);
        v.rentalFitRow(g,"Large wheel loader");
        auto y=I::GetCursorPosY();if(!h)h=y;
        assert(h==y);
        if(ctx->OpenPopupStack.Size){
            auto popup=ctx->OpenPopupStack.back().Window;
            assert(popup);
            hit={popup->DC.CursorStartPos.x+50,popup->DC.CursorStartPos.y+8};
        }
        I::PopFont();I::End();I::Render();
    };
    auto click=[&](ImVec2 pos){
        io.AddMousePosEvent(pos.x,pos.y);frame();frame();
        io.AddMouseButtonEvent(0,true);frame();frame();
        io.AddMouseButtonEvent(0,false);frame();frame();frame();
    };
    g.book->leases[34].model=v.machineChoice;
    frame();frame();g.book->leases[32].model=v.machineChoice;frame();
    click({170,42});assert(ctx->OpenPopupStack.Size);
    click(hit);assert(!ctx->OpenPopupStack.Size && !v.leaseChoice);
    click({170,42});assert(ctx->OpenPopupStack.Size);
    auto option=hit;option.y+=20;click(option);
    assert(!ctx->OpenPopupStack.Size && v.leaseChoice==32);
    g.book->leases[32].instance="other";frame();frame();frame();
    assert(!ctx->OpenPopupStack.Size && !v.leaseChoice);
    I::DestroyContext(ctx);
    puts("PASS one-line attachment selector, copy switch and concurrent dispatch without a stuck popup.");
}

static void fundingWindow(){
    namespace I=ImGui;
    auto ctx=I::CreateContext();auto& io=I::GetIO();
    io.IniFilename=nullptr;io.DeltaTime=1.f/60;
    auto font=io.Fonts->AddFontDefault();io.Fonts->Build();
    Session g;g.loaded=g.host=g.rentalSupported=true;
    g.self=g.online[0]=1;g.book->stage=1;g.book->people[1].name="A";
    g.book->pool=514300;g.book->people.at(1).cash=124999;
    ui::View v;v.rentalPage=true;v.nativeButton=ticketButton;v.measureButton=measure;
    ImGuiWindow *pool=nullptr,*donors=nullptr,*rows=nullptr,*grid=nullptr;
    string shown;
    auto frame=[&](float scale=1.f){
        controls.clear();I::NewFrame();
        I::SetNextWindowPos({0,0});I::SetNextWindowSize(io.DisplaySize);
        assert(I::Begin("Board",nullptr,ui::flags));
        ImVec2 origin{30,60},bounds{io.DisplaySize.x*.57f,io.DisplaySize.y*.64f};
        I::SetCursorScreenPos(origin);
        I::LogToBuffer();
        float band=v.rentalFunding(g,origin,bounds,scale,font,font);
        shown=ctx->LogBuffer.c_str();I::LogFinish();
        assert(band>0 && band<bounds.y*.55f);
        assert(I::GetCursorScreenPos().x==origin.x && I::GetCursorScreenPos().y==origin.y);
        for(auto child:I::GetCurrentWindow()->DC.ChildWindows){
            if(strstr(child->Name,"##mmPool"))pool=child;
            if(strstr(child->Name,"##mmContributors"))donors=child;
        }
        assert(pool && donors && donors->DC.ChildWindows.Size==1);
        rows=donors->DC.ChildWindows.front();
        assert(rows && pool->Pos.y==donors->Pos.y && pool->Pos.x+pool->Size.x<donors->Pos.x);
        assert(pool->Pos.y+pool->Size.y<=origin.y+bounds.y && pool->DC.CursorMaxPos.y <= pool->Pos.y+pool->Size.y+1);
        assert(controls.count("ADD TO POOL") && pool->Rect().Contains(controls.at("ADD TO POOL")));
        I::BeginChild("Catalog",{bounds.x,bounds.y-band});
        grid=I::GetCurrentWindow();assert(grid->Pos.y+grid->Size.y<pool->Pos.y);
        I::Dummy({10,2000});I::EndChild();
        I::End();I::Render();
    };
    io.DisplaySize={1280,720};frame();frame();
    assert(shown.find("No contributions yet.")!=string::npos);
    assert(shown.find("Pool Contributors")<shown.find("Losses") && shown.find("Losses")<shown.find("Gains") &&
           shown.find("Gains")!=string::npos && shown.find("Donators")==string::npos);
    auto& contributors=g.book->poolActivity;
    const auto available=g.book->pool;
    g.book->people[1].name="Saurus";
    Record donation;donation.kind=Deposit;donation.user=1;donation.money=960000;
    g.book->applyRental(donation,"");
    g.book->chargeRentalRescue(1);
    donation.money=500000;g.book->applyRental(donation,"");
    assert(contributors.size()==1 && contributors.at(1).gains==1460000 && contributors.at(1).losses==-1000000);
    frame();frame();
    auto checkSaurus=[&](const string& cost){
        auto name=shown.find("Saurus");
        assert(name!=string::npos && shown.find("Saurus",name+1)==string::npos);
        assert(name<shown.find(cost) && shown.find(cost)<shown.find("$14,600") && shown.find("$14,600")!=string::npos);
        assert(shown.find("$9,600")==string::npos && shown.find("$5,000")==string::npos && shown.find("$4,600")==string::npos);
        assert(!rows->ScrollbarY && rows->ScrollMax.y==0);
    };
    checkSaurus("-$10,000");
    g.book->chargeRentalRescue(1);frame();checkSaurus("-$20,000");
    // Identical display names must never merge different Steam accounts.
    g.book->people[2].name="Saurus";g.book->chargeRentalRescue(2);
    assert(contributors.at(2).losses==-rescueFee && contributors.at(2).gains==0);
    assert(contributors.at(1).gains==1460000 && contributors.at(1).losses==-2*rescueFee);
    g.book->pool=available;contributors.clear();
    for(int i=1;i<=4;i++){
        contributors[i]={i*20000,-i*rescueFee};
        g.book->people[i].name="Operator "+std::to_string(i);
    }
    for(auto window:{ImVec2{1024,768},ImVec2{1280,720},ImVec2{1920,1080},ImVec2{2010,1298},ImVec2{2560,1440},ImVec2{3840,2160}}){
        io.DisplaySize=window;
        float scale=window.y/1080.f;frame(scale);frame(scale);frame(scale);
        for(int i=1;i<=4;i++){
            assert(shown.find("Operator "+std::to_string(i))!=string::npos && shown.find(ui::cash(i*20000))!=string::npos &&
                   shown.find(ui::cash(-i*rescueFee))!=string::npos);
        }
        assert(!rows->ScrollbarY && rows->ScrollMax.y==0 && grid->ScrollMax.y>0 && pool->ScrollMax.y==0);
        auto edge=[&](ui::Color color){
            float x=0;
            for(auto& v:rows->DrawList->VtxBuffer)if(v.col==I::ColorConvertFloat4ToU32(color))x=std::max(v.pos.x,x);
            return x-rows->Pos.x;
        };
        assert(edge(ui::red)>rows->Size.x*.65f && edge(ui::red)<rows->Size.x*.84f);
        assert(edge(ui::teal)>rows->Size.x*.94f && edge(ui::teal)<=rows->Size.x+2);
        // Even very large amounts must remain in their own columns.
        contributors[1]={ceiling-1,-(ceiling-1)};frame(scale);frame(scale);
        float left=rows->Size.x;
        for(auto& v:rows->DrawList->VtxBuffer)if(v.col==I::ColorConvertFloat4ToU32(ui::teal))
            left=std::min(left,v.pos.x-rows->Pos.x);
        assert(edge(ui::red)<left && !rows->ScrollMax.x);
        contributors[1]={20000,-rescueFee};
        contributors[5]={100000,0};g.book->people[5].name="Operator 5";
        frame(scale);frame(scale);frame(scale);
        assert(rows->ScrollbarY && rows->ScrollMax.y>0 && edge(ui::teal)<rows->Size.x-rows->ScrollbarSizes.x);
        assert(shown.find("Operator 1")!=string::npos && shown.find("Operator 5")==string::npos);
        auto point=rows->Rect().GetCenter();
        io.AddMousePosEvent(point.x,point.y);frame(scale);frame(scale);
        io.AddMouseWheelEvent(0,-1);frame(scale);frame(scale);
        assert(rows->Scroll.y>0 && !grid->Scroll.y && !pool->Scroll.y);
        assert(shown.find("Operator 5")!=string::npos);
        contributors.erase(5);I::SetScrollY(rows,0.f);frame(scale);frame(scale);
    }
    io.DisplaySize={1920,1080};
    for(int i=5;i<=9;i++){
        contributors[i]={i*20000,-i*rescueFee};g.book->people[i].name="Operator "+std::to_string(i);
    }
    g.book->people[5].name=string(55,'X');
    frame();frame();frame();
    assert(rows->ScrollMax.y>0 && !rows->ScrollMax.x && !grid->Scroll.y);
    auto center=rows->Rect().GetCenter();io.AddMousePosEvent(center.x,center.y);frame();frame();
    io.AddMouseWheelEvent(0,-4);frame();frame();
    assert(rows->Scroll.y>0 && grid->Scroll.y==0 && pool->Scroll.y==0);
    I::SetScrollY(rows,rows->ScrollMax.y);frame();frame();
    assert(shown.find("Operator 9")!=string::npos);
    auto button=controls.at("ADD TO POOL");
    auto click=[&](float x,float y){
        io.AddMousePosEvent(x,y);frame();frame();
        io.AddMouseButtonEvent(0,true);frame();frame();assert(!g.sent);
        io.AddMouseButtonEvent(0,false);frame();frame();
    };
    click(button.x,button.y-40);
    io.AddInputCharactersUTF8("1250");frame();frame();
    assert(*v.contribution);
    io.AddKeyEvent(ImGuiKey_Enter,true);frame();io.AddKeyEvent(ImGuiKey_Enter,false);frame();
    assert(!g.sent && g.todo.empty() && *v.contribution);
    for(auto credit:{124999,0,-5000}){
        g.book->people.at(1).cash=credit;click(button.x,button.y);
        assert(!g.sent && g.todo.empty() && *v.contribution);
    }
    g.book->people.at(1).cash=125000;
    click(button.x,button.y);
    assert(g.sent && g.todo.size()==1 && g.todo.front().row.kind==Deposit && g.todo.front().row.money==125000 && !*v.contribution);
    I::DestroyContext(ctx);
    puts("PASS independent funding columns, four contributor rows, signed red losses, teal gains, wheel isolation, text input and single deposit at six sizes.");
}
static void pricingBands(const std::filesystem::path& file){
    Settings cap;
    assert(cap.priceMax==120000000 && !cap.set("max_allowed_pricing","0") &&
           !cap.set("max_allowed_pricing","-200") && !cap.set("max_allowed_pricing","5.25") &&
           !cap.set("max_allowed_pricing","10000001") && cap==Settings{});
    Settings largest;
    largest.startMax=ceiling;largest.rentalSeconds=maxRentalSeconds;largest.lockSeconds=UINT32_MAX;
    largest.priceMax=sourcePriceLimit;
    Settings decoded;
    assert(("MM.attached/4294967295#"+largest.wire()).size()<sizeof(Message{}.name));
    assert(decoded.decode(largest.wire()) && decoded==largest);
    assert(!decoded.decode("10,100,20,0") && !decoded.decode("10,100,20,1001x") && decoded==largest);
    using namespace valuation;
    const Physical giant{500000,40,20,20},middle{45000,10,10,3};
    for(auto limit:{100LL,8200000LL,9000000LL,70000000LL,120000000LL,150012300LL,1000000000LL}){
        assert(calculate(giant,Category::Vehicles,limit)==limit);
        Cash prior=0;
        for(int i=1;i<=4000;i++){
            auto value=calculate({i*120.,double(i),1,1},Category::Vehicles,limit);
            assert(value>=prior && value<=limit && value>0);prior=value;
        }
        assert(!bandCompany(0,limit) && !bandCompany(limit+1,limit));
        auto low=limit*35/100,high=limit*66/100;
        assert(bandCompany(1,limit)==&rentalCompanies[1] && bandCompany(low-1,limit)==&rentalCompanies[1]);
        assert(bandCompany(low,limit)==&rentalCompanies[2] && bandCompany(high-1,limit)==&rentalCompanies[2]);
        assert(bandCompany(high,limit)==&rentalCompanies[3] && bandCompany(limit,limit)==&rentalCompanies[3]);
    }
    assert(cap.set("max_allowed_pricing"," 2400000 "));
    assert(calculate(middle,Category::Vehicles,cap.priceMax)>calculate(middle,Category::Vehicles));
    auto dir=file.parent_path()/"auto";std::filesystem::create_directory(dir);
    auto test=dir/file.filename();std::filesystem::copy_file(file,test);
    auto setup=[&](Session& g){
        g.items=fleet();g.contractNumber=12345;g.headerBytes=12;g.rentalSupported=true;
        for(auto id:{"bagger288","custom","host_disabled","host_override"})
            g.items[id]={id,id,0,Category::Vehicles,false,true};
        g.items["custom_bucket"]={"custom_bucket","Fitted bucket",100000,Category::Attachments,true,true};
        g.rentalFit=[](std::string_view model,std::string_view tool){
            return model=="custom" && tool=="custom_bucket";
        };
    };
    localSettings=cap;
    Session h;setup(h);
    Inputs specs{{"bagger288",Category::Vehicles,{},{},true},{"custom",Category::Vehicles,{},{},true}};
    h.begin(true,1,9921,"Host",0,test,specs);flush(h);
    localSettings={};
    assert(h.ready() && h.book->prices.at("bagger288")==cap.priceMax && h.book->priceLimit==cap.priceMax);
    assert(h.edit(Price,0,0,"host_disabled") && h.edit(Price,2000000,0,"host_override"));flush(h);
    auto price=[&](Cash value){
        Record row;row.kind=Price;row.money=value;put(row.name,"auto");put(row.key,"custom");
        assert(h.enqueue(row));flush(h);
    };
    for(auto value:{84000000LL-1,84000000LL,158400000LL-1,158400000LL,240000000LL}){
        price(value);
        for(auto& c:rentalCompanies){
            auto correct=&c==bandCompany(value,cap.priceMax);
            assert(h.rentalOffer(c,h.items.at("custom"))==correct);
            assert(h.rentalOffer(c,h.items.at("custom_bucket"))==correct);
            assert(!h.rentalOffer(c,h.items.at("host_disabled")) && !h.rentalOffer(c,h.items.at("host_override")));
            assert(!h.rentalOffer(c,h.items.at("truck")));
        }
    }
    assert(h.book->vehicleCompany(h.items.at("hauler"))==&rentalCompanies[0]);
    assert(h.book->vehicleCompany(h.items.at("bagger288"))==&rentalCompanies[3]);
    assert(!h.rentalOffer(rentalCompanies[4],h.items.at("custom_bucket")));
    price(84000000);
    Session g;setup(g);g.begin(false,22,2222,"Guest",1,{});
    h.online[1]=22;sync(h,g);assert(g.settings==cap && g.book->priceLimit==cap.priceMax);
    Record award;award.kind=Earn;award.user=22;award.money=180000000;
    assert(h.enqueue(award));flush(h);sync(h,g);
    g.buy("pool",180000000,Deposit);sync(h,g);
    auto& red=rentalCompanies[2];
    assert(g.rentalOffer(red,g.items.at("custom")));
    auto loosePool=g.book->pool;
    g.buy("hired_gun/custom_bucket",55000,HireLoose);sync(h,g);
    g.buy("blackridge/custom_bucket",55000,HireLoose);sync(h,g);
    g.buy("ironhorn/tiltrotator",55000,HireLoose);sync(h,g);
    assert(g.book->leases.empty() && h.book->pool==loosePool);
    g.buy("redstone/custom_bucket",55000,HireLoose);sync(h,g);
    assert(g.book->leases.size()==1 && h.book->pool==loosePool-55000);
    auto toolId=h.book->leases.begin()->first;
    auto& loose=h.book->leases.at(toolId);
    assert(loose.standalone && !loose.counting() && !loose.ready() && loose.company==&red &&
           loose.tools.at("custom_bucket").requester==22 && loose.left(294852)==rentalTerm);
    Record delivered;delivered.kind=ToolPlaced;delivered.user=toolId;delivered.request=toolId;
    put(delivered.key,"custom_bucket");put(delivered.name,rentalLabel("custom_bucket",12345,toolId));
    delivered.money=12840;assert(h.enqueue(delivered));flush(h);sync(h,g);
    assert(loose.counting() && loose.left(12900)==rentalTerm-60 &&
           g.book->leases.at(toolId).left(12900)==rentalTerm-60);
    assert(loose.toolNumber(toolId,"custom_bucket")==rentalNumber(toolId));
    Session reloaded;setup(reloaded);reloaded.begin(true,1,191213,"Host",0,test);flush(reloaded);
    assert(reloaded.ready() && reloaded.book->leases.at(toolId).left(12900)==rentalTerm-60);
    const std::map<Id,Book::PoolEntry> looseRows={{22,{180000000,0}}};
    assert(h.book->poolActivity==looseRows && g.book->poolActivity==looseRows && reloaded.book->poolActivity==looseRows);
    auto& transferred=reloaded.book->leases.at(toolId);
    reloaded.book->transfer("old-site");
    assert(!transferred.counting() && !transferred.tools.at("custom_bucket").requester &&
           transferred.tools.at("custom_bucket").instance.empty());
    Record expire;expire.kind=Expire;expire.user=12840+rentalTerm;expire.request=toolId;
    assert(h.enqueue(expire));flush(h);sync(h,g);assert(h.book->leases.empty() && g.book->leases.empty());
    puts("PASS independent guest tool, rejected wrong company, timer from delivery, reload, transfer, expiry.");
    auto rate=g.book->rentalPrice(g.items.at("custom"),2,&red);
    assert(rate==46200000);
    g.buy("custom",rate,Hire);sync(h,g);
    assert(h.book->leases.size()==1 && h.book->leases.begin()->second.company==&red &&
           g.book->leases.begin()->second.company==&red);
    auto id=h.book->leases.begin()->first;
    assert(h.book->rentalPrice(h.items.at("custom"),2,&red)==34650000 && h.book->quantity("custom",&red)==1);
    string prefix=std::to_string(id)+"/";
    auto pool=h.book->pool;
    g.buy(prefix+"breaker",55000,HirePart);sync(h,g);
    assert(h.book->pool==pool && h.book->leases.at(id).options.empty());
    g.buy(prefix+"custom_bucket",55000,HirePart);sync(h,g);
    assert(h.book->pool==pool-55000 && h.book->leases.at(id).allows("custom_bucket"));
    g.buy(prefix+"custom_bucket",0,Dispatch);sync(h,g);
    assert(h.book->leases.at(id).pending && !h.book->owns(22,"custom"));
    auto serial=h.book->leases.at(id).dispatchId;
    Record placed;placed.kind=Placed;placed.user=11;placed.request=id;placed.money=rentalTerm;
    put(placed.key,rentalLabel("custom",12345,serial));put(placed.name,rentalLabel("custom_bucket",12345,serial));
    assert(rentalIdentifier(placed.key,12345,&g.items) && rentalIdentifier(placed.name,12345,&g.items));
    assert(h.enqueue(placed));flush(h);sync(h,g);
    assert(g.book->leases.at(id).tools.at("custom_bucket").instance==placed.name);
    assert(h.edit(Price,9000000,0,"custom"));flush(h);sync(h,g);
    assert(!g.book->vehicleCompany(g.items.at("custom")) && h.book->leases.at(id).company==&red);
    Session again;setup(again);again.begin(true,1,55221,"Host",0,test,specs);flush(again);
    assert(again.ready() && again.book->priceLimit==maxPrice && again.book->price(again.items.at("bagger288"))==maxPrice);
    assert(again.book->price(again.items.at("custom"))==9000000 && again.book->leases.at(id).company==&red);
    puts("PASS automatic price range, exact 35%/66% boundaries, host policy sync, company isolation, mod attachments, discounts and saved issuing company.");
}
int main(){
    readyCopyWindow();fundingWindow();
    assert(rentalLabel("hauler",21837,37)=="hauler_9218370000037");
    for(string model:{"hauler","large_loader","compactor","dozer","excavator"}){
        auto label=rentalLabel(model,21837,37);
        assert(label.substr(0,label.rfind('_'))==model && label.find_first_not_of("0123456789",label.rfind('_')+1)==string::npos);
        assert(rentalIdentifier(label,21837) && rentalIdentifier(label,0));
        assert(!rentalIdentifier(label,21838) && !rentalIdentifier(model+"_1",0));
        assert(!rentalIdentifier(model+"_9218370000000",0) && !rentalIdentifier("truck_9218370000037",0));
        assert(label!=rentalLabel(model,21838,37) && label!=rentalLabel(model,21837,38));
    }
    assert(hireRate(1000000,1,false)==500000 && hireRate(1000000,2,false)==550000);
    assert(hireRate(1000000,2,true)==412500 && hireRate(1000000,8,true)==637500);
    assert(hireRate(0,4,true)==0 && !hireRate(1234,0,false));
    auto folder=std::filesystem::temp_directory_path()/("mm-rental-"+std::to_string(std::random_device{}()));
    assert(std::filesystem::create_directory(folder));
    auto file=folder/"contract_12345.DirtTownMoneyMatters";
    {
        std::ofstream stream(file,std::ios::binary);
        uint32_t header[]={0x33434d4d,12,12345};
        stream.write((char*)header,sizeof header);
        Book b;
        Record info;info.kind=MapInfo;info.user=1;put(info.key,"A");info.seal(1);assert(b.apply(info));
        Record start;start.kind=ContractMap;start.money=1;put(start.name,"aaaaaaaaaaaaaaaa");put(start.key,"A");start.seal(2);assert(b.apply(start));
        stream.write((char*)b.journal.data(),sizeof(Record)*b.journal.size());
    }
    auto open=[&](Id epoch){
        Session h;h.items=fleet();h.contractNumber=12345;h.headerBytes=12;
        h.rentalSupported=true;h.begin(true,1,epoch,"Tim",0,file);flush(h);assert(h.ready());return h;
    };
    pricingBands(file);
    auto h=open(1000);
    Session c;c.items=fleet();c.rentalSupported=true;c.begin(false,22,2000,"Saurus",1,{});
    h.online[1]=22;sync(h,c);
    assert(c.rentalPlayers()==2 && h.rentalPlayers()==2);
    auto donationStart=h.book->journal.size();
    c.buy("pool",openingFunds+1,Deposit);h.buy("pool",openingFunds+1,Deposit);
    assert(!h.sent && !c.sent && h.todo.empty() && c.todo.empty());
    Record excess;excess.kind=Deposit;excess.user=22;excess.request=77777;
    excess.money=openingFunds+1;put(excess.key,"pool");excess.seal(uint32_t(donationStart+1));
    assert(h.quoteRental(excess)==Funds && !h.book->apply(excess));
    assert(h.book->journal.size()==donationStart && !h.book->pool && h.book->poolActivity.empty());
    {
        Book legacy=*h.book;
        assert(legacy.replay(excess) && legacy.balance(22)==-1 && !legacy.canDonate(22,1));
        Book exact=*h.book;
        excess.money=openingFunds;excess.seal(uint32_t(donationStart+1));
        assert(exact.apply(excess) && exact.balance(22)==0 && !exact.canDonate(22,1));
        assert(exact.pool==openingFunds && exact.poolActivity.at(22).gains==openingFunds);
    }
    // Funds change at the host after the guest has already pressed Add.
    c.buy("pool",openingFunds,Deposit);assert(c.sent);
    assert(h.edit(Start,openingFunds-100,22));flush(h);sync(h,c);
    assert(h.book->balance(22)==openingFunds-100 && !h.book->people.at(22).spent &&
           !h.book->pool && h.book->poolActivity.empty() && !c.book->pool && !c.sent);
    assert(h.edit(Start,openingFunds,22));flush(h);sync(h,c);
    puts("PASS donation limits for host, guest, stale request, exact funds, legacy journal and negative balance.");
    Record award;award.kind=Earn;award.user=22;award.money=1970000;
    assert(h.enqueue(award));flush(h);sync(h,c);
    c.buy("pool",3000000,Deposit);sync(h,c);
    assert(c.book->pool==3000000 && h.book->balance(22)==1010000);
    c.buy("pool",1000000,Deposit);sync(h,c);assert(h.book->poolActivity.at(22).gains==4000000);
    h.buy("pool",500000,Deposit);flush(h);
    assert(h.book->poolActivity.size()==2 && h.book->people.at(22).name=="Saurus");
    h.buy("truck",678700,Hire);flush(h);assert(h.book->pool==4500000);
    h.buy("hauler",500000,Hire);flush(h);assert(h.book->leases.empty());
    c.buy("hauler",550000,Hire);sync(h,c);
    h.buy("hauler",550000,Hire);flush(h);assert(h.book->leases.size()==1);
    h.buy("hauler",412500,Hire);flush(h);
    assert(h.book->pool==3537500 && h.book->quantity("hauler")==2);
    c.buy("excavator",1100000,Hire);sync(h,c);
    auto tags=[](const Book& b){
        std::set<string> out;
        for(const auto& [number,lease]:b.leases){
            assert(number && b.journal.at(number-1).kind==Hire);
            assert(out.insert(rentalNumber(number)).second);
        }
        return out;
    };
    auto originalTags=tags(*h.book);
    assert(originalTags.size()==3 && tags(*c.book)==originalTags);
    uint32_t id=h.book->leases.rbegin()->first;
    auto duplicate=h.book->journal.at(id-1);assert(!h.book->validAction(duplicate));
    auto prefix=std::to_string(id)+"/";
    c.buy(prefix+"tipper",55000,HirePart);sync(h,c);
    assert(h.book->leases.at(id).options.empty());
    h.buy(prefix+"breaker",55000,HirePart);flush(h);
    assert(h.book->pool==2382500 && h.book->leases.at(id).options.count("breaker"));
    const std::map<Id,Book::PoolEntry> transactions={{22,{4000000,0}},{1,{500000,0}}};
    assert(h.book->poolActivity==transactions);
    stationWindow(h,id);
    h.toolLocation=nullptr;
    c.buy(prefix+"+no-tailgate",0,Dispatch);sync(h,c);
    assert(h.book->leases.at(id).ready());
    auto firstHauler=h.book->leases.begin()->first;
    auto gateKey=std::to_string(firstHauler)+"/+no-tailgate";
    h.gateSupported=false;c.buy(gateKey,0,Dispatch);sync(h,c);
    assert(h.book->leases.at(firstHauler).ready());
    h.gateSupported=true;
    // Ready copies of the same class must not share options.
    auto testLease=h.book->leases.at(id);
    testLease.options.clear();
    assert(!testLease.allows("breaker") && testLease.allows("excavator_bucket"));
    ui::View copies;copies.pickRental("excavator",id+1);copies.selectedOffer(true,"breaker");
    copies.beginSetup(testLease);
    assert(!copies.leaseChoice && copies.fitChoice=="excavator_bucket");
    auto& standard=h.items.at("excavator_bucket");
    assert(h.book->includedTool(standard) && h.book->rentalPrice(standard,2)==0);
    assert(h.book->leases.at(id).allows("excavator_bucket") && !h.book->leases.at(id).allows("large_bucket"));
    assert(!h.book->leases.at(id).allows("rock_claw") && !h.book->leases.at(id).allows("tiltrotator"));
    c.buy(prefix,0,Dispatch);sync(h,c);assert(h.book->leases.at(id).ready());
    c.buy(prefix+"breaker+tiltrotator",0,Dispatch);sync(h,c);assert(h.book->leases.at(id).ready());
    c.buy(prefix+"large_bucket",0,Dispatch);sync(h,c);assert(h.book->leases.at(id).ready());
    c.buy(prefix+"excavator_bucket",0,HirePart);sync(h,c);assert(h.book->leases.at(id).options.size()==1);
    auto& testExtra=h.items.at("rock_bucket");
    testExtra.base=0;testExtra.gamePrice=false;
    h.book->prices["rock_bucket"]=0;
    c.buy(prefix+"rock_bucket",0,HirePart);sync(h,c);assert(!h.book->leases.at(id).options.count("rock_bucket"));
    h.book->prices.erase("rock_bucket");
    c.buy(prefix+"rock_bucket",0,HirePart);sync(h,c);assert(h.book->leases.at(id).options.count("rock_bucket"));
    assert(c.book->leases.at(id).options.count("rock_bucket"));
    c.buy(prefix+"rock_claw",0,Dispatch);sync(h,c);assert(h.book->leases.at(id).ready());
    c.buy(prefix+"breaker",0,Dispatch);sync(h,c);assert(h.book->leases.at(id).pending);
    auto size=h.book->journal.size();
    h.buy(prefix,0,Dispatch);flush(h);assert(size==h.book->journal.size());
    assert(h.book->leases.at(id).left(1000000)==rentalTerm);
    Record spawn;spawn.kind=Placed;spawn.user=600;spawn.request=id;spawn.money=rentalTerm;
    put(spawn.key,"excavator_42");put(spawn.name,"breaker_4");
    assert(h.enqueue(spawn));flush(h);sync(h,c);
    assert(c.book->leases.at(id).left(600+rentalTerm-1)==1);
    assert(c.book->leases.at(id).left(600+rentalTerm)==0);
    assert(c.book->leases.at(id).left(1)==rentalTerm);
    auto& deployed=h.book->leases.at(id);
    auto original=deployed.tools.at("breaker").actionKey(id,"breaker");
    auto tag=deployed.toolNumber(id,"breaker");
    assert(!tag.empty() && !originalTags.count(tag) && c.book->leases.at(id).toolNumber(id,"breaker")==tag);
    h.rentalClock=900;
    auto before=h.book->journal.size();
    c.buy(original,0,ToolDespawn);sync(h,c);
    assert(h.book->journal.size()==before);
    h.toolLocation=locate;
    for(auto state:{ToolLocation::Unknown,ToolLocation::Mounted}){
        location={state};
        c.buy(original,0,ToolDespawn);sync(h,c);
        c.buy(original,0,ToolRespawn);sync(h,c);
        assert(h.book->journal.size()==before && !deployed.tools.at("breaker").instance.empty());
    }
    location={ToolLocation::Loose};
    c.buy(original,100,ToolDespawn);sync(h,c);
    assert(h.book->journal.size()==before);
    c.buy(original,0,ToolDespawn);sync(h,c);
    assert(h.book->journal.size()==before+1 && deployed.tools.at("breaker").instance.empty());
    assert(h.book->previous.size()==1 && h.book->previous.begin()->second.instance.empty());
    c.buy(deployed.tools.at("breaker").actionKey(id,"breaker"),0,ToolRespawn);sync(h,c);
    assert(!deployed.movingTool());
    Record ack;ack.kind=Returned;ack.request=h.book->previous.begin()->first;assert(h.enqueue(ack));flush(h);sync(h,c);
    c.buy(original,0,ToolRespawn);sync(h,c);
    assert(!deployed.movingTool());
    auto newKey=deployed.tools.at("breaker").actionKey(id,"breaker");
    c.buy(newKey,0,ToolRespawn);sync(h,c);
    auto revision=deployed.tools.at("breaker").revision;
    assert(deployed.tools.at("breaker").requester==22 && deployed.movingTool() && !deployed.pending);
    assert(open(2800).book->leases.at(id).movingTool());
    Record toolPlaced;toolPlaced.kind=ToolPlaced;toolPlaced.request=id;toolPlaced.user=revision;
    put(toolPlaced.key,"breaker");put(toolPlaced.name,rentalLabel("breaker",12345,revision));
    assert(h.enqueue(toolPlaced));flush(h);sync(h,c);
    assert(deployed.tools.at("breaker").instance==toolPlaced.name && c.book->leases.at(id).tools.at("breaker").instance==toolPlaced.name);
    assert(!deployed.movingTool() && deployed.instance=="excavator_42" && deployed.left(900)==rentalTerm-300 &&
           h.book->pool==2382500 && deployed.toolNumber(id,"breaker")==tag);
    before=h.book->journal.size();
    c.buy(newKey,0,ToolDespawn);sync(h,c);
    c.buy(prefix+"tiltrotator/"+std::to_string(revision),0,ToolRespawn);sync(h,c);
    assert(h.book->journal.size()==before);
    puts("PASS guest tool requests, duplicated packets, stale clicks, stable tag, same lease clock and recovery of pending orders.");
    c.buy(gateKey,0,Dispatch);sync(h,c);
    assert(h.book->leases.at(firstHauler).pending && h.book->leases.at(firstHauler).gate==0 &&
           c.book->leases.at(firstHauler).gate==0 && h.book->leases.at(firstHauler).operatorId==22);
    auto secondHauler=std::next(h.book->leases.begin())->first;
    c.buy(std::to_string(secondHauler)+"/+tailgate",0,Dispatch);sync(h,c);
    assert(h.book->leases.at(secondHauler).pending && h.book->leases.at(secondHauler).gate==1 &&
           c.book->leases.at(secondHauler).gate==1 && h.book->leases.at(firstHauler).gate==0 && h.book->pool==2382500);
    Record clock;clock.kind=Checkpoint;clock.request=id;clock.user=600+3600*60;clock.money=rentalTerm-3600*60;
    assert(h.enqueue(clock));flush(h);
    assert(c.book->poolActivity==transactions && h.book->poolActivity==transactions);
    auto restart=open(3000);assert(restart.book->poolActivity==transactions);assert(restart.book->pool==2382500 && restart.book->leases.at(id).ticks==432000);
    assert(restart.book->leases.at(id).instance=="excavator_42");
    assert(restart.book->leases.at(firstHauler).gate==0 && restart.book->leases.at(secondHauler).gate==1);
    puts("PASS opposite hauler gate choices by one guest, separate host orders, unchanged pool and journal replay.");
    assert(restart.book->leases.at(id).tools.at("breaker").instance==toolPlaced.name);
    assert(restart.book->leases.at(id).toolNumber(id,"breaker")==tag);
    assert(tags(*restart.book)==originalTags);
    assert(restart.book->balance(22)==10000 && !restart.book->owns(22,"excavator"));
    Record goals;goals.kind=Objectives;goals.money=Book::progress(10,10);assert(restart.enqueue(goals));flush(restart);
    Record next;next.kind=ContractMap;next.money=2;put(next.key,"B");put(next.name,"bbbbbbbbbbbbbbbb");
    assert(restart.enqueue(next));flush(restart);
    auto g=open(4000);auto& l=g.book->leases.at(id);
    assert(tags(*g.book)==originalTags);
    assert(g.book->stage==2 && l.ready() && l.options.count("breaker") && l.left(5000000)==432000);
    assert(g.book->previous.size()==1 && g.book->previous.begin()->second.instance=="excavator_42");
    assert(l.tools.empty() && l.toolNumber(id,"breaker")==tag && g.book->previous.begin()->second.tools.at("breaker").instance==toolPlaced.name);
    g.buy(prefix,0,Dispatch);flush(g);assert(l.ready());
    g.buy(prefix+"excavator_bucket",0,Dispatch);flush(g);assert(l.pending);
    Record fail;fail.kind=Restock;fail.money=l.ticks;fail.request=id;assert(g.enqueue(fail));flush(g);assert(l.ready());
    g.buy(prefix+"excavator_bucket",0,Dispatch);flush(g);
    spawn.user=55;spawn.money=l.ticks;put(spawn.name,"excavator_bucket_5");put(spawn.key,"excavator_5");assert(g.enqueue(spawn));flush(g);
    assert(l.left(55+432000)==0 && l.left(55+431999)==1);
    Record end;end.kind=Expire;end.request=id;assert(g.enqueue(end));flush(g);
    assert(!open(5000).book->leases.count(id));
    // A repeat hire after expiry never reuses a previous rental number.
    Book repeat=*g.book;
    Record later;later.kind=Hire;later.user=1;later.request=99887766;later.money=100;
    put(later.key,"excavator");later.seal(uint32_t(repeat.journal.size()+1));
    assert(repeat.apply(later) && !originalTags.count(rentalNumber(later.serial)));
    assert(tags(repeat).size()==3);
    puts("PASS unique tag numbers across models, repeated hires, guest sync, restart and map transfer.");
    for(auto invalid:{""," ","0","-1","nan","inf","25m","12.3.4","1e999","25,5"})
        assert(!setTagDistance(invalid) && rentalTagDistance==25.);
    assert(setTagDistance(" 25.5 ") && rentalTagDistance==25.5);
    assert(setTagDistance("50") && rentalTagDistance==50);
    rentalTagDistance=defaultTagDistance;
    Settings cfg;
    assert(cfg.lockSeconds==86400 && cfg.startMax==2040000 && cfg.rentalSeconds==10800);
    assert(!cfg.set("rental_period","0") && !cfg.set("rental_period","6h"));
    assert(!cfg.set("starting_money_max","-1") && !cfg.set("starting_money_max","20400.15"));
    assert(!cfg.set("restriction_hours","99999999999") && cfg==Settings{});
    assert(cfg.set("restriction_hours","0") && !cfg.lockSeconds);
    assert(cfg.set("restriction_hours"," 1.5 ") && cfg.lockSeconds==5400);
    assert(cfg.set("rental_period","0.25") && cfg.rentalSeconds==900);
    assert(cfg.set("starting_money_max","  31000") && cfg.startMax==3100000);
    FleetPalette colors;
    assert(colors.suffix().empty());
    for(auto bad:{"","[]","[nan,.5,1]","[0,1,inf]","[0,.5,1.001]","[-.1,0,0]","0,1","[1,1,1,0]","[1,1,1", "1,,1","1,0,1junk"})
        assert(!colors.set(3,bad) && colors==FleetPalette{});
    assert(colors.set(0,"[.5,0.01,1]") && colors.set(1,"0.23123, .123, 0") &&
           colors.set(2," [ 0.8, 0, 0.023 ] ") && colors.set(3,"[0.33,0.32,0.31]") && colors.set(4,"[1,1,1]"));
    auto encoded=colors.suffix();
    FleetPalette parsed;
    assert(encoded.size()==91 && parsed.decode(encoded.substr(1)) && parsed==colors);
    assert(!parsed.decode(encoded.substr(2)) && !parsed.decode(encoded.substr(1)+"0") &&
           !parsed.decode(encoded.substr(1,84)+"100001") && parsed==colors);
    localSettings=cfg;localFleet=colors;
    auto custom=open(6000);localSettings={};localFleet={};
    assert(custom.fleet==colors);
    assert(custom.settings==cfg && custom.book->balance(1)!=cfg.startMax);
    custom.rescueSupported=custom.attachmentSupported=true;
    custom.identify(33,"Charlie");flush(custom);
    assert(custom.book->balance(33)==cfg.startMax);
    assert(!custom.edit(Start,3100100,33) && custom.edit(Start,3050000,33));flush(custom);
    assert(custom.book->balance(33)==3050000);
    for(auto k:{Spawner,RescueRule,AttachmentRule}){
        assert(custom.edit(k,1));flush(custom);
        assert(custom.book->ruleDeadline(k)==custom.book->journal.back().when+5400);
        assert(!custom.edit(k,0));
    }
    Session guest;guest.items=fleet();guest.rentalSupported=true;guest.begin(false,22,6100,"Saurus",1,{});
    custom.online[1]=22;sync(custom,guest);
    assert(guest.settings==cfg && guest.book->attached);
    assert(guest.fleet==colors && localFleet==FleetPalette{});
    Message badColor;
    custom.peers[1].dirty=true;
    assert(custom.forGuest(1,badColor) && badColor.valid(badColor.size()) &&
           string(badColor.key)=="MM.armed"+encoded);
    put(badColor.key,"MM.armed#000000");
    auto last=guest.lastReply;
    ++guest.current;guest.fromHost(badColor);
    assert(guest.lastReply==last && guest.fleet==colors && !guest.failure);
    puts("PASS all company INI colors, invalid values, custom host palette on guest and malformed reply rejection.");
    auto quote=custom.book->rentalPrice(custom.items.at("dozer"),custom.rentalPlayers());
    guest.buy("dozer",quote,Hire);sync(custom,guest);
    auto hireId=custom.book->leases.rbegin()->first;
    assert(guest.book->leases.at(hireId).model=="dozer" && guest.book->leases.at(hireId).ticks==900*60);
    auto reloaded=open(7000);
    assert(guest.fleet==colors && reloaded.fleet==FleetPalette{});
    assert(reloaded.settings==Settings{} && reloaded.book->leases.at(hireId).ticks==900*60);
    for(auto k:{Spawner,RescueRule,AttachmentRule})assert(reloaded.book->ruleDeadline(k)==custom.book->ruleDeadline(k));
    auto managementPrefix=std::to_string(hireId)+"/";
    auto& hired=custom.book->leases.at(hireId);
    auto previousPool=custom.book->pool,previousBalance=custom.book->balance(22);
    auto history=custom.book->history.size();
    guest.buy(managementPrefix,0,Dispatch);sync(custom,guest);
    Record placed;placed.kind=Placed;placed.request=hireId;placed.money=hired.ticks;placed.user=100;
    put(placed.key,"dozer_101");assert(custom.enqueue(placed));flush(custom);sync(custom,guest);
    auto key=managementPrefix+"dozer_101";
    custom.rentalClock=600;
    guest.buy(key,1,RentalRespawn);sync(custom,guest);assert(!hired.pending);
    guest.buy(managementPrefix+"dozer_102",0,RentalDespawn);sync(custom,guest);assert(!hired.ready());
    Record stuck;stuck.user=22;stuck.kind=Overturn;stuck.money=900;put(stuck.key,"dozer_101");
    assert(custom.enqueue(stuck));flush(custom);sync(custom,guest);
    guest.buy(key,0,RentalDespawn);sync(custom,guest);assert(custom.book->deployed(key));
    assert(guest.recovery.lease==hireId && guest.recovery.despawn && !guest.confirmRecovery());
    guest.recovery={};
    Record clear;clear.user=22;clear.kind=Recovered;put(clear.key,"dozer_101");
    assert(custom.enqueue(clear));flush(custom);sync(custom,guest);
    guest.buy(key,0,RentalRespawn);assert(!guest.sent);
    Record forbidden;forbidden.kind=RentalRespawn;forbidden.user=22;forbidden.request=913;
    put(forbidden.key,key);assert(custom.quoteRental(forbidden)==Denied);
    guest.buy(key,0,RentalDespawn);sync(custom,guest);
    assert(hired.ready() && hired.ticks==53500 && hired.left(900)==53200);
    guest.buy(managementPrefix,0,Dispatch);sync(custom,guest);
    auto resuming=open(8000);assert(resuming.book->leases.at(hireId).pending);
    placed.user=900;placed.money=hired.left(900);put(placed.key,"dozer_102");
    assert(custom.enqueue(placed));flush(custom);sync(custom,guest);
    custom.rentalClock=950;
    guest.buy(key,0,RentalDespawn);sync(custom,guest);assert(!hired.ready());
    guest.buy(managementPrefix+"dozer_102",0,RentalDespawn);sync(custom,guest);
    assert(hired.ready() && hired.ticks==53150 && guest.book->leases.at(hireId).ready());
    // Old journal entries lacked an anchor and should remain paused.
    Book historical;
    for(auto entry:custom.book->journal){
        if(entry.kind==RentalDespawn && entry.key==managementPrefix+"dozer_102"){
            memset(entry.name,0,sizeof entry.name);entry.seal(entry.serial);
        }
        assert(historical.apply(entry,true));
    }
    assert(historical.leases.at(hireId).left(999999)==53150);
    auto stored=open(9000);auto& parked=stored.book->leases.at(hireId);
    assert(parked.left(1050)==53050 && guest.book->leases.at(hireId).left(1050)==53050);
    assert(parked.left(54100)==0);
    Record yardExpiry;yardExpiry.kind=Expire;yardExpiry.request=hireId;yardExpiry.user=54100;yardExpiry.seal(stored.book->journal.size()+1);
    assert(stored.book->apply(yardExpiry) && !stored.book->leases.count(hireId));
    assert(stored.book->history.size()==history && stored.book->balance(22)==previousBalance &&
           stored.book->pool==previousPool && !stored.book->owns(22,"dozer") && !stored.book->owns(1,"dozer"));
    puts("PASS guest controls, duplicate packets, unpaid rescue and stale deployment rejection, restart, host ticks and unchanged purchase history.");
    // A different operator accepts a rental rescue on the guest. Retry
    // the request and send a conflicting host action for the same incident.
    auto personal=custom.book->balance(1),guestSpent=custom.book->people.at(22).spent;
    auto hostSpent=custom.book->people.at(1).spent;
    auto pool=custom.book->pool;
    auto rescueRows=custom.book->poolActivity;
    auto place=[&](string tag){
        if(hired.ready()){guest.buy(managementPrefix,0,Dispatch);sync(custom,guest);}
        assert(hired.pending);
        placed.money=hired.ticks;placed.user=custom.rentalClock;put(placed.key,tag);
        assert(custom.enqueue(placed));flush(custom);sync(custom,guest);
        assert(hired.instance==tag);
    };
    place("dozer_103");
    stuck.user=1;put(stuck.key,hired.instance);put(stuck.name,"flooded");
    assert(custom.enqueue(stuck));flush(custom);sync(custom,guest);
    auto target=managementPrefix+hired.instance;
    assert(custom.askRentalRecovery(target,RentalDespawn) && guest.askRentalRecovery(target,RentalDespawn));
    assert(!guest.confirmRecovery());guest.recovery.checked=true;
    assert(guest.confirmRecovery() && !guest.confirmRecovery());sync(custom,guest);
    assert(!custom.confirmRecovery() && hired.ready() && !hired.offsiteClock && !custom.book->incidents.count("dozer_103"));
    assert(custom.book->pool==pool-rescueFee && guest.book->pool==pool-rescueFee);
    assert(open(9001).book->pool==pool-rescueFee);
    rescueRows[1].losses-=rescueFee;
    assert(custom.book->poolActivity==rescueRows && guest.book->poolActivity==rescueRows);
    custom.recovery={};
    place("dozer_104");put(stuck.key,hired.instance);put(stuck.name,"tipped");
    assert(custom.enqueue(stuck));flush(custom);sync(custom,guest);
    target=managementPrefix+hired.instance;
    auto stale=custom.book->incidents.at(hired.instance).serial;
    clear.user=1;put(clear.key,hired.instance);
    assert(custom.enqueue(clear) && custom.enqueue(stuck));flush(custom);sync(custom,guest);
    guest.buy(target,rescueFee,RentalDespawn,stale);sync(custom,guest);
    assert(custom.book->pool==pool-rescueFee && !hired.ready());
    assert(custom.askRentalRecovery(target,RentalDespawn));
    custom.recovery.checked=true;assert(custom.confirmRecovery());flush(custom);sync(custom,guest);
    pool-=2*rescueFee;
    assert(hired.ready() && pool<0 && custom.book->pool==pool && guest.book->pool==pool);
    assert(custom.book->balance(22)==previousBalance && custom.book->balance(1)==personal &&
        custom.book->people.at(1).spent==hostSpent && custom.book->people.at(22).spent==guestSpent);
    guest.buy("pool",10000,Deposit);sync(custom,guest);pool+=10000;
    assert(pool<0 && guest.book->pool==pool && custom.book->pool==pool);
    auto n=custom.book->leases.size();
    guest.buy("hauler",custom.book->rentalPrice(custom.items.at("hauler"),2),Hire);sync(custom,guest);
    assert(custom.book->leases.size()==n && custom.book->pool==pool);
    place("dozer_105");put(stuck.key,hired.instance);stuck.when=custom.now()-1000;
    assert(custom.enqueue(stuck));flush(custom);
    Record timeout;timeout.kind=Penalty;timeout.user=1;timeout.money=rescueFee;put(timeout.key,hired.instance);
    assert(custom.enqueue(timeout));flush(custom);sync(custom,guest);pool-=rescueFee;
    assert(custom.book->incidents.at(hired.instance).kind==Penalty && custom.book->pool==pool);
    guest.buy(managementPrefix+hired.instance,0,RentalDespawn);sync(custom,guest);
    auto restored=open(9002);
    assert(restored.book->leases.at(hireId).ready() && restored.book->pool==pool && guest.book->pool==pool);
    rescueRows[1].losses-=2*rescueFee;
    rescueRows[22].gains+=10000;
    assert(restored.book->poolActivity==rescueRows && guest.book->poolActivity==rescueRows && custom.book->poolActivity==rescueRows);
    puts("PASS cumulative gains and rental rescue losses stay separate on host, guest and reload. Correct driver, no duplicate rows or hire costs.");
    assert(restored.book->balance(1)==personal && restored.book->balance(22)==previousBalance-10000);
    assert(restored.book->people.at(1).spent==hostSpent && restored.book->people.at(22).spent==guestSpent+10000);
    puts("PASS pooled guest and host recovery, clock after normal Despawn, stale incident, repeated packets, negative pool, partial deposit, pickup in debt and saved timeout.");
    std::cout<<"PASS Delivery Settings popup input, abort, lease invalidation and Spawn at five sizes, per-copy defaults and guest request validation.\n";
    std::cout<<"PASS station input after guest change and skipped frames, INI defaults, custom hours, all three rule deadlines, cap, guest sync and persistent terms.\n";
    std::filesystem::remove_all(folder);
    std::cout<<"PASS rental math, host and guest, duplicate messages, quote race, donation limits, five UI sizes, attachments, spawn guard, file replay, map transfer and expiry.\n";
}
