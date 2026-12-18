#include "clipboard.hpp"
#include <cassert>
#include <iostream>
using namespace money;
using namespace money::contract;
static vector<Site> rows={
    {"game/flower","FLOWER HILL",{"flower_02.save","flower_01.save"}},
    {"valley","VALLEY",{}},
    {"own/test","TEST",{"test.save"}},
    {"ws/1","BACKYARD_SHENANIGANS",{}},
    {"ws/2","HILLY HAULS II",{}},
    {"ws/3","MINETOWN",{}},
    {"ws/4","HILLY HAULS WINTER",{}},
    {"ws/5","ALPINE HAULS",{}},
    {"ws/6","QUACKISTAN",{}}
};
static void pump(Session& g){
    for(int i=0;i<100 && (!g.ready() || g.io || !g.todo.empty());++i)
        g.advance([](int,const Record&){return false;});
    assert(g.ready() && !g.failure && g.todo.empty() && !g.io);
}
static void sourceWorlds(const Path& folder){
    auto saves=folder.parent_path().parent_path()/"saves";
    std::filesystem::create_directories(saves);
    for(string file:{"flower_01.save","flower_02.save","test.save"})std::ofstream(saves/file)<<"DIGSAVEG "<<file;
}
static void gameplay(Path folder){
    Desk d;assert(d.init(folder,42,"Test"));
    assert(!d.enabled && !d.editor.armed() && !d.create() && d.plan.number>=10000 && d.plan.number<=99999);
    d.enable(true);assert(!d.create());
    assert(d.plan.add(rows[0],rows[0].saves[1]));
    assert(!d.plan.add(rows[0],"") && !d.plan.add(rows[1],"other.save"));
    assert(d.plan.add(rows[1],""));
    assert(d.editor.edit(Start,1034500,42));d.advance();
    assert(d.editor.edit(Spawner,1));d.advance();
    assert(d.editor.edit(RescueRule,1));d.advance();
    d.editor.attachmentSupported=true;
    assert(d.editor.edit(AttachmentRule,1));d.advance();
    const auto deadline=d.editor.book->attachmentUnlockAt;assert(deadline>0);
    d.enable(false);d.advance();assert(!d.enabled && d.editor.armed() && !d.editor.edit(SystemMode,0));
    d.enable(true);assert(d.enabled && d.editor.armed());
    assert(!d.editor.edit(FundingMultiplier,9) && !d.editor.edit(FundingMultiplier,51));
    assert(d.editor.edit(FundingMultiplier,23) && !d.editor.edit(FundingMultiplier,33));d.advance();
    d.editor.items.emplace("truck",Item{"truck","Hauler",800000,Category::Vehicles});
    assert(d.editor.edit(Price,700000,0,"truck"));d.advance();
    Desk copy=d;
    sourceWorlds(folder);
    assert(d.create() && !copy.create());
    string launch;
    auto saved=d.worldName(0),fresh=d.worldName(1);
    assert(leaf(saved)=="flower_01.mm.save" && leaf(fresh)=="valley.mm.save");
    assert(d.prepareLaunch(rows,launch) && launch==saved);
    assert(std::filesystem::file_size(saved)==std::filesystem::file_size(d.sourceFile("flower_01.save")));
    assert(!std::filesystem::equivalent(saved,d.sourceFile("flower_01.save")));
    std::ofstream(saved,std::ios::app)<<" progress";
    string original;std::getline(std::ifstream(d.sourceFile("flower_01.save")),original);
    assert(original=="DIGSAVEG flower_01.save");
    assert(d.plan.file(folder).filename()=="contract_"+std::to_string(d.plan.number)+".DirtTownMoneyMatters");
    assert(d.resolve(rows,true).save==SIZE_MAX);
    std::swap(rows[0].saves[0],rows[0].saves[1]);
    auto solo=d.resolve(rows,false);assert(solo.action==8 && solo.save==SIZE_MAX);
    auto host=d.resolve(rows,true);assert(host.action==2 && host.save==SIZE_MAX);
    assert(!d.enter("valley","flower_01.save",42) && !d.enter("game/flower","flower_02.save",42));
    assert(!d.enter("game/flower","flower_01.save",13));
    assert(!d.enter("game/flower","flower_01.save",42) && d.enter("game\\flower",saved,42));
    auto id=d.plan.number;
    auto play=[&](Session& g){
        g.headerBytes=d.editor.headerBytes;g.contractNumber=d.plan.number;
        g.begin(true,42,555,"Test",0,d.editor.path,{},folder);pump(g);
        assert(g.book->fundingTenths==23);
        assert(g.blockQuickChange() && g.book->attachmentUnlockAt==deadline);
        assert(g.armed() && g.book->disableSpawner && g.book->rescues && g.book->prices.at("truck")==700000);
        assert(!std::filesystem::exists(folder/"DirtTownMoneyMatters-42.last"));
    };
    Session g;play(g);
    assert(g.book->stage==1 && g.book->mapName=="FLOWER HILL" && g.book->balance(42)==1034500);
    Record r;r.kind=Earn;r.user=42;r.money=12345;assert(g.enqueue(r));pump(g);
    r={};r.kind=Objectives;r.money=Book::progress(1,2);assert(g.enqueue(r));pump(g);
    const auto length=std::filesystem::file_size(d.editor.path);
    Desk restart;assert(restart.init(folder,42,"Test") && restart.plan.number==id && !restart.enabled);
    for(int frame=0;frame<120;++frame)restart.advance();
    assert(!restart.enabled && restart.parked && restart.editor.armed() && !restart.canEdit());
    assert(!restart.resolve(rows,true).action && !restart.enter("game/flower",saved,42));
    assert(std::filesystem::file_size(d.editor.path)==length);
    restart.enable(true);assert(restart.enabled && !restart.parked);
    assert(std::filesystem::file_size(d.editor.path)==length);
    puts("PASS contract starts disabled after restart, retaining the saved rules and account.");
    assert(restart.next()==0 && restart.enter("game/flower",saved,42));
    auto changed=rows;changed[0].saves.erase(changed[0].saves.begin());
    assert(restart.resolve(changed,true).action==2 && restart.prepareLaunch(changed,launch) && launch==saved);
    changed.erase(changed.begin());assert(!restart.resolve(changed,true).action);
    r.money=Book::progress(2,2);assert(g.enqueue(r));pump(g);
    assert(d.open(id) && d.next()==1);
    assert(d.resolve(rows,true).action==3);
    assert(d.resolve(rows,false).action==1);
    assert(d.prepareLaunch(rows,launch) && launch==fresh);
    assert(d.enter("valley",fresh,42));
    Session second;play(second);
    assert(second.book->stage==2 && second.book->mapName=="VALLEY" && !second.book->complete());
    assert(second.book->balance(42)==1046845 && d.next()==1);
    assert(!d.prepareLaunch(rows,launch));
    std::ofstream(fresh)<<"new game";assert(d.prepareLaunch(rows,launch) && launch==fresh);
    rows[1].saves={"valley_02.save","valley_01.save"};
    auto resumed=d.resolve(rows,true);
    assert(resumed.action==2 && resumed.save==SIZE_MAX && resumed.site==1);
    assert(second.enqueue(r));pump(second);assert(d.open(id) && d.finished());
    assert(d.resolve(rows,true).action==2 && d.select(0) && d.resolve(rows,false).site==0);
    Book guest;
    for(auto& entry:d.editor.book->journal)assert(guest.apply(entry));
    assert(guest.fundingTenths==23 && guest.attached && guest.attachmentUnlockAt==deadline);
    assert(!d.ownerOf("game/flower","Flower_01.save") && d.ownerOf("game/flower",saved)==id && !d.ownerOf("game/flower","flower_02.save"));
    assert(d.ownerOf("valley",fresh)==id && !d.ownerOf("valley","valley_02.save"));
    assert(!d.ownerOf("another","valley_01.save"));
    assert(d.fresh() && d.enabled && !d.editor.book->rescues && d.editor.book->fundingTenths==10);
    assert(!d.editor.book->attached && !d.editor.book->attachmentUnlockAt);
    assert(d.plan.number!=id && d.ownerOf("valley",fresh)==id);
    assert(d.open(id) && d.editor.book->rescues && d.editor.book->fundingTenths==23);
    assert(d.editor.book->attached && d.editor.book->attachmentUnlockAt==deadline);
    d.enable(false);d.advance();assert(!d.enabled && d.editor.armed());
    d.enable(true);assert(d.enabled);
    assert(guest.stage==2 && guest.mapName=="VALLEY" && guest.complete() && guest.balance(42)==1046845);
    // A sandbox map cannot be auto-completed. Only the explicit host
    // action advances it, with no artificial task total or forwarding.
    Desk free;assert(free.init(folder/"empty",42,"Player"));
    free.enable(true);assert(free.plan.add(rows[2],"") && free.plan.add(rows[0],""));
    assert(free.create() && free.enter("own/test",free.worldName(0),42));
    assert(!free.finish());
    Record empty;empty.kind=ContractStatus;empty.money=1;
    assert(free.editor.enqueue(empty));pump(free.editor);
    assert(free.next()==0 && free.finish());
    pump(free.editor);
    assert(free.next()==1 && !free.editor.book->eligible());
    assert(free.open(free.plan.number) && free.enter("game/flower",free.worldName(1),42));
    assert(!free.editor.book->signedOff && !free.editor.book->noGoals);
    assert(!free.finish());
    auto file=d.editor.path;
    std::fstream corrupt(file,std::ios::binary|std::ios::in|std::ios::out);
    corrupt.seekp(22);corrupt.put(char(12));corrupt.close();assert(!d.open(id));
    rows[1].saves.clear();std::swap(rows[0].saves[0],rows[0].saves[1]);
    puts("PASS contract storage, draft F2, stale save rejection, selected save reorder, both launch modes, two worlds, guest replay, restart, last-job isolation and corruption.");
}
static void uiTest(Path folder){
    Desk d;assert(d.init(folder,42,"Test"));
    I::CreateContext();auto& io=I::GetIO();io.IniFilename=nullptr;
    auto font=io.Fonts->AddFontDefault();io.Fonts->Build();
    Sheet sheet;
    Choice result;bool setup=false;
    auto frame=[&](){
        I::NewFrame();
        I::SetNextWindowPos({0,0});I::SetNextWindowSize(io.DisplaySize);
        I::Begin("start screen",nullptr,0x20bb);
        auto a=sheet.render(d,rows,font,font,font);
        I::End();
        setup|=sheet.configure;
        if(a.action)result=a;
        I::Render();assert(I::GetDrawData()->TotalVtxCount>180);
    };
    auto click=[&](float x,float y){
        auto p=sheet.point(x,y);
        io.AddMousePosEvent(p.x,p.y);frame();frame();
        io.AddMouseButtonEvent(0,true);frame();
        io.AddMouseButtonEvent(0,false);frame();frame();
    };
    for(V size:{V{1024,768},V{1280,720},V{1920,1080},V{3840,2160},V{3440,1440},V{2048,1152}}){
        io.DisplaySize=size;frame();frame();
        assert(sheet.origin.x>0 && sheet.point(Sheet::W,Sheet::H).x<size.x && sheet.point(0,Sheet::H).y<size.y*.76f);
        click(604,412);assert(d.plan.jobs.empty());
    }
    click(558,71);assert(!setup);
    click(42,115);assert(d.enabled);
    click(550,70);assert(!setup);
    click(314,155);assert(I::GetCurrentContext()->OpenPopupStack.empty());
    click(604,412);assert(d.plan.jobs.size()==1 && d.plan.jobs[0].save=="flower_02.save");
    click(604,450);assert(d.plan.jobs.size()==2);
    click(640,412);assert(d.plan.jobs.size()==1 && d.plan.jobs[0].title=="VALLEY");
    click(636,197);assert(d.plan.jobs.empty());
    click(314,411);assert(!I::GetCurrentContext()->OpenPopupStack.empty());
    auto popup=I::GetCurrentContext()->OpenPopupStack.back().Window;
    assert(popup && popup->Active);
    click((popup->Pos.x-sheet.origin.x)/sheet.s+16,(popup->Pos.y-sheet.origin.y)/sheet.s+10);
    assert(d.picks.at(rows[0].key).empty());
    click(604,412);assert(d.plan.jobs[0].save.empty());
    click(550,70);assert(!setup);
    click(240,800);assert(d.created);
    click(550,70);assert(setup);setup=false;
    click(240,800);assert(result.action==1);
    click(450,800);assert(result.action==3);
    click(42,115);d.advance();assert(!d.enabled && !d.editor.armed());
    auto number=d.plan.number;
    assert(d.open(number) && !d.enabled && !d.editor.armed());
    click(550,70);assert(!setup);
    result={};click(240,800);assert(!result.action);
    click(42,115);d.advance();assert(d.enabled && d.editor.armed());
    assert(d.open(number) && d.enabled && d.editor.armed());
    click(550,70);assert(setup);setup=false;
    // The contract was created with one new Flower Hill. It must
    // still be locked after reopening, including its save selector.
    click(640,411);click(310,411);
    assert(d.plan.jobs.size()==1 && I::GetCurrentContext()->OpenPopupStack.empty());
    click(314,487);assert(!I::GetCurrentContext()->OpenPopupStack.empty());
    popup=I::GetCurrentContext()->OpenPopupStack.back().Window;
    click((popup->Pos.x-sheet.origin.x)/sheet.s+18,(popup->Pos.y-sheet.origin.y)/sheet.s+11);
    assert(d.picks.at(rows[2].key).empty());
    click(604,488);assert(d.plan.jobs.size()==2 && d.plan.jobs[1].save.empty());
    assert(d.open(number) && d.removable(1) && !d.removable(0));
    click(640,231);assert(d.plan.jobs.size()==1);
    click(604,488);assert(d.plan.jobs.size()==2 && d.plan.jobs[1].save=="test.save");
    auto privateFile=d.worldName(1);
    assert(privateFile.ends_with("test.mm.save") && std::filesystem::is_regular_file(path8(privateFile)));
    click(640,487);assert(d.open(number) && d.plan.jobs.size()==1 && d.plan.originals()==1);
    assert(std::filesystem::is_regular_file(path8(privateFile)));
    puts("PASS saved clipboard locks original rows and pickers, new and copied map additions, both minus buttons.");
    auto newContract=[&](){
        const auto previous=d.plan.number;
        click(350,68);
        auto& popups=I::GetCurrentContext()->OpenPopupStack;
        assert(!popups.empty() && popups.back().Window);
        auto pos=popups.back().Window->Pos;
        click((pos.x-sheet.origin.x)/sheet.s+20,(pos.y-sheet.origin.y)/sheet.s+15);
        assert(popups.empty() && d.plan.number!=previous && !d.created && d.plan.jobs.empty() && d.picks.empty());
        assert(d.enabled==d.editor.armed() && d.enabled!=sheet.muted);
    };
    newContract();assert(d.enabled);
    click(550,70);assert(!setup);
    click(604,412);assert(d.plan.jobs.size()==1);
    click(240,800);assert(d.created && d.open(d.plan.number) && d.enabled && d.editor.armed());
    auto second=d.plan.number;
    click(127,115);d.advance();assert(!d.enabled && !d.editor.armed());
    newContract();assert(!d.enabled);
    click(604,412);assert(d.plan.jobs.empty());
    assert(d.open(second) && !d.enabled);
    puts("PASS New Contract preserves both switch states, clears the queue, and saves and reopens independently.");
    assert(d.open(number) && d.enabled && d.editor.armed());
    assert(d.fresh() && d.enabled);
    click(604,490);click(604,413);click(604,451);click(300,802);
    assert(d.created && d.plan.jobs.size()==3);
    d.cache[rows[2].key]={"test.save",Tasks::counts(2,2)};
    d.cache[rows[0].key]={rows[0].saves[0],Tasks::counts(0,8)};
    d.cache[rows[1].key]={"",Tasks::counts(0,0)};
    frame();assert(d.totalProgress().label()=="20%" && d.launchIndex()==1);
    assert(d.launchLabel(false)=="Solo FLOWER HILL" && d.launchLabel(true)=="Multiplayer FLOWER HILL");
    click(107,264);assert(d.launchIndex()==1); // Future incomplete job cannot be selected
    click(110,197);assert(d.launchIndex()==0 && d.launchLabel(false)=="Solo TEST");
    click(110,805);assert(result.action==8 && result.site==2 && result.save==SIZE_MAX);
    click(550,230);assert(d.launchIndex()==1);
    click(540,805);assert(result.action==2 && result.site==0);
    puts("PASS 100% test map and 0% Flower Hill, default to Flower Hill, select test, reject queued map, resume next.");
    for(V size:{V{1024,768},V{1280,720},V{1920,1080},V{3840,2160},V{3440,1440}}){
        io.DisplaySize=size;frame();frame();
        click(478,65);frame();
        auto& pop=I::GetCurrentContext()->OpenPopupStack;
        assert(!pop.empty() && pop.back().Window && sheet.roster.size()==1 && sheet.roster[0].host);
        auto win=pop.back().Window;
        assert(win->Pos.x>0 && win->Pos.y>0 && win->Pos.x+win->Size.x<size.x && win->Pos.y+win->Size.y<size.y);
        auto scale=win->Size.x/1040;
        auto& crew=sheet.roster.front();
        for(int j=0;j<150;++j)crew.vehicles.push_back("Loader model "+std::to_string(j));
        crew.missing.push_back("old_mod_123");
        frame();frame();
        // Hover in the first vehicle cell with no button events.
        io.AddMousePosEvent(win->Pos.x+320*scale,win->Pos.y+120*scale);
        frame();frame();
        assert(sheet.hoverRow==0 && sheet.firstVehicle==0 && sheet.hoverFrame==I::GetFrameCount());
        io.AddMouseWheelEvent(0,-1);frame();frame();
        assert(sheet.firstVehicle>0 && sheet.hoverFrame==I::GetFrameCount());
        io.AddMouseWheelEvent(0,-100);frame();frame();
        assert(sheet.firstVehicle>100 && sheet.firstVehicle<151);
        io.AddMousePosEvent(win->Pos.x+750*scale,win->Pos.y+120*scale);
        frame();frame();assert(sheet.hoverFrame<I::GetFrameCount());
        io.AddMousePosEvent(win->Pos.x+320*scale,win->Pos.y+120*scale);
        frame();frame();assert(!sheet.firstVehicle && sheet.hoverFrame==I::GetFrameCount());
        click((win->Pos.x+win->Size.x-34*scale-sheet.origin.x)/sheet.s,(win->Pos.y+29*scale-sheet.origin.y)/sheet.s);
        assert(pop.empty() && d.launchIndex()==1);
    }
    I::NewFrame();
    for(auto text:{Sheet::deleteWarning,Sheet::deleteKept}){
        for(int width=135;width<=930;++width){
            auto lines=money::ui::View::wrapWords(text,float(width));
            assert(I::CalcTextSize(lines.c_str()).x<=width);
            std::replace(lines.begin(),lines.end(),'\n',' ');
            assert(lines==text);
        }
    }
    I::Render();
    puts("PASS Delete Contract warning fits at 796 widths, breaks only on spaces.");
    auto deletePrompt=[&](){
        click(324,155);frame();frame();
        auto& pop=I::GetCurrentContext()->OpenPopupStack;
        assert(!pop.empty() && pop.back().Window && sheet.deleteNumber==d.plan.number);
        auto win=pop.back().Window;
        assert(win->Pos.x>0 && win->Pos.y>0 && win->Pos.x+win->Size.x<io.DisplaySize.x &&
               win->Pos.y+win->Size.y<io.DisplaySize.y && win->Size.y>100*sheet.s);
        assert(win->ScrollMax.x<1 && win->ScrollMax.y<1);
        return win;
    };
    auto respond=[&](ImGuiWindow* win,bool confirm){
        auto scale=win->Size.x/550;
        float x=win->Pos.x+win->Size.x*(confirm?.75f:.25f);
        click((x-sheet.origin.x)/sheet.s,(win->Pos.y+win->Size.y-33*scale-sheet.origin.y)/sheet.s);
        assert(I::GetCurrentContext()->OpenPopupStack.empty());
    };
    const auto targetNumber=d.plan.number;
    const auto ledger=d.editor.path,copy=path8(d.worldName(0));
    auto intact=[&](){assert(d.created && d.plan.number==targetNumber &&
        std::filesystem::is_regular_file(ledger) && std::filesystem::is_regular_file(copy));};
    for(V size:{V{1024,768},V{1280,720},V{1920,1080},V{3840,2160},V{3440,1440}}){
        io.DisplaySize=size;frame();frame();
        auto w=deletePrompt();intact();respond(w,false);intact();
    }
    deletePrompt();
    io.AddKeyEvent(ImGuiKey_Escape,true);frame();io.AddKeyEvent(ImGuiKey_Escape,false);frame();
    assert(I::GetCurrentContext()->OpenPopupStack.empty());intact();
    deletePrompt();assert(d.open(number));frame();frame();
    assert(I::GetCurrentContext()->OpenPopupStack.empty());
    assert(d.open(targetNumber));intact();
    click(127,115);d.advance();assert(!d.enabled);
    click(478,65);frame();
    assert(!I::GetCurrentContext()->OpenPopupStack.empty() && sheet.roster.size()==1);
    I::ClosePopupToLevel(0,false);
    puts("PASS Operators open while disabled, fit and close at five resolutions without changing map choice.");
    click(324,155);assert(I::GetCurrentContext()->OpenPopupStack.empty());intact();
    click(127,115);d.advance();assert(d.enabled && !d.busy());
    respond(deletePrompt(),true);
    assert(!d.created && d.enabled && d.plan.number!=targetNumber && d.plan.jobs.empty());
    setup=false;click(550,70);assert(!setup);
    puts("PASS Configure unavailable on new, populated, disabled and post-delete drafts. Enabled on save and reopen.");
    assert(!std::filesystem::exists(ledger) && !std::filesystem::exists(copy));
    assert(!d.open(targetNumber) && d.open(number));
    puts("PASS delete prompt, disabled and draft states, Cancel, Escape, changed selection, confirmation and new draft.");
    assert(d.fresh());d.enable(true);
    rows[0].hasJobs=false;
    frame();frame();
    click(604,412);assert(d.plan.jobs.size()==1 && d.plan.jobs[0].key==rows[1].key);
    click(240,800);assert(d.created);result={};click(245,802);
    assert(result.action==1 && result.site==1);
    rows[0].hasJobs=true;
    puts("PASS hidden jobless site keeps the next selectable site's original launch index.");
    I::DestroyContext();
    puts("PASS clipboard geometry on six resolutions, disabled controls, Configure, save picker, +/- in both sections, Create, launch and Enable clicks persisted on reopen.");
}
// Model the menu report with the same resolution, UI scale and save counts.
// Let ImGui allocate its textures dynamically, as in the native renderer.
static void stableMenu(Path folder){
    Desk d;assert(d.init(folder,42,"Test"));
    auto sites=rows;
    sites[0].saves={"flower_hill.save"};
    sites[2].saves.clear();
    for(int n=108;n>=1;--n)sites[2].saves.push_back("player-test."+std::to_string(n)+".save");
    auto g=I::CreateContext();auto& io=I::GetIO();io.IniFilename=nullptr;
    io.DisplaySize={2560,1440};io.DeltaTime=1.f/240;I::GetStyle().FontScaleMain=1.25f;
    io.BackendFlags|=ImGuiBackendFlags_RendererHasTextures;
    auto body=io.Fonts->AddFontDefaultVector();
    auto bold=io.Fonts->AddFontDefaultVector();
    auto mono=io.Fonts->AddFontDefaultVector();
    Sheet sheet;
    auto frame=[&](bool steady=false){
        I::NewFrame();
        I::SetNextWindowPos({0,0});I::SetNextWindowSize(io.DisplaySize);
        I::Begin("start screen",nullptr,0x20bb);
        auto w=I::GetCurrentWindow();
        auto draw=w->DrawList;
        I::PushFont(bold,20);I::TextUnformatted("SITE REGISTER");I::PopFont();
        I::SetCursorScreenPos({1926,180});
        I::BeginChild("register",{512,810},ImGuiChildFlags_NavFlattened,0x88);
        I::PushFont(mono,14);I::Selectable("Flower Hill");I::PopFont();I::EndChild();
        int windows=g->Windows.Size,bakes=io.Fonts->Builder->BakedPool.Size;
        auto cursor=I::GetCursorScreenPos();
        auto clip=w->ClipRect;auto last=g->LastItemData.ID;auto nav=g->NavWindow;
        int start=draw->VtxBuffer.Size;
        auto bodyFlags=body->Flags,heavyFlags=bold->Flags,typeFlags=mono->Flags;
        if(g->FrameCount%2)I::PushClipRect({1926,180},{2438,990},true);
        auto result=sheet.render(d,sites,body,bold,mono);
        if(g->FrameCount%2)I::PopClipRect();
        assert(!result.action && I::GetCurrentWindow()==w && g->LastItemData.ID==last);
        assert(w->DC.CursorPos.x==cursor.x && w->DC.CursorPos.y==cursor.y);
        assert(w->ClipRect.Min.x==clip.Min.x && w->ClipRect.Max.y==clip.Max.y);
        assert(body->Flags==bodyFlags && bold->Flags==heavyFlags && mono->Flags==typeFlags);
        if(steady){
            assert(g->Windows.Size==windows && g->NavWindow==nav);
            assert(io.Fonts->Builder->BakedPool.Size==bakes);
        }
        assert(draw->VtxBuffer.Size==start);
        assert(w->DC.ChildWindows.Size==2);
        auto child=w->DC.ChildWindows.back();
        assert(child->ParentWindow==w && (child->ChildFlags&ImGuiChildFlags_NavFlattened));
        draw=child->DrawList;
        int count=draw->VtxBuffer.Size;
        assert(count>1000);
        auto hash=ImHashData(draw->VtxBuffer.Data,count*sizeof(ImDrawVert));
        I::End();I::Render();
        bool attached=false;
        for(auto l:I::GetDrawData()->CmdLists)if(l==draw)attached=true;
        assert(attached);
        for(auto t:*I::GetDrawData()->Textures){
            if(t->Status==ImTextureStatus_WantDestroy){
                t->SetTexID(ImTextureID_Invalid);t->SetStatus(ImTextureStatus_Destroyed);
            }else if(t->Status!=ImTextureStatus_OK){
                t->SetTexID(t->UniqueID+1);t->SetStatus(ImTextureStatus_OK);
            }
        }
        return hash;
    };
    auto click=[&](V p){
        io.AddMousePosEvent(p.x,p.y);frame();frame();
        io.AddMouseButtonEvent(0,true);frame();
        io.AddMouseButtonEvent(0,false);frame();frame();frame();
    };
    auto stable=[&]{
        frame();auto hash=frame(true);
        for(int i=0;i<1500;++i)assert(frame(true)==hash);
    };
    stable();click(sheet.point(45,114));assert(d.enabled);
    io.AddMousePosEvent(50,50);frame();stable();
    click(sheet.point(324,488));assert(!g->OpenPopupStack.empty());
    auto popup=g->OpenPopupStack.back().Window;
    assert(popup && popup->Active && popup->ScrollMax.y>0);
    io.AddMousePosEvent(popup->Pos.x+20,popup->Pos.y+90);frame();frame();
    io.AddMouseWheelEvent(0,-100);frame();frame();frame();
    assert(std::abs(popup->Scroll.y-popup->ScrollMax.y)<2.f && sheet.siteScroll==0);
    click({popup->Pos.x+40,popup->Pos.y+popup->Size.y-13});
    assert(d.picks.at(sites[2].key)==sites[2].saves.back());
    assert(Sheet::pickLabel(sites[2],d.picks.at(sites[2].key),true)==sites[2].title);
    assert(Sheet::saveName("saves/player-test.103")=="player-test.103.save");
    assert(Sheet::saveName("saves/player-test.103.save")=="player-test.103.save");
    assert(g->OpenPopupStack.empty());
    for(int i=0;i<7;++i)assert(d.plan.add(sites[i],""));
    for(int i=0;i<12;++i)sites.push_back({"more"+std::to_string(i),"More",{}});
    auto scroll=[&](V p,float amount){
        io.AddMousePosEvent(p.x,p.y);frame();frame();io.AddMouseWheelEvent(0,amount);frame();frame();
    };
    scroll(sheet.point(250,255),-1);assert(sheet.queueScroll>0 && sheet.siteScroll==0);
    auto offset=sheet.queueScroll;
    scroll(sheet.point(100,523),-2);assert(sheet.queueScroll==offset && sheet.siteScroll>0);
    click(sheet.point(604,710));assert(d.plan.jobs.size()==8);
    I::DestroyContext();
    puts("PASS 3000 stable frames at 2560x1440 / 125%, one stable child, no extra font sizes, native cursor/focus, 108-save picker and independent scrolling.");
}
static void tasksTest(Path folder){
    Desk d;assert(d.init(folder,42,"Morgan"));
    auto site=folder/"jobs.toml";
    std::ofstream(site)<<R"toml(
        # [[mission.task]]
        recipe = [
         { tool = "site_set", name = "task_add" },
         { tool = "task_add", type = "fill", mission = 1 },
         { tool = "task_add", type = "level", disabled = true },
         { tool = "task_add", type = "fill", mission = 1 },
         { tool = "task_delete", mission = 1, pos = 1 }
        ]
        [mission]
        brief = """
        [[mission.task]]
        """
        [[mission.task]]
        type = "level"
        [[mission.task]]
        type = "placed"
    )toml";
    assert(SiteTasks::read(site).total==2);
    std::ofstream(folder/"jobs.edits.toml")<<"edit = [{ tool = \"task_add\", mission = 1 }]\n";
    assert(SiteTasks::read(site).total==3);
    assert(!SiteTasks::read(folder/"missing.toml").known);
    d.enable(true);assert(d.plan.add(rows[0],rows[0].saves[0]) && d.plan.add(rows[1],""));
    d.probe=[](const string& key,const string& file){
        if(key=="valley")return Tasks::counts(0,8);
        return Tasks::counts(file.find("flower_01")!=string::npos?2:1,2);
    };
    d.inspectNext(rows);assert(!d.totalProgress().known);
    d.inspectNext(rows);assert(d.totalProgress().label()=="10%");
    assert(d.choose(rows[0],"flower_01.save") && !d.totalProgress().known);
    d.inspectNext(rows);
    assert(d.progress(0).label()=="100%" && d.progress(1).label()=="0%" && d.totalProgress().label()=="20%");
    sourceWorlds(folder);
    assert(d.create());d.inspectNext(rows);d.inspectNext(rows);
    assert(d.next()==1 && d.launchIndex()==1 && d.launchLabel(false)=="Solo VALLEY");
    assert(d.select(0) && d.launchLabel(true)=="Multiplayer FLOWER HILL");
    assert(d.enter(rows[0].key,d.worldName(0),42));
    auto id=d.plan.number;
    Record r;r.kind=Objectives;r.money=Book::progress(2,2);
    assert(d.editor.enqueue(r));pump(d.editor);
    assert(d.open(id) && d.launchIndex()==1 && d.enter("valley",d.worldName(1),42));
    r.money=Book::progress(3,8);
    assert(d.editor.enqueue(r));pump(d.editor);
    assert(d.open(id) && d.totalProgress().label()=="50%" && d.progress(1).label()=="37.5%");
    d.enable(false);pump(d.editor);assert(d.open(id) && d.totalProgress().label()=="50%");
    assert(Tasks::counts(0,0).label()=="N/A" && Tasks::counts(1,3).label()=="33.33%");
    auto bad=Job::launch(d.editor.path,{}, {},SIZE_MAX,42,{},d.editor.headerBytes,id+1);
    assert(!bad->good);
    puts("PASS task totals across unequal maps, existing saves, edits, disabled rows, switch, reload, no tasks, wrong contract ID.");
}
static void previousContract(Path dir){
    sourceWorlds(dir);
    Desk d;assert(d.init(dir,42,"Morgan"));d.enable(true);
    d.plan.isolated=false;assert(d.plan.add(rows[2],"test.save"));
    const auto n=d.plan.number;
    auto header=d.plan.encode();
    Book b=*d.editor.book;
    Record info;info.kind=MapInfo;info.user=42;put(info.key,"TEST");assert(contract::apply(b,info));
    Record active;active.kind=ContractMap;active.money=1;
    put(active.key,"TEST");put(active.name,stamp("test.save"));assert(contract::apply(b,active));
    {
        std::ofstream log(d.plan.file(dir),std::ios::binary);
        log<<header;for(auto& r:b.journal)log.write((char*)&r,sizeof r);
    }
    assert(d.open(n) && !d.plan.isolated && d.ownerOf(rows[2].key,"test.save")==n);
    string dest;assert(d.prepareLaunch(rows,dest) && dest.ends_with("test.mm.save"));
    assert(!d.ownerOf(rows[2].key,"test.save") && d.ownerOf(rows[2].key,dest)==n);
    assert(d.enter(rows[2].key,dest,42));
    std::ofstream(path8(dest))<<"newdata";
    assert(d.open(n) && d.prepareLaunch(rows,dest));
    string bytes;std::ifstream(path8(dest))>>bytes;assert(bytes=="newdata");
    std::ifstream(d.sourceFile("test.save"))>>bytes;assert(bytes=="DIGSAVEG");
    assert(d.addSite(rows[0],"flower_01.save") && d.open(n) && !d.plan.isolated);
    assert(!d.removable(0) && d.removable(1) && d.plan.privateSave(1));
    assert(d.removeSite(1) && d.open(n) && !d.removable(0));
    puts("PASS previous format keeps its journal, copies the old save once and frees the original.");
}
static void replayTest(Path dir){
    sourceWorlds(dir);
    Desk d;assert(d.init(dir,42,"Morgan"));d.enable(true);
    auto a=rows[2],b=rows[0],c=rows[1];
    assert(d.plan.add(a,"test.save") && d.plan.add(b,"flower_01.save") && d.plan.add(c,""));
    auto orig=d.sourceFile("test.save");
    assert(d.choose(a,"test.save") && !std::filesystem::exists(dir/d.plan.base()));
    std::filesystem::remove(d.sourceFile("flower_01.save"));
    assert(!d.create() && !d.created && !std::filesystem::exists(dir/d.plan.base()) && !std::filesystem::exists(d.plan.file(dir)));
    assert(std::filesystem::is_regular_file(orig));
    sourceWorlds(dir);assert(d.create());
    auto number=d.plan.number;
    auto first=d.worldName(0),second=d.worldName(1);
    assert(first.ends_with("test.mm.save") && second.ends_with("flower_01.mm.save"));
    std::filesystem::rename(orig,dir/"original.moved");
    d.cache[a.key]={"test.save",Tasks::counts(2,2)};
    d.cache[b.key]={"flower_01.save",Tasks::counts(0,8)};
    assert(d.next()==1 && !d.select(2));
    string dest;assert(d.prepareLaunch(rows,dest) && dest==second);
    assert(d.enter(b.key,dest,42) && d.editor.book->stage==2);
    assert(d.editor.book->maps[0].complete() && d.editor.book->maps[0].stamp==stamp(first));
    auto write=[&](Kind k,Cash money,Id id,string key="",Id req=0,string name=""){
        Record r;r.kind=k;r.money=money;r.user=id;r.request=req;put(r.key,key);put(r.name,name);
        if(k==Reserve){
            d.editor.online[1]=id;
            assert(d.editor.enqueue(r,1));
            for(int i=0;i<100 && (d.editor.io || !d.editor.todo.empty());++i)
                d.editor.advance([](int slot,const Record& r){return slot==1 && r.request==2;});
            assert(!d.editor.failure && d.editor.book->journal.back().kind==(req==2?Delivered:Cancel));
        }else {assert(d.editor.enqueue(r));pump(d.editor);}
    };
    write(Objectives,Book::progress(3,8),0);
    write(Spawned,0,42,"dozer");
    write(Earn,34567,42);write(Join,openingFunds,77,"opening",0,"Casey");
    write(Earn,600,77);write(Reserve,120,77,"soil",1);
    assert(!d.editor.startingFundsLocked(42) && !d.editor.startingFundsLocked(77));
    write(Reserve,300,77,"soil",2);
    assert(!d.editor.startingFundsLocked(42) && d.editor.startingFundsLocked(77) && !d.editor.edit(Start,9000,77));
    assert(d.open(number) && d.next()==1 && d.progress(1).done==3 && d.select(0));
    assert(d.prepareLaunch(rows,dest) && dest==first);
    assert(d.enter(a.key,dest,42) && d.editor.book->stage==1);
    assert(!d.editor.startingFundsLocked(77));
    assert(!d.editor.book->people.at(42).spawned && d.editor.book->balance(42)==openingFunds+34567);
    write(Earn,111,42);write(Objectives,Book::progress(2,2),0);
    assert(d.open(number) && d.launchIndex()==1 && d.progress(1).label()=="37.5%");
    assert(d.enter(b.key,second,42) && d.editor.book->done()==3 && d.editor.book->people.at(42).spawned);
    assert(!d.editor.startingFundsLocked(42) && d.editor.startingFundsLocked(77));
    assert(d.editor.book->balance(42)==openingFunds+34678 && d.editor.book->balance(77)==openingFunds+300);
    Book peer;for(auto& r:d.editor.book->journal)assert(peer.apply(r));
    assert(peer.people.at(77).purchased && !peer.people.at(42).purchased);
    assert(peer.stage==2 && peer.people.at(42).spawned && peer.maps[0].complete() && peer.done()==3);
    d.editor.items["truck"]={"truck","Hauler",9000,Category::Vehicles};
    d.editor.items["bucket"]={"bucket","Bucket",2000,Category::Attachments};
    d.editor.items["loader"]={"loader","Loader",4100,Category::Vehicles};
    auto buy=[&](Id id,Id req,const string& key,Cash price){
        Record r;r.kind=Buy;r.user=id;r.request=req;r.money=price;put(r.key,key);
        int slot=id==42?0:1;d.editor.online[slot]=id;
        assert(d.editor.enqueue(r,slot));pump(d.editor);
        assert(d.editor.book->owns(id,key));
    };
    buy(42,12,"bucket",2000);assert(d.editor.startingFundsLocked(42) && !d.editor.edit(Start,9000,42));
    buy(42,11,"truck",9000);assert(d.editor.startingFundsLocked(42) && d.editor.startingFundsLocked(77));
    buy(77,13,"loader",4100);assert(d.editor.startingFundsLocked(77));
    d.editor.online[1]=0;
    assert(d.editor.book->unlockInfo.size()==3);
    d.enable(false);pump(d.editor);
    d=Desk{};assert(d.init(dir,42,"Morgan") && d.created && !d.enabled && d.plan.number==number);
    assert(!d.editor.online[1] && d.editor.items.empty());
    assert(d.editor.startingFundsLocked(42) && d.editor.startingFundsLocked(77));
    for(auto& r:d.editor.book->journal)if(r.serial>peer.journal.size())assert(peer.apply(r));
    assert(peer.owns(77,"loader") && peer.unlockInfo.at("loader").title=="Loader");
    Sheet sheet;sheet.collect(d);
    assert(sheet.roster.size()==2);
    auto& host=sheet.roster.front();auto& guest=sheet.roster.back();
    assert(host.name=="Morgan" && host.host && host.vehicles==vector<string>{"Hauler"} && host.accrued==34678 && host.spent==11000);
    assert(guest.name=="Casey" && !guest.host && guest.vehicles==vector<string>{"Loader"} && guest.accrued==600 && guest.spent==4400);
    assert(guest.balance==openingFunds+600-4400 && guest.missing.empty());
    d.editor.items["loader"]={"loader","Unrelated name",0,Category::Attachments};
    sheet.collect(d);assert(sheet.roster.at(1).vehicles==vector<string>{"Loader"});
    assert(d.fresh());sheet.collect(d);assert(sheet.roster.empty());
    puts("PASS historical operators after a cold restart with Money Matters off, no guest and no installed catalog.");
    puts("PASS copy on create, rollback, moved original, auto-skip and replay, per-map locks, guest replay, Operators totals and unlocks.");
}
static void editContract(Path folder){
    sourceWorlds(folder);
    Desk d;assert(d.init(folder,42,"Morgan"));d.enable(true);
    assert(d.addSite(rows[0],"flower_01.save") && d.addSite(rows[1],"") && d.create());
    unsigned n=d.plan.number;
    // Pre-existing v0.2.13 contracts have no extension header.
    assert(d.open(n) && d.plan.originals()==2);
    assert(!d.removeSite(0) && !d.removeSite(1) && !d.choose(rows[0],"flower_02.save"));
    assert(!d.addSite(rows[1],""));
    auto before=d.plan.encode();
    auto original=d.sourceFile("test.save");
    std::filesystem::remove(original);
    assert(!d.addSite(rows[2],"test.save") && d.open(n) && d.plan.encode()==before);
    sourceWorlds(folder);
    assert(d.choose(rows[2],"test.save") && !std::filesystem::exists(folder/d.plan.base()/"3"));
    // Refuse to clobber a newer journal from another menu instance.
    Desk stale;assert(stale.init(folder,42,"Morgan") && stale.plan.number==n);
    assert(d.editor.edit(FundingMultiplier,31));
    assert(!d.addSite(rows[3],""));pump(d.editor);
    assert(!stale.addSite(rows[3],"") && !std::filesystem::exists(folder/d.plan.base()/"3"));
    assert(d.addSite(rows[2],"test.save") && d.addSite(rows[3],"") && d.addSite(rows[4],""));
    auto copy=d.worldName(2),fourth=d.worldName(3),fifth=d.worldName(4);
    assert(copy.ends_with("test.mm.save") && !std::filesystem::equivalent(original,path8(copy)));
    assert(d.open(n) && d.plan.originals()==2 && d.plan.jobs.size()==5);
    assert(!d.removable(0) && !d.removable(1) && d.removable(2) && d.removable(4));
    assert(!d.choose(rows[2],"") && d.editor.book->fundingTenths==31);
    auto record=[&](Kind kind,Cash money,Id player=0){
        Record r;r.kind=kind;r.money=money;r.user=player;
        if(kind==Spawned)put(r.key,"hauler");
        assert(d.editor.enqueue(r));pump(d.editor);
    };
    auto play=[&](size_t i,unsigned done,unsigned total){
        string file;
        assert(d.launchIndex()==i && d.prepareLaunch(rows,file));
        assert(d.enter(d.plan.jobs[i].key,file,42));
        std::ofstream(path8(file))<<"played-"<<i;
        record(Objectives,Book::progress(done,total));
    };
    play(0,2,2);play(1,4,4);
    // This imported file is complete but has not been played here.
    d.cache[rows[2].key]={"test.save",Tasks::counts(1,1)};
    assert(d.select(2) && d.removable(2));
    string candidate;assert(d.prepareLaunch(rows,candidate) && candidate==copy);
    assert(!d.enter(rows[2].key,"wrong.save",42) && d.removable(2));
    assert(d.select(3));play(3,3,8);
    assert(d.editor.book->linked(2) && !d.editor.book->played(2) && d.removable(2));
    assert(!d.removable(3) && !d.removeSite(3));
    record(Earn,12345,42);record(Spawned,0,42);
    d.cache[rows[4].key]={"",Tasks::counts(0,6)};
    assert(d.select(3) && d.removeSite(2));
    assert(d.launchIndex()==2 && d.worldName(2)==fourth && d.worldName(3)==fifth);
    assert(d.totalProgress().done==9 && d.totalProgress().total==20);
    assert(d.editor.book->stage==3 && d.editor.book->done()==3 && d.editor.book->people.at(42).spawned);
    assert(d.open(n) && d.worldName(2)==fourth && d.progress(2).label()=="37.5%");
    assert(d.enter(rows[3].key,fourth,42) && d.editor.book->stage==3);
    assert(d.editor.book->fundingTenths==31 && d.editor.book->balance(42)==openingFunds+12345);
    assert(!d.removeSite(2) && d.removable(3));
    assert(std::filesystem::is_regular_file(path8(fourth)) && std::filesystem::is_regular_file(path8(copy)));
    string bytes;std::ifstream(original)>>bytes;assert(bytes=="DIGSAVEG");
    record(Objectives,Book::progress(8,8));
    assert(d.worldName(3)==fifth);play(3,5,5);assert(d.finished());
    assert(!d.removeSite(2) && !d.removeSite(3));
    assert(d.addSite(rows[2],"test.save") && !d.finished() && d.launchIndex()==4);
    auto newCopy=d.worldName(4);assert(newCopy!=copy);
    std::ifstream(path8(newCopy))>>bytes;assert(bytes=="DIGSAVEG");
    assert(d.select(2) && !d.removeSite(2) && d.removeSite(4));
    assert(d.open(n) && d.finished() && d.plan.originals()==2 && d.plan.jobs.size()==4);
    assert(!d.removeSite(0) && !d.removeSite(1) && d.editor.book->people.at(42).accrued==12345);
    assert(d.addSite(rows[2],"test.save") && d.open(n) && d.launchIndex()==4);
    candidate=d.worldName(4);
    assert(d.removable(4) && d.enter(rows[2].key,candidate,42));
    // Entry alone locks this map, even before a single task is recorded.
    assert(!d.removable(4) && !d.removeSite(4) && d.open(n) && !d.removeSite(4));
    record(Objectives,Book::progress(0,2));
    assert(d.open(n) && d.progress(4).done==0 && !d.removeSite(4));
    assert(d.select(2) && d.enter(rows[3].key,fourth,42));
    assert(d.open(n) && d.launchIndex()==4 && !d.removeSite(2) && !d.removeSite(4));
    Book guest;for(auto& r:d.editor.book->journal)assert(guest.apply(r));
    assert(guest.maps.size()==5 && guest.nextOpen()==4 && guest.people.at(42).accrued==12345);
    for(size_t i=0;i<5;++i)assert(guest.played(i));
    assert(d.addSite(rows[5],"") && d.open(n) && d.removable(5) && d.removeSite(5));
    assert(d.open(n) && !d.removeSite(4));
    puts("PASS lock on entry at zero tasks, partial, completed, switched, shifted and reopened maps, skipped imports remain removable.");
}
static void deleteTest(Path folder){
    namespace fs=std::filesystem;
    sourceWorlds(folder);
    Desk d;assert(d.init(folder,42,"Morgan"));d.enable(true);
    assert(d.addSite(rows[2],"test.save") && d.create());
    auto other=d.plan.number;
    auto otherFile=d.editor.path,otherSave=path8(d.worldName(0));
    assert(d.fresh() && d.addSite(rows[2],"test.save") && d.create());
    auto n=d.plan.number;
    auto root=folder/d.plan.base(),log=d.editor.path,privateSave=path8(d.worldName(0));
    auto original=d.sourceFile("test.save");
    assert(d.addSite(rows[0],"flower_01.save"));
    auto archived=path8(d.worldName(1));assert(d.removeSite(1));
    assert(d.addSite(rows[1],""));
    auto fresh=path8(d.worldName(1));std::ofstream(fresh)<<"new";
    auto unrelated=privateSave.parent_path()/"notes.txt";
    std::ofstream(unrelated)<<"preserve";
    assert(!d.deleteContract(other));
    Desk stale;assert(stale.init(folder,42,"Morgan") && stale.open(n));
    assert(d.editor.edit(FundingMultiplier,21));
    assert(!d.deleteContract(n));pump(d.editor);assert(!stale.deleteContract(n));
    auto external=folder/"outside";
    fs::create_directory(external);std::ofstream(external/"unrelated.mm.save")<<"keep";
    fs::create_directory_symlink(external,root/"99");
    assert(!d.deleteContract(n));fs::remove(root/"99");
    fs::create_symlink(otherSave,root/"1"/"link.mm.save");
    assert(!d.deleteContract(n));fs::remove(root/"1"/"link.mm.save");
    assert(fs::exists(log) && fs::exists(archived) && fs::exists(privateSave) && fs::exists(fresh));
    assert(d.deleteContract(n) && !d.created && d.enabled && d.plan.number!=n);
    for(auto& path:{log,privateSave,archived,fresh})assert(!fs::exists(path));
    for(auto& path:{otherFile,otherSave,original,unrelated,external/"unrelated.mm.save"})assert(fs::is_regular_file(path));
    assert(!d.open(n) && d.open(other) && d.numbers.size()==1);
    assert(d.deleteContract(other) && d.numbers.empty());
    Desk restart;assert(restart.init(folder,42,"Morgan") && restart.numbers.empty());
    std::string bytes;std::ifstream(original)>>bytes;assert(bytes=="DIGSAVEG");
    puts("PASS delete isolated to confirmed contract, including removed jobs, shared source untouched, stale writes, links and unrelated files.");
}
static void forwardingTest(const Path& folder){
    Desk d;assert(d.init(folder,42,"Morgan"));d.enable(true);
    for(size_t i=0;i<3;++i)assert(d.plan.add(rows[i],""));
    assert(d.create());
    auto id=d.plan.number;
    auto& g=d.editor;
    // Old numbered contracts have no contract forwarding records.
    assert(d.open(id) && !g.liveObjectives && g.activeForwarding());
    assert(!g.edit(Forward,2) && !g.edit(Forward,0,42) && !g.edit(Forward,0,0,"spoof"));
    Record bad;bad.kind=Forward;put(bad.key,contractForwardTag);
    assert(!g.enqueue(bad,1));
    assert(g.edit(Forward,0) && !g.edit(Forward,0));pump(g);
    assert(d.open(id) && !g.activeForwarding());
    assert(d.fresh() && g.activeForwarding() && d.open(id) && !g.activeForwarding());
    assert(g.edit(Forward,1));pump(g);
    assert(d.open(id) && g.activeForwarding());
    auto enter=[&](size_t index){
        assert(d.select(index) && d.enter(rows[index].key,d.worldName(index),42));
    };
    auto post=[&](Kind kind,Id user,Cash value){
        Record r;r.kind=kind;r.user=user;r.money=value;assert(g.enqueue(r));pump(g);
    };
    enter(0);
    g.identify(77,"Casey");pump(g);
    assert(g.edit(Start,120000,42) && g.edit(Start,67000,77));pump(g);
    g.items["truck"]={"truck","Hauler",9000,Category::Vehicles};
    Record buy;buy.kind=Buy;buy.request=11;buy.money=9000;buy.user=42;put(buy.key,"truck");
    assert(g.enqueue(buy));pump(g);assert(g.book->owns(42,"truck"));
    assert(g.startingFundsLocked(42) && !g.startingFundsLocked(77));
    g.items["bucket"]={"bucket","Bucket",2000,Category::Attachments};
    g.items["trailer"]={"trailer","Trailer",3000,Category::Trailers};
    const Catalog catalog=g.items;
    g.online[1]=77;
    for(auto key:{"bucket","trailer"}){
        Record part;part.kind=Buy;part.user=77;part.request=12+g.book->history.size();
        part.money=catalog.at(key).base;put(part.key,key);
        assert(g.enqueue(part,1));pump(g);assert(g.book->owns(77,key));
    }
    g.online[1]=0;
    post(Earn,42,31000);post(Earn,77,44000);
    post(Objectives,0,Book::progress(2,2));
    assert(d.open(id));enter(1);
    assert(!g.startingFundsLocked(42) && g.book->owns(42,"truck"));
    assert(g.activeForwarding() && g.book->balance(42)==142000 && g.book->balance(77)==106000);
    assert(g.book->owns(77,"bucket") && g.book->owns(77,"trailer"));
    // Changing the setting must not edit today's balance or remove a purchase.
    assert(g.edit(Forward,0));pump(g);
    post(Objectives,0,0);assert(!g.activeForwarding());
    post(Objectives,0,Book::progress(5,5));
    assert(d.open(id) && !g.activeForwarding());
    assert(!d.enter(rows[2].key,"wrong.mm.save",42));
    assert(g.book->balance(42)==142000 && g.book->balance(77)==106000);
    assert(g.book->owns(42,"truck") && g.book->owns(77,"bucket") && g.book->owns(77,"trailer"));
    Book previous=*g.book;
    enter(2);
    assert(!g.activeForwarding() && g.book->balance(42)==120000 && g.book->balance(77)==67000);
    assert(!g.startingFundsLocked(42) && !g.startingFundsLocked(77));
    assert(!maySpawn(*g.book,catalog,42,"truck") && !maySpawn(*g.book,catalog,77,"bucket") &&
           !maySpawn(*g.book,catalog,77,"trailer"));
    assert(g.book->history.size()==3 && g.book->people.at(77).spent==5000);
    Sheet sheet;sheet.collect(d);
    assert(sheet.roster.size()==2 && sheet.roster[0].vehicles.empty() && sheet.roster[0].spent==9000);
    // A transition written by an older build must not lose its purchases on upgrade.
    auto older=g.book->journal.back();
    assert(older.kind==ContractMap && older.request==resetEquipmentOnEntry);
    older.request=0;older.seal(older.serial);
    assert(previous.replay(older) && previous.balance(42)==120000 && previous.owns(42,"truck"));
    post(Earn,42,123);enter(0);enter(2);
    assert(d.open(id) && !g.activeForwarding() && g.book->balance(42)==120123);
    Session guest;guest.begin(false,77,343,"Casey",1,{});
    g.online[1]=77;g.current=guest.current=5000;
    Message hello;assert(guest.forHost(hello));g.fromGuest(1,77,hello);
    auto sync=[&](){
        for(int i=0;i<50 && guest.book->journal.size()<g.book->journal.size();++i){
            Message state;assert(g.forGuest(1,state));guest.fromHost(state);
        }
        assert(guest.ready() && guest.book->journal.size()==g.book->journal.size());
    };
    sync();
    const auto& host=guest.book->people.at(42);
    assert(!guest.forwardEnabled() && !guest.edit(Forward,1) && guest.book->balance(77)==67000);
    assert(host.cash==120123 && host.owns.empty() && host.accrued==31123 && host.spent==9000);
    assert(guest.book->people.at(77).owns.empty() && guest.book->people.at(77).spent==5000);
    assert(order(*g.book,catalog,buy)==Denied); // Original receipt cannot be reused.
    g.items=catalog;buy.request=99;
    assert(g.enqueue(buy));pump(g);sync();
    assert(g.startingFundsLocked(42) && guest.book->owns(42,"truck") && guest.book->balance(42)==111123);
    assert(guest.book->history.size()==4 && guest.book->people.at(42).spent==18000);
    assert(!guest.book->owns(77,"trailer") && !guest.book->owns(77,"bucket"));
    enter(0);enter(2);
    assert(d.open(id) && !g.activeForwarding() && g.book->balance(42)==111123 && g.book->owns(42,"truck"));
    assert(g.startingFundsLocked(42));
    g.online[1]=77;g.current=guest.current+=5000;
    assert(guest.forHost(hello));g.fromGuest(1,77,hello);sync();
    assert(g.edit(Forward,1));pump(g);
    sync();assert(guest.activeForwarding() && guest.book->owns(42,"truck") && guest.book->people.at(77).owns.empty());
    assert(d.open(id) && g.activeForwarding() && g.book->balance(42)==111123);
    assert(!g.book->owns(77,"bucket") && !g.book->owns(77,"trailer"));
    puts("PASS contract cash and equipment reset, offline guest, retained receipts, repurchase, restarts and replay.");
}
int main(){
    auto folder=std::filesystem::temp_directory_path()/("mm_contracts_"+std::to_string(std::random_device{}()));
    auto profile=folder;
    folder/="DirtTownMoneyMatters";
    forwardingTest(folder/"forwarding");
    deleteTest(folder/"delete");editContract(folder/"edits");previousContract(folder/"prior");replayTest(folder/"replays");tasksTest(folder/"tasks");gameplay(folder/"play");uiTest(folder/"ui");stableMenu(folder/"stability");
    std::filesystem::remove_all(profile);
    return 0;
}
