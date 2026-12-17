#include "ui.hpp"
#include "imgui_internal.h"
#include <cassert>
#include <iostream>
using namespace money;
std::set<string> images;
void draw(const Item& item,ImDrawList* list,ImVec2 a,ImVec2 b){
    images.insert(item.key);
    ui::noPicture(item,list,a,b);
}
int main(){
    auto ctx=ImGui::CreateContext();
    ImGuiIO &io=ImGui::GetIO();io.IniFilename=nullptr;io.DeltaTime=1.f/60;
    ImFont *reg=io.Fonts->AddFontDefault(),*bold=reg;
    io.Fonts->Build();
    {
        ui::NumberStyle european{'.',','};
        char input[48]="2300000,25";
        ImGuiInputTextCallbackData d;
        d.Buf=input;d.BufTextLen=int(strlen(input));d.BufSize=sizeof input;
        d.CursorPos=d.SelectionStart=d.SelectionEnd=d.BufTextLen;
        ui::regroup(d,"",false,false,european);
        assert(string(input)=="2.300.000,25" && d.CursorPos==12 && d.BufDirty);
        strcpy(input,"2300.000,25");d.BufTextLen=int(strlen(input));
        d.CursorPos=d.SelectionStart=d.SelectionEnd=1;
        ui::regroup(d,"2.300.000,25",false,true,european);
        assert(string(input)=="200.000,25" && d.CursorPos==1);
    }
    Session s;s.contractNumber=12345;s.rescueSupported=true;s.host=true;s.loaded=true;s.self=1;s.current=20000;
    s.items.emplace("loader",Item{"loader","Loader",5100000,Category::Vehicles});
    s.items.emplace("pipe",Item{"pipe","Pipe",125015,Category::Materials});
    s.items.emplace("truck",Item{"truck","Dump truck",7000000,Category::Vehicles});
    s.items.emplace("dozer",Item{"dozer","Crawler dozer",500000,Category::Vehicles});
    s.items.emplace("cz_580_paver",Item{"cz_580_paver","CZ 580 Paver",0,Category::Vehicles,false,true});
    s.items.emplace("rock_bucket",Item{"rock_bucket","Rock bucket",0,Category::Attachments,false});
    s.items.emplace("mod_bucket",Item{"mod_bucket","Wide bucket",0,Category::Attachments,false,true});
    s.items.emplace("trailer",Item{"trailer","Tipping trailer",0,Category::Trailers,false});
    for(int j=0;j<30;++j){
        auto key="test_"+std::to_string(j);
        s.items.emplace(key,Item{key,"Wheel loader with long name "+std::to_string(j),0,Category::Vehicles,false,true});
    }
    for(int i=1;i<=8;i++){
        Record r;r.kind=Join;r.user=i;r.money=openingFunds;put(r.key,"opening");put(r.name,i==1?"Tim":("Player "+std::to_string(i)));
        r.seal(s.book->journal.size()+1);assert(s.book->apply(r));
        if(i==1)continue; // the first operator has not purchased yet
        r.kind=Buy;r.request=900+i;r.money=51000;put(r.key,"loader");r.when=1797327000+i*375;
        r.seal(s.book->journal.size()+1);assert(s.book->apply(r));
    }
    for(const auto& [id,item]:s.items){
        if(!item.autoPriced())continue;
        s.automatic.emplace(id,valuation::evaluate({id,item.group,{},{},true}));
        s.book->prices.emplace(id,s.automatic.at(id).price);s.book->generated.insert(id);
    }
    s.book->spawnerSerial=1;
    s.online[1]=2;s.online[2]=3;s.peers[1].id=2;s.peers[1].confirmed=1;s.peers[1].confirmedAt=s.current;
    s.profileSupported=true;s.book->mapName="Quarry Road";
    auto checkPaper=[](const char* title){
        auto w=ImGui::FindWindowByName(title);
        assert(w && w->Active);
        auto& verts=w->DrawList->VtxBuffer;
        const auto top=IM_COL32(239,224,166,255),bottom=IM_COL32(220,201,127,255);
        for(int k=0;k+3<verts.Size;++k){
            if(verts[k].col==top && verts[k+1].col==top &&
               verts[k+2].col==bottom && verts[k+3].col==bottom &&
               verts[k].pos.x==w->Pos.x && verts[k].pos.y==w->Pos.y &&
               verts[k+2].pos.x==w->Pos.x+w->Size.x &&
               verts[k+2].pos.y==w->Pos.y+w->Size.y)return;
        }
        assert(false && "Escape menu gradient missing");
    };
    int count=0;
    for(auto size:{ImVec2(1600,1000),ImVec2(1280,720),ImVec2(1920,1080),ImVec2(3840,2160),ImVec2(1024,768)}){
        io.DisplaySize=size;
        for(int i=0;i<6;i++){
            ui::View v;v.admin=i<=2;v.players=i>0;v.player=i==2?2:0;v.history=i==4;v.rules=i==5;
            for(int k=0;k<4;k++){
                ImGui::NewFrame();
                const auto before=ImGui::GetStyle();
                v.frame(s,i>=3,size.y/1080.f,reg,bold,draw);
                assert(!memcmp(before.Colors,ImGui::GetStyle().Colors,sizeof before.Colors));
                ImGui::Render();
                auto d=ImGui::GetDrawData();
                assert(d && d->Valid && d->TotalVtxCount>100);
                if(k==3){
                    if(i<=2)checkPaper("DirtTownMoneyMatters##dmm");
                    if(i==3 || i==4)checkPaper("Player funds##dmm");
                    if(i==4)checkPaper("Purchased Items##dmm");
                    if(i==5)checkPaper("Shop Rules##dtmm");
                }
                for(auto w:ctx->Windows)if(w->Active && !w->IsFallbackWindow && !(w->Flags&ImGuiWindowFlags_ChildWindow)){
                    assert(w->Pos.x>=0 && w->Pos.y>=0 && w->Pos.x+w->Size.x<=size.x+1 && w->Pos.y+w->Size.y<=size.y+1);
                }
                count++;
            }
        }
    }
    std::cout<<"PASS: Escape paper on prices, funding, rules, funds and history. Game colors restored.\n";
    for(auto size:{ImVec2(1600,1000),ImVec2(1280,720),ImVec2(1920,1080),ImVec2(3840,2160),ImVec2(1024,768)}){
        io.DisplaySize=size;
        ui::View v;v.admin=v.rules=v.ruleWarning=true;v.warningEpoch=s.epoch;v.warningContract=s.contractNumber;
        auto render=[&](){
            ImGui::NewFrame();v.frame(s,false,size.y/1080.f,reg,bold,draw);ImGui::Render();
        };
        render();render();render();
        auto w=ImGui::FindWindowByName(ui::View::warningId);
        assert(w && w->Active && w->Pos.x>=0 && w->Pos.y>=0);
        assert(w->Pos.x+w->Size.x<=size.x && w->Pos.y+w->Size.y<=size.y);
        // Non-integer DPI scaling can leave a fractional pixel in ScrollMax.
        assert(w->ScrollMax.x<0.01f && w->ScrollMax.y<0.01f);
        v.admin=v.rules=false;render();
        assert(ctx->OpenPopupStack.empty() && !v.ruleWarning && s.todo.empty());
    }
    std::cout<<"PASS: rescue confirmation fits without scrolling at five resolutions.\n";
    io.DisplaySize={1920,1080};
    ui::View interactive;
    auto frame=[&](bool station){
        ImGui::NewFrame();interactive.frame(s,station,1,reg,bold,draw);ImGui::Render();
    };
    auto click=[&](int x,int y,bool station){
        io.AddMousePosEvent(float(x),float(y));frame(station);frame(station);
        io.AddMouseButtonEvent(0,true);frame(station);
        io.AddMouseButtonEvent(0,false);frame(station);frame(station);
    };
    frame(true);frame(true);
    ImGui::NewFrame();
    const string line="Prices $1,000,000.50 and $1.000.000,50 require massive equipment and verified objectives.";
    const string prefix="Each player starts with $20,400 unless your previous map forwarded a balance for their ";
    const string funding=prefix+"Steam ID.";
    for(const char* partial:{"St","Steam","Steam I"}){
        float width=ImGui::CalcTextSize((prefix+partial).c_str()).x;
        assert(ui::View::wrapWords(funding,width)==prefix.substr(0,prefix.size()-1)+"\nSteam ID.");
    }
    assert(ui::View::wrapWords(funding,ImGui::CalcTextSize(funding.c_str()).x)==funding);
    for(int width=110;width<=1100;++width){
        auto wrapped=ui::View::wrapWords(funding,float(width));
        assert(wrapped.find("Steam ID.")!=string::npos);
        std::replace(wrapped.begin(),wrapped.end(),'\n',' ');
        assert(wrapped==funding);
    }
    std::cout<<"PASS: Funding wraps at whole words and keeps Steam ID together across 991 widths.\n";
    for(int width=20;width<=510;width+=3){
        auto wrapped=ui::View::wrapWords(line,float(width));
        std::replace(wrapped.begin(),wrapped.end(),'\n',' ');
        assert(wrapped==line);
    }
    ImGui::Render();
    click(1790,286,true);assert(interactive.history);
    put(interactive.filter,"Player 5");frame(true);assert(interactive.match.size()==1);
    frame(false);assert(!interactive.history);
    interactive.admin=true;frame(false);frame(false);
    // Interactive checks at the 1080p reference size.
    assert(interactive.page==Category::Vehicles && images.count("dozer") && images.count("cz_580_paver"));
    click(1430,168,false);assert(!interactive.rules && interactive.admin);
    auto hostWindow=ImGui::FindWindowByName("DirtTownMoneyMatters##dmm");
    auto hostPos=hostWindow->Pos,hostSize=hostWindow->Size;
    auto sameWindow=[&](){
        auto other=ImGui::FindWindowByName("Shop Rules##dtmm");
        assert(hostWindow->Active && (!other || !other->Active));
        assert(hostPos.x==hostWindow->Pos.x && hostPos.y==hostWindow->Pos.y &&
               hostSize.x==hostWindow->Size.x && hostSize.y==hostWindow->Size.y);
    };
    click(854,222,false);assert(interactive.rules && interactive.admin);
    frame(false);sameWindow();

    s.epoch=86;
    static int64_t simulatedTime=1797508800;
    s.wallTime=[](){return simulatedTime;};
    auto f10Warning=[&](){
        click(417,343,false);frame(false);
        auto w=ImGui::FindWindowByName(ui::View::warningId);
        assert(w && w->Active && interactive.ruleWarning && interactive.warningRule==Spawner);
        assert(!s.blockSpawner() && !s.book->disableSpawner && s.todo.empty());
        return w;
    };
    auto f10Modal=f10Warning();
    click(int(f10Modal->Pos.x+95),int(f10Modal->Pos.y+f10Modal->Size.y-34),false);
    assert(!interactive.ruleWarning && s.todo.empty() && !s.blockSpawner());
    f10Warning();++s.contractNumber;frame(false);frame(false);--s.contractNumber;
    assert(!interactive.ruleWarning && s.todo.empty() && !s.blockSpawner());
    s.rescueSupported=false;
    f10Modal=f10Warning();
    click(int(f10Modal->Pos.x+f10Modal->Size.x-100),int(f10Modal->Pos.y+f10Modal->Size.y-34),false);
    auto commitF10=[&](bool on){
        assert(s.todo.size()==1 && s.todo.front().row.kind==Spawner && s.todo.front().row.money==on);
        assert(s.blockSpawner());
        auto r=s.todo.front().row;r.seal(s.book->journal.size()+1);
        assert(s.book->apply(r));s.todo.clear();frame(false);frame(false);
    };
    commitF10(true);
    assert(s.book->spawnerLockLeft(s.now())==86400 && !s.book->rescueLockLeft(s.now()));
    simulatedTime+=86399;frame(false);click(417,343,false);
    assert(!interactive.ruleWarning && s.todo.empty() && s.blockSpawner());
    ++simulatedTime;frame(false);click(417,343,false);
    commitF10(false);
    assert(!s.blockSpawner());s.rescueSupported=true;
    puts("PASS F10 popup, cancel, contract switch, no rescue dependency, 24-hour lock and exact expiry.");
    auto openWarning=[&](){
        click(417,377,false);frame(false);
        auto w=ImGui::FindWindowByName(ui::View::warningId);
        assert(w && w->Active && interactive.ruleWarning && !s.book->rescues && s.todo.empty());
        return w;
    };
    auto warning=openWarning();
    click(int(warning->Pos.x+100),int(warning->Pos.y+warning->Size.y-34),false);
    assert(!interactive.ruleWarning && interactive.rules && s.todo.empty() && !s.book->rescues);
    openWarning();
    io.AddKeyEvent(ImGuiKey_Escape,true);frame(false);
    io.AddKeyEvent(ImGuiKey_Escape,false);frame(false);
    assert(interactive.rules && !interactive.ruleWarning && s.todo.empty());
    openWarning();++s.epoch;frame(false);frame(false);
    assert(!interactive.ruleWarning && s.todo.empty());
    warning=openWarning();
    click(int(warning->Pos.x+warning->Size.x-100),int(warning->Pos.y+warning->Size.y-34),false);
    assert(!interactive.ruleWarning && interactive.rules);
    assert(s.todo.size()==1 && s.todo.front().row.kind==RescueRule && s.todo.front().row.money==1);
    auto change=s.todo.front().row;change.seal(uint32_t(s.book->journal.size()+1));
    assert(s.book->apply(change));s.todo.clear();frame(false);
    auto rulesText=[&](){
        ImGui::NewFrame();ImGui::LogToBuffer();
        interactive.frame(s,false,1,reg,bold,draw);
        string text=ctx->LogBuffer.c_str();
        ImGui::LogFinish();ImGui::Render();
        return text;
    };
    auto text=rulesText();
    assert(text.find("MAP EQUIPMENT")!=string::npos && text.find("conveyors")!=string::npos);
    assert(text.find("Solo play")!=string::npos && text.find("In multiplayer")!=string::npos);
    assert(text.find("Unlocks in")!=string::npos && text.find("24:00:00")!=string::npos);
    ++simulatedTime;
    assert(rulesText().find("23:59:59")!=string::npos);
    simulatedTime=change.when+ruleLockSeconds-1;
    assert(rulesText().find("00:00:01")!=string::npos);
    click(417,377,false);
    assert(s.book->rescues && s.todo.empty() && !interactive.ruleWarning);
    // The former checkbox hit area is inert before and after expiry.
    auto master=[&](){
        auto win=ImGui::FindWindowByName("DirtTownMoneyMatters##dmm");
        ImGui::NewFrame();ImGui::PushFont(bold,22);
        float stationWidth=ImGui::CalcTextSize("FORWARD STATION").x;ImGui::PopFont();
        ImGui::PushFont(bold,19);
        auto x=win->Pos.x+17+18+18+19+12+stationWidth+ImGui::CalcTextSize("MONEY MATTERS").x;
        ImGui::PopFont();ImGui::Render();
        click(int(x),int(win->Pos.y+32),false);
    };
    interactive.rules=false;frame(false);frame(false);
    master();assert(s.armed() && s.todo.empty());
    ++simulatedTime;
    master();assert(s.armed() && s.todo.empty());
    s.todo.clear();interactive.rules=true;frame(false);frame(false);
    text=rulesText();
    assert(text.find("Unlocks in")==string::npos && text.find("You can turn this off now.")!=string::npos);
    std::cout<<"PASS: rendered countdown 24:00:00 to 23:59:59 and 00:00:01 to unlocked.\n";
    click(417,377,false);
    assert(!interactive.ruleWarning && s.todo.size()==1 && !s.todo.front().row.money);
    auto offRule=s.todo.front().row;offRule.seal(uint32_t(s.book->journal.size()+1));
    assert(s.book->apply(offRule));s.todo.clear();
    s.wallTime=[](){return int64_t(std::time(nullptr));};
    std::cout<<"PASS: host confirmation, Cancel, Escape, map change, locked checkbox and re-enable controls.\n";
    click(462,221,false);sameWindow();assert(!interactive.rules && interactive.admin && !interactive.players);
    // Reproduce the white/zero-width inherited cursor at the game UI scale.
    auto& style=ImGui::GetStyle();
    auto orig=style.Colors[ImGuiCol_InputTextCursor];
    float origWidth=style.InputTextCursorSize;
    bool origBlink=io.ConfigInputTextCursorBlink;
    style.Colors[ImGuiCol_InputTextCursor]=ImVec4(1,1,1,1);
    style.InputTextCursorSize=0;
    io.ConfigInputTextCursorBlink=false;
    auto cursorVisible=[&](){
        int pixels=0;
        auto color=ImGui::ColorConvertFloat4ToU32(ui::caret);
        for(auto l:ImGui::GetDrawData()->CmdLists)
            for(auto& v:l->VtxBuffer)if(v.col==color)++pixels;
        assert(!io.ConfigInputTextCursorBlink && style.InputTextCursorSize==0);
        assert(style.Colors[ImGuiCol_InputTextCursor].x==1.f);
        return pixels!=0;
    };
    auto press=[&](ImGuiKey k){
        io.AddKeyEvent(k,true);frame(false);io.AddKeyEvent(k,false);frame(false);
    };
    auto selectAll=[&](){
        io.AddKeyEvent(ImGuiMod_Ctrl,true);press(ImGuiKey_A);io.AddKeyEvent(ImGuiMod_Ctrl,false);frame(false);
        assert(ctx->InputTextState.HasSelection());
    };
    auto type=[&](const char* characters){
        io.AddInputCharactersUTF8(characters);frame(false);
    };
    auto &input=ctx->InputTextState;
    click(1280,697,false);
    assert(ctx->ActiveId && ctx->ActiveId==input.ID && !input.HasSelection());
    assert(cursorVisible());
    bool off=false,back=false;
    for(int i=0;i<110;i++){
        frame(false);
        bool visible=cursorVisible();
        off|=!visible;back|=off && visible;
    }
    assert(off && back);
    selectAll();
    for(const char* c:{"2","3","0","0","0","0","0"})type(c);
    assert(string(interactive.amount)=="2,300,000" && input.GetCursorPos()==9 && cursorVisible());
    press(ImGuiKey_Home);press(ImGuiKey_RightArrow);press(ImGuiKey_RightArrow);
    assert(input.GetCursorPos()==2);
    press(ImGuiKey_Backspace);
    assert(string(interactive.amount)=="300,000" && input.GetCursorPos()==0);
    press(ImGuiKey_RightArrow);press(ImGuiKey_RightArrow);press(ImGuiKey_RightArrow);
    press(ImGuiKey_Delete);
    assert(string(interactive.amount)=="30,000" && input.GetCursorPos()==4);
    press(ImGuiKey_Home);press(ImGuiKey_RightArrow);type("4");
    assert(string(interactive.amount)=="340,000" && input.GetCursorPos()==2);
    press(ImGuiKey_End);type(".75");
    assert(string(interactive.amount)=="340,000.75");
    click(1198,697,false);
    assert(input.GetCursorPos()>0 && input.GetCursorPos()<int(strlen(interactive.amount)) && !input.HasSelection());
    selectAll();type("1200000.01");
    press(ImGuiKey_Enter);
    assert(s.todo.empty());
    click(1280,697,false);
    selectAll();type("1200000");press(ImGuiKey_Enter);
    assert(s.todo.size()==1 && s.todo.front().row.kind==Price && s.todo.front().row.money==maxPrice);
    assert(!strcmp(s.todo.front().row.name,"host"));
    s.todo.clear();
    assert(!cursorVisible());
    interactive.selected="cz_580_paver";frame(false);
    click(1270,783,false);
    assert(s.todo.size()==1 && s.todo.front().row.kind==Price && !strcmp(s.todo.front().row.name,"auto") &&
           s.todo.front().row.money==s.automatic.at("cz_580_paver").price);
    s.todo.clear();
    style.Colors[ImGuiCol_InputTextCursor]=orig;
    style.InputTextCursorSize=origWidth;
    io.ConfigInputTextCursorBlink=origBlink;
    click(646,223,false);assert(interactive.players);
    io.AddMousePosEvent(990,313);frame(false);frame(false);
    io.AddMouseButtonEvent(0,true);frame(false);
    assert(interactive.fundingDragging && s.todo.empty());
    io.AddMousePosEvent(1500,313);frame(false);frame(false);
    assert(interactive.fundingEdit==50 && s.todo.empty());
    io.AddMouseButtonEvent(0,false);frame(false);frame(false);
    assert(s.todo.size()==1 && s.todo.front().row.kind==FundingMultiplier && s.todo.front().row.money==50);
    s.todo.clear();frame(false);assert(interactive.fundingEdit==10);
    click(854,222,false);sameWindow();assert(interactive.rules && !interactive.players);
    click(646,223,false);sameWindow();assert(!interactive.rules && interactive.players);
    puts("PASS Shop Rules shares the host window with Funding and Shop Prices, including direct switches in both directions.");
    puts("PASS slider previews drag and writes only on release.");
    s.liveObjectives=s.book->objectives=0;s.profileSupported=false;frame(false);
    assert(s.activeForwarding());
    click(925,395,false);
    assert(s.todo.size()==1 && s.todo.front().row.kind==Forward && !s.todo.front().row.money);
    click(925,395,false);assert(s.todo.size()==1);
    s.book->contractForward=false;s.todo.clear();frame(false);
    click(925,395,false);
    assert(s.todo.size()==1 && s.todo.front().row.kind==Forward && s.todo.front().row.money==1);
    s.todo.clear();s.book->contractForward=true;s.profileSupported=true;
    puts("PASS F2 contract forwarding defaults on, both clicks work before live objectives, and pending edits cannot repeat.");
    s.contractNumber=0;frame(false);frame(false); // Standalone map forwarding controls.
    click(925,395,false);assert(s.todo.empty() && !s.verifiedObjectives() && !s.edit(Forward,1));
    s.book->objectives=Book::progress(5,5);
    click(925,395,false);assert(s.todo.empty()); // stale save, no live sample
    s.liveObjectives=s.book->objectives=Book::progress(0,5);
    click(925,395,false);assert(s.todo.empty()); // No F2 configuration outside a contract
    assert(s.edit(Forward,1)); // Legacy map ledger still accepts the verified setting
    assert(s.todo.size()==1 && s.todo.front().row.kind==Forward && s.todo.front().row.money==1);
    s.todo.clear();s.contractNumber=12345;frame(false);frame(false);
    click(542,396,false);assert(interactive.player!=0);
    assert(string(interactive.amount)=="20,400");
    click(1050,682,false);selectAll();type("20400.01");press(ImGuiKey_Enter);assert(s.todo.empty());
    click(1050,682,false);selectAll();type("20400");press(ImGuiKey_Enter);
    assert(s.todo.size()==1 && s.todo.front().row.kind==Start && s.todo.front().row.money==2040000);
    s.todo.clear();click(1050,682,false);selectAll();io.AddInputCharactersUTF8("7300");frame(false);press(ImGuiKey_Enter);
    assert(s.todo.size()==1 && s.todo.front().row.kind==Start && s.todo.front().row.money==730000);
    s.todo.clear();
    // Only a completed purchase closes the host's starting funds editor.
    Record order;order.user=interactive.player;order.kind=Buy;order.money=30000;order.request=20217;
    put(order.key,"loader");
    assert(s.enqueue(order) && !s.startingFundsLocked(order.user));
    assert(rulesText().find("CHANGE STARTING FUNDS")!=string::npos);
    order.seal(s.book->journal.size()+1);assert(s.book->apply(order));s.todo.clear();
    frame(false);frame(false);
    click(1050,682,false);type("123");press(ImGuiKey_Enter);
    assert(s.todo.empty() && s.startingFundsLocked(order.user) && !s.edit(Start,123,order.user));
    auto fundsText=rulesText();
    assert(fundsText.find("STARTING FUNDS LOCKED")!=string::npos && fundsText.find("first purchase")!=string::npos);
    click(462,221,false);assert(!interactive.players);
    click(850,271,false);assert(interactive.page==Category::Attachments && images.count("rock_bucket"));
    click(730,398,false);assert(interactive.selected=="mod_bucket");
    click(1314,740,false);assert(!s.todo.empty() && s.todo.front().row.kind==Price && string(s.todo.front().row.key)=="mod_bucket");
    click(1068,271,false);assert(interactive.page==Category::Trailers && images.count("trailer"));
    click(1236,271,false);assert(interactive.page==Category::Materials && images.count("pipe"));
    click(1415,271,false);assert(interactive.page==Category::Mods && interactive.matches(s.items).size()==32);
    put(interactive.search,"mod_bucket");frame(false);frame(false);
    assert(interactive.selected=="mod_bucket" && interactive.matches(s.items).size()==1);
    put(interactive.search,"zzzzzzz");frame(false);assert(interactive.selected.empty());
    click(505,271,false);assert(interactive.page==Category::All && !interactive.search[0]);
    click(681,271,false);assert(interactive.page==Category::Vehicles);
    io.AddMousePosEvent(600,470);frame(false);frame(false);
    for(int i=0;i<14;i++){io.AddMouseWheelEvent(0,-5);frame(false);}
    assert(images.count("test_9"));
    click(1068,271,false);assert(interactive.page==Category::Trailers && interactive.selected=="trailer");
    // A disabled mod, even one that was selected, leaves every filter and the editor.
    s.items.at("trailer").modded=true;
    s.items.at("trailer").available=false;
    images.clear();frame(false);frame(false);
    assert(!images.count("trailer") && interactive.selected.empty() && interactive.focus.empty());
    for(auto page:{Category::All,Category::Trailers,Category::Mods}){
        interactive.page=page;put(interactive.search,"trailer");frame(false);
        assert(interactive.matches(s.items).empty() && interactive.selected.empty());
    }
    assert(!interactive.categoryCounts(s.items)[int(Category::Trailers)]);
    s.items.at("trailer").available=true;
    s.book->prices["trailer"]=0;frame(false);
    assert(interactive.selected=="trailer" && string(interactive.amount)=="0");
    s.todo.clear();click(1314,740,false);
    assert(s.todo.size()==1 && s.todo.front().row.kind==Price && s.todo.front().row.money==0);
    s.host=false;s.advertisedMode=1;s.total=uint32_t(s.book->journal.size());s.lastReply=s.current;
    frame(false);assert(!interactive.admin && s.ready());
    interactive.rules=true;frame(false);frame(false);assert(!interactive.admin && interactive.rules);
    auto guestWindow=ImGui::FindWindowByName("Shop Rules##dtmm");
    assert(guestWindow && guestWindow->Active && !hostWindow->Active);
    assert(guestWindow->Size.x==976 && guestWindow->Size.y==674);
    auto readOnly=rulesText();
    assert(readOnly.find("MAP EQUIPMENT")!=string::npos && readOnly.find("excavators")!=string::npos);
    assert(readOnly.find("Solo play")!=string::npos && readOnly.find("In multiplayer")!=string::npos);
    assert(readOnly.find("Forward funds")!=string::npos && readOnly.find("Disable F10 spawning")==string::npos);
    s.todo.clear();click(539,362,false);click(539,396,false);assert(s.todo.empty());
    puts("PASS guest F2 uses the original read-only Shop Rules window, size and permissions.");
    io.AddKeyEvent(ImGuiKey_Escape,true);frame(false);io.AddKeyEvent(ImGuiKey_Escape,false);frame(false);
    assert(!interactive.rules && !interactive.admin);
    // Exercise the actual mouse path. Derive positions from the modal
    // so the test remains independent of the configured game font.
    s.host=true;s.epoch=23;s.book->rescues=true;s.todo.clear();
    Record down;down.kind=Overturn;down.serial=71;down.user=s.self;down.money=900;
    put(down.key,"loader_1");down.when=s.now()-121;s.book->incidents[down.key]=down;
    for(bool despawn:{false,true}){
        s.recovery={down.key,down.serial,s.epoch,0,0,despawn,false};
        frame(false);frame(false);frame(false);
        auto win=ImGui::FindWindowByName("Vehicle recovery##dtmm");assert(win && win->Active);
        auto left=win->Pos.x, bottom=win->Pos.y+win->Size.y;
        click(int(left+415),int(bottom-35),false);
        assert(!s.recovery.checked && !s.recovery.submitted && s.todo.empty());
        click(int(left+30),int(bottom-87),false);
        assert(s.recovery.checked && !s.recovery.submitted && s.todo.empty());
        click(int(left+415),int(bottom-35),false);
        assert(s.recovery.submitted && s.todo.size()==1 && s.todo.front().row.kind==Penalty);
        assert(!strcmp(s.todo.front().row.name,despawn?"despawn":"respawn"));
        s.recovery={};s.todo.clear();frame(false);frame(false);assert(!interactive.recoveryPopup);
    }
    s.recovery={down.key,down.serial,s.epoch};frame(false);frame(false);
    auto modal=ImGui::FindWindowByName("Vehicle recovery##dtmm");
    click(int(modal->Pos.x+100),int(modal->Pos.y+modal->Size.y-35),false);
    assert(!s.recovery.serial && s.todo.empty() && !interactive.recoveryPopup);
    std::cout<<"PASS: actual checkbox, disabled/enabled respawn and despawn, Cancel.\n";
    ImGui::DestroyContext();
    std::cout<<"PASS: "<<count<<" ImGui frames across 1600x1000, 720p, 1080p, 4K and 4:3\n";
}
