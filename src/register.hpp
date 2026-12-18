#pragma once
// Called while "start screen" is still open. Both the Site Register
// and the clipboard contribute to the same menu result in this call.
namespace menu {
struct Binding {
    Call call{},savesCall{},logo{},ticket[2]{},arrow{},footer{};
    Call worldPath[2]{};
    U stringInit=0;
    U position=0,beginChild=0,endChild=0,rowHit=0;
    // Verify the routines shared by the register and its More Options
    // slip. Get every target from the installed game. A changed optional
    // helper leaves the equivalent local ImGui operation in place.
    void controls(const Image& im,Span reg){
        auto same=[&](U operand){return operand && operand+4+im.u32(operand)==context;};
        constexpr size_t cursor=offsetof(ImGuiWindow,DC)+offsetof(ImGuiWindowTempData,CursorPos);
        unsigned rows=0,begins=0,ends=0,positions=0;
        U row=0,begin=0,end=0,pos=0;
        auto match=[](U& first,unsigned& count,U target){
            if(!first)first=target;
            if(first==target)++count;else first=UINT32_MAX;
        };
        for(U at=reg.begin;at+5<=reg.end;++at){
            if(im.u8(at)!=0xe8)continue;
            U target=at+5+im.u32(at+1);
            if(!im.text.contains(target))continue;
            // SetCursorScreenPos is a leaf with no unwind entry.
            if(im.at(im.text,target,"488b05........488b11488b80........c680........01488990........c680........01c3") &&
               same(target+3) && im.u32(target+13)==offsetof(ImGuiContext,CurrentWindow) &&
               im.u32(target+27)==cursor){
                match(pos,positions,target);continue;
            }
            auto body=im.function(target);
            if(!body || body.begin!=target || body.end-body.begin>4096)continue;
            auto b=im.find(body,"488b05|........488bb0........488b86........c686........014889d7");
            if(same(b) && im.u32(b+7)==offsetof(ImGuiContext,CurrentWindow)){
                match(begin,begins,target);continue;
            }
            auto e=im.find(body,"488b35|........488b9e........8bbe........8b4310");
            if(same(e) && im.u32(e+7)==offsetof(ImGuiContext,CurrentWindow) &&
               im.u32(e+13)==offsetof(ImGuiContext,WithinEndChildID)){
                match(end,ends,target);continue;
            }
            // Packed dimensions in RDX, hover byte out in R8. Verify
            // the cursor read, ButtonBehavior call and two boolean outputs.
            auto r=im.find(body,"488b3d|........488b07488b98........31c0c683........01c4e1f96ec24c89c641c6000080bb........00");
            if(!r || im.ptr(r+4+im.u32(r))!=context ||
               im.u32(r+10)!=offsetof(ImGuiContext,CurrentWindow) ||
               im.u32(r+37)!=offsetof(ImGuiWindow,SkipItems))continue;
            auto c=im.find(body,"c5fa7e8b|........c5fa7ec04531c04889ca488b83........4889d9");
            auto behavior=im.find(body,"c7442420000000004c8d4c24..4c8d4424..4489f2488d4c24..|e8........884424..e8");
            if(c && im.u32(c)==cursor && im.u32(c+17)==cursor && behavior && im.target(behavior) &&
               im.find(body,"0fb64424..88060fb64424..4883c4"))match(row,rows,target);
        }
        if(begins>=2 && ends>=2 && begin!=UINT32_MAX && end!=UINT32_MAX){
            beginChild=begin;endChild=end;
        }
        if(positions>=2 && pos!=UINT32_MAX)position=pos;
        if(rows>=2 && row!=UINT32_MAX)rowHit=row;
    }
    U siteField=0,context=0,allocators=0;
    U keySize=0,rowSize=0,savesAt=0,saveSize=0;

    // Resolve the game's read-only memory decoder and its matching
    // destructor independently. Never guess offsets on an unknown layout.
    static constexpr U maxSaveObject=4096;
    U decodeSave=0,dropSave=0,saveObjectSize=0,ledgerOffset=0,ledgerStride=0;
    void taskReader(const Image& im,const Layout& game){
        decodeSave=dropSave=saveObjectSize=ledgerOffset=ledgerStride=0;
        const auto decoder=im.function(im.find(im.text,"4889cf4d89c54883fa1376..48b84449475341564547483901"));
        if(!decoder || !im.stringRef(decoder,"job ledger tasks"))return;
        // Match the size passed to zero-initialization, the final vector
        // and the task ledger independently. The object belongs to the
        // game's decoder. Only accept the confirmed tick-at-zero row ABI.
        auto sizeAt=im.find(decoder,"41b8|........31d2488d8c24........e8");
        auto reset=im.find(decoder,"498b8d|........c5f9efc0498b95........41c785........ffffffff41c785........0000000049c785........00000000c4c17a7f85........");
        auto fill=im.find(decoder,"498d8d|........e8........498b85........4d8b95........4939c20f84");
        auto step=im.find(decoder,"c5fa1140104883c0|..4939c2");
        if(!sizeAt || !reset || !fill || !step || reset>=fill || fill>=step ||
           !game.ledgerStride || game.ledgerStride!=im.u8(step) ||
           !im.find({fill,step},"448b1c114c898c24........4489184d39c1"))return;
        const U size=im.u32(sizeAt),off=im.u32(fill);
        if(size<96 || size>maxSaveObject || size%8 || off<sizeof(Str) || off%8 ||
           off>size-2*sizeof(Vec) || im.u32(fill+12)!=off || im.u32(fill+19)!=off+8 ||
           im.u32(reset)!=off || im.u32(reset+11)!=off+16 ||
           im.u32(reset+40)!=off+16 || im.u32(reset+53)!=off)return;
        // The generated destructor releases the same two vectors. Do not
        // call it if a different object also matches the shape.
        Unique matches;
        const Pattern head("41554154555756534883ec..4889cf488b89........4885c974..488b97........4829cae8........488b8f........");
        const Pattern release("488b8f........4885c974..488b97........4829cae8");
        for(U i=im.pdata.begin;i<im.pdata.end;i+=12){
            Span body{im.u32(i),im.u32(i+4)};
            U f=body.begin;
            if(!im.at(body,f,head) || im.u32(f+18)!=size-sizeof(Vec) ||
               im.u32(f+30)!=size-8 || im.u32(f+45)!=size-2*sizeof(Vec) ||
               !im.find(body,"488b0f488d47104839c174..488b57104883c201"))continue;
            for(U j=f;j+release.n<=body.end;++j)
                if(im.at(body,j,release) && im.u32(j+3)==off && im.u32(j+15)==off+16)matches.add(f);
        }
        if(!matches.get())return;
        decodeSave=decoder.begin;dropSave=matches.get();saveObjectSize=size;ledgerOffset=off;ledgerStride=game.ledgerStride;
    }
    bool screens(const Image& im){
        U at=im.find(im.text,"4989d8......488d8c24........|e8........4c8d8424........4889da488d8c24........e8");
        // The parent can schedule its three argument moves in either
        // order. Identify the unique register by both of its own labels
        // when a different allocation no longer matches the fast path.
        if(!at){
            Unique candidates;
            const Pattern route("488d8c24........|e8........4c8d8424........4889da488d8c24........e8");
            for(U i=im.text.begin;i+route.n<=im.text.end;++i){
                if(im.u8(i)!=0x48 || !im.at(im.text,i,route))continue;
                auto f=im.function(im.target(i+route.mark));
                if(im.stringRef(f,"SITE REGISTER") && im.stringRef(f,"register"))candidates.add(i+route.mark);
            }
            at=candidates.get();
        }
        if(!at || !im.target(at) || !im.target(at+24) || im.u32(at-4)!=im.u32(at+9))return false;
        auto parent=im.function(at),reg=im.function(im.target(at));
        if(!im.stringRef(parent,"start screen") || !im.stringRef(reg,"SITE REGISTER") ||
           !im.stringRef(reg,"register") || !im.find(reg,"498b45084d8b45004939c0") ||
           !im.find(reg,"c700000000004883c028c5fa7f40e048894618c646280048c7462000000000"))return false;
        // The separate Saves page must consume the same result type and
        // independently agree with the register on the row/vector layout.
        auto q=im.find(parent,"4889da488d8c24........|e8........4c8d8424........4889da488d8c24........e8");
        if(!q || im.u32(q-4)!=im.u32(q+9) || !im.target(q) || im.target(q+24)!=im.target(at+24))return false;
        savesCall={q,im.target(q)};
        auto saves=im.function(savesCall.to);
        if(!im.stringRef(saves,"SAVES") || !im.stringRef(saves,"saves"))return false;
        auto key=im.find(reg,"baffffffff4883f9|..0f87");
        auto row=im.find(reg,"4969f4|........480333b80200000080be");
        auto otherRow=im.find(saves,"4869f8|........48898424");
        auto vec=im.find(reg,"488b86|........488d3d........483b86........74");
        auto otherVec=im.find(saves,"4c8baf|........488b9f........4c89e94829d94939dd");
        auto elem=im.find(saves,"4869c9|........c5fa7ec0c5fa7eff");
        auto step=im.find(saves,"4805|........4939c574");
        if(!key || !row || !otherRow || !vec || !otherVec || !elem || !step)return false;
        keySize=im.u8(key);rowSize=im.u32(row);savesAt=im.u32(vec);saveSize=im.u32(elem);
        auto aligned=[](U n){return n>=sizeof(Str) && n<=4096 && !(n%alignof(Ptr));};
        if(!aligned(keySize) || !aligned(rowSize) || !aligned(savesAt) || !aligned(saveSize) ||
           savesAt+sizeof(Vec)>rowSize || im.u32(otherRow)!=rowSize || im.u32(step)!=saveSize ||
           im.u32(vec+14)!=savesAt+8 || im.u32(otherVec)!=savesAt+8 || im.u32(otherVec+7)!=savesAt)return false;
        call={at,im.target(at)};controls(im,reg);return true;
    }
    // Both the F2 and main menu paths share native ImGui structures.
    // Validate the embedded version getter in addition to field offsets.
    static bool compatibleUI(const Image& im){
        const Pattern getter("488d05........c3");
        Unique hits;
        for(U i=im.pdata.begin;i<im.pdata.end;i+=12){
            Span f{im.u32(i),im.u32(i+4)};
            if(f.end-f.begin==getter.n && im.at(f,f.begin,getter) &&
               im.stringAt(im.rodata,f.begin+7+im.u32(f.begin+3),IMGUI_VERSION))hits.add(f.begin);
        }
        return hits.get()!=0;
    }
    bool rendering(const Image& im){
        if(!compatibleUI(im))return false;
        auto io=im.find(im.text,"488b05|........4883c030c3");
        if(io)context=io+4+im.u32(io);
        allocators=im.find(im.text,"488b05........488901488b05........488902488b05........498900c3");
        if(!io || !context || context>im.size-8 || !allocators)return false;
        // Accept shifted stack slots, stack frame sizes and instruction
        // locations. Anchor to the start-screen event loop, then cross-check
        // NewFrame, Render and the leaf GetDrawData against one context.
        auto r=im.find(im.text,"4889c1ff5018|e8........e8........4989c7");
        if(!r || !im.stringRef(im.function(r),"quit: event on a start screen"))return false;
        auto frameCall=im.find({std::max(im.function(r).begin,r-64),r},
            "|e8........488b8424........48837810000f84........4889c1ff5018");
        auto frame=im.target(frameCall),render=im.target(r);
        if(!frameCall || !frame || !render)return false;
        U data=r+10+im.u32(r+6);
        auto init=im.find(im.function(frame),"488b35|........8b86........488b9e........85c0");
        auto emit=im.find(im.function(render),"488b1d|........8b430439430874..e8........8b4304394310");
        auto same=[&](U operand){return operand+4+im.u32(operand)==context;};
        ImGuiViewportP sample;
        const size_t drawOffset=Ptr(&sample.DrawDataP)-Ptr(&sample);
        if(!init || !emit || !same(init) || !same(emit) ||
           im.u32(init+6)!=offsetof(ImGuiContext,Hooks) ||
           im.u32(init+13)!=offsetof(ImGuiContext,Hooks)+8 ||
           !im.at(im.text,data,"488b05........488b80........488b1080ba........00488d82........") ||
           !same(data+3) || im.u32(data+10)!=offsetof(ImGuiContext,Viewports)+8 ||
           im.u32(data+19)!=drawOffset || im.u32(data+27)!=im.u32(data+19))return false;
        return true;
    }
    // The menu already hands its renderer to its logo lookup on each
    // frame. Check both the caller and the shared GPU upload operation
    // before borrowing that argument for the station's picture routine.
    Call menuLogo(const Image& im,const Layout& game)const{
        if(!game.texture || !game.picture)return {};
        auto parent=im.function(call.at);
        auto at=im.find({parent.begin,call.at},"4889f148898424........4889c7|e8........c5fa108424");
        auto to=im.target(at);
        if(!to)return {};
        auto body=im.function(to),textures=im.function(game.texture);
        if(!im.at(body,to,"534883ec..803d........004889cb74") ||
           !im.stringRef(body,"ui/logo.png") || !im.stringRef(textures,"picture"))return {};
        auto a=im.find(body,"4c8d05........488d5424..4889d9|e8........4885c074");
        auto b=im.find(textures,"4c8d05........488d5424..|e8........4885c074");
        if(!a || !b || !im.target(a) || im.target(a)!=im.target(b))return {};
        return {at,to};
    }
    // The native register renders the outgoing and current tickets
    // separately, followed by the line pointing at the current ticket.
    // Match the complete group. More Options uses its own child.
    void jobTicket(const Image& im){
        auto reg=im.function(call.to);
        auto front=im.find(reg,"c7442420010000004c8b8424........c57811d3488d8c24........|e8........80bc24........000f84");
        auto back=im.find(reg,"c5fa7ec0c5fa7ed2c5f859c2c4c1f97ec0c5f877|e8........e9");
        auto to=im.target(front);
        if(!to || im.target(back)!=to)return;
        auto body=im.function(to);
        auto stride=im.find(body,"488b014869ea|........4989d5480328488b5108488b4110c4c1f96ee8");
        if(!stride || im.u32(stride)!=rowSize || !im.stringRef(body,"JOB TICKET \xe2\x80\x94 {0}") ||
           !im.stringRef(body,"EDITABLE") || !im.stringRef(body,"SOURCE"))return;
        auto line=im.find({front,reg.end},"c5fa109c24........488954242848c1e020488b8c24........488d9424........48897424204909c0|e8........e9");
        auto target=im.target(line);
        if(!target || line-front>384 ||
           !im.find(im.function(target),"488bac24........4989d44c89c3c5f810fb4889cee8"))return;
        ticket[0]={front,to};ticket[1]={back,to};arrow={line,target};
    }
    // The start screen has two paths through the same native filename
    // provider. New sites and existing saves without a register slot both
    // use it. Verify the unsigned slot guard, its destination, the shared
    // constructor and the game's own string initializer on this build.
    void worldPaths(const Image& im){
        auto check=im.find(im.text,"488b4d00488b450849b8................488b9424........4829c848c1f8..490fafc04839c2|0f83........4869d2");
        auto root=im.function(check);
        if(!check || !root.contains(check-40,53) || im.u32(check+9)!=saveSize ||
           !vectorScale(saveSize,im.u8(check-8),im.read<uint64_t>(check-30)) ||
           !im.stringRef(root,"save: continuing %s from %s"))return;
        U miss=check+6+im.u32(check+2);
        if(!root.contains(miss,128))return;
        auto load=im.find({miss,miss+128},"4c89ea4889f9|e8........0fb6ac24........e9");
        auto fresh=im.find(root,"e8........4c89ea4889f9|e8........488b8c24........488d8424........4839c10f84");
        auto init=im.find({check,check+96},"488d04114889f9488b104c8b4008|e8........31ed");
        auto make=im.target(load),ctor=im.target(init);
        if(!load || !fresh || !init || !make || !ctor || im.target(fresh)!=make ||
           load+18+im.u32(load+14)!=init+7 ||
           !im.at(im.text,make,"555756534881ec........bb010000004889cf488d4c24..e8") ||
           !im.at(im.text,ctor,"56534883ec384889ce4c89c34983f80f77..488b09"))return;
        worldPath[0]={fresh,make};worldPath[1]={load,make};stringInit=ctor;
    }
    // The start screen splits the button strip into paper and controls.
    // Insert at the switch back to the paper channel, before it measures
    // the final item's right edge. New controls can be inserted anywhere
    // in that group without changing this end-of-row marker.
    Call buttonStrip(const Image& im,const Layout& game)const{
        if(!game.button || !game.measureButton)return {};
        const Span parent=im.function(call.at);
        constexpr auto edge=offsetof(ImGuiContext,LastItemData)+
            offsetof(ImGuiLastItemData,Rect)+offsetof(ImRect,Max);
        Unique found;
        U first=0,channel=0;
        for(U at=parent.begin;at+5<=parent.end;++at){
            if(im.u8(at)!=0xe8 || at<parent.begin+7)continue;
            auto to=im.target(at);
            if(!to || !im.at(im.function(to),to,"4863014439c0"))continue;
            const U splitter=im.find({std::max(parent.begin,at-32),at},"488d8a|........");
            if(!splitter || im.u32(splitter)!=offsetof(ImDrawList,_Splitter))continue;
            if(!first || channel!=to){first=at;channel=to;continue;}
            Span group{first+5,at};first=at;
            if(!im.callsTo(group,game.button))continue;
            // GetItemRectMax is a leaf. Verify both the shared context
            // and the full field offset before accepting this call site.
            for(U p=at+5;p+5<=parent.end && p<=at+64;++p){
                if(im.u8(p)!=0xe8)continue;
                U getter=p+5+im.u32(p+1);
                if(im.at(im.text,getter,"488b05........488b80........c3") &&
                   getter+7+im.u32(getter+3)==context && im.u32(getter+10)==edge){
                    found.add(at);break;
                }
            }
        }
        auto end=found.get();
        return {end,im.target(end)};
    }
    bool resolve(const Image& im,const Layout& game){
        *this={};
        if(!rendering(im))return false;
        return resolvePages(im,game);
    }
    bool resolvePages(const Image& im,const Layout& game){
        if(!game.profileDir || !game.saveName)return false;
        auto save=im.function(game.saveName);
        auto field=im.find(save,"4881c2|........48894c24..e8");
        auto len=im.find(save,"4883ba|........0075");
        if(!field || !len)return false;
        siteField=im.u32(field);
        if(!siteField || (siteField%8) || siteField>0x100000 || im.u32(len)!=siteField+8)return false;
        if(!screens(im))return false;
        footer=buttonStrip(im,game);
        taskReader(im,game);worldPaths(im);
        logo=menuLogo(im,game);
        jobTicket(im);
        return true;
    }
};
using Register=Ptr(*)(Ptr,Ptr,Ptr);
static Register original=nullptr;
static bool enabled=false;
static Binding binding;
using Logo=const art::Texture*(*)(Ptr);
static Logo originalLogo=nullptr;
struct MenuRenderer {
    ImGuiContext* context=nullptr;
    int frame=-1;
    Ptr renderer=0;
};
static thread_local MenuRenderer current;
static const art::Texture* logoTexture(Ptr renderer){
    const auto* image=originalLogo(renderer);
    current={};
    if(running && enabled && renderer){
        auto c=read<ImGuiContext*>(Ptr(api->game)+binding.context);
        if(c && read<bool>(Ptr(c)+offsetof(ImGuiContext,WithinFrameScope)))
            current={c,read<int>(Ptr(c)+offsetof(ImGuiContext,FrameCount)),renderer};
    }
    return image;
}
static contract::Desk desk;
static bool visible=false,footerReady=false;
// Suppress submission of the ticket itself, including its hit targets.
// Both callbacks receive the original arguments when the switch is off.
using Ticket=void(*)(Ptr,size_t,uint64_t,float,bool);
using Arrow=void(*)(Ptr,Ptr,uint64_t,float,uint64_t,Ptr,U);
static Ticket originalTicket[2]{};
static Arrow originalArrow=nullptr;
static bool ticketReady=false;
static bool hideTicket(){return running && enabled && ticketReady && visible && desk.enabled;}
template<int N>static void drawTicket(Ptr data,size_t site,uint64_t xy,float angle,bool active){
    if(!hideTicket())originalTicket[N](data,site,xy,angle,active);
}
static void drawArrow(Ptr list,Ptr box,uint64_t from,float y,uint64_t to,Ptr paper,U color){
    if(!hideTicket())originalArrow(list,box,from,y,to,paper,color);
}
static contract::Sheet sheet;
static ui::View view;
static ImGuiContext* lastContext=nullptr;
static int lastFrame=-1,launcherFrame=-1;
using Channel=void(*)(ImDrawListSplitter*,ImDrawList*,int);
static Channel originalChannel=nullptr;
static void finishButtons(ImDrawListSplitter* split,ImDrawList* list,int next){
    if(running && enabled && footerReady && next==0)try{
        std::lock_guard lock(guard);
        auto g=ImGui::GetCurrentContext();
        // The same screen draws Settings and other pages. Only register
        // frames should have a launcher. Leave native popups in control.
        if(g && g==lastContext && lastFrame==g->FrameCount && launcherFrame!=lastFrame && g->WithinFrameScope &&
           g->CurrentWindow && !g->CurrentWindow->SkipItems &&
           !strcmp(g->CurrentWindow->Name,"start screen") && list==g->CurrentWindow->DrawList &&
           split==&list->_Splitter && split->_Current>0){
            namespace I=ImGui;
            const float em=I::GetFontSize();
            const auto previous=g->LastItemData;
            const auto& last=previous.Rect;
            auto measure=code<ui::View::MeasureButton>(layout.measureButton)(7,"MONEY MATTERS",0.f);
            float label=0;memcpy(&label,&measure,sizeof label);
            float right=g->CurrentWindow->ClipRect.Max.x;
            for(auto child:g->CurrentWindow->DC.ChildWindows)
                if(child->Active && child->Pos.x>last.Min.x && child->Pos.y<last.Max.y &&
                   child->Pos.y+child->Size.y>last.Min.y)right=std::min(right,child->Pos.x);
            const float width=label+1.1f*em,gap=.5f*em;
            // SameLine uses the live right edge, including localization,
            // DPI and any additional buttons. Leave room for the paper.
            const bool fits=last.Max.x+gap+width+gap<=right;
            if(fits)I::SameLine(0.f,gap);
            else{
                // If the entire strip is full, avoid covering its controls.
                const float x=std::max(g->CurrentWindow->ClipRect.Min.x+gap,right-width-gap);
                const float y=last.Min.y-last.GetHeight()-em;
                I::SetCursorScreenPos({x,y});
                list->AddRectFilled({x-gap*.5f,y-gap*.5f},{x+width+gap*.5f,y+last.GetHeight()+gap*.5f},contract::Sheet::paper);
            }
            if(code<ui::View::GameButton>(layout.button)("Money Matters",0,false,1.1f,nullptr,0.f))
                visible=true;
            launcherFrame=lastFrame;
            if(!fits)g->LastItemData=previous;
        }
    }catch(...){api->Log(mod,"Could not draw the Money Matters menu button.");}
    originalChannel(split,list,next);
}
// On return from a real contract only, keep the last write alive before
// reopening the ledger. No world or menu input state belongs to this job.
static std::shared_ptr<Job> closing;
static bool pending=false,reload=false,reported=false,logged=false;
static vector<contract::Site> sites;
using WorldPath=Str*(*)(Str*,const Str*);
static WorldPath originalWorldPath[2]{};
static bool pathsReady=false;
static string launchFile,launchSite;
static bool loadingCopy=false;
template<int Existing>static Str* worldPath(Str* out,const Str* site){
    std::lock_guard lock(guard);
    if(!running || !enabled || !pathsReady || !pending || !out || !site ||
       launchFile.empty() || bool(Existing)!=loadingCopy ||
       contract::normal(bounded(site->data,site->len))!=contract::normal(launchSite))
        return originalWorldPath[Existing](out,site);
    // The caller owns this new string. Construct it with the same native
    // allocator and small-string representation as a normal slot selection.
    *out=Str{};out->data=out->extra;
    using Init=void(*)(Str*,const char*,size_t);
    code<Init>(binding.stringInit)(out,launchFile.data(),launchFile.size());
    return out;
}
static Id refresh=0;
static Vec cachedKeys{},cachedRows{};
static string narrow(Ptr p){
    auto t=read<Str>(p);return bounded(t.data,t.len);
}
// Native site identifiers are Windows filesystem paths. The view model's
// title and each native save path are UTF-8, unlike the site identifiers.
static string siteKey(Ptr p){
    auto t=read<Str>(p);
    if(!t.data || !t.len || t.len>4095)return {};
    std::wstring wide(t.len,0);
    if(!copy(wide.data(),t.data,t.len*sizeof(wchar_t)) || wide.find(L'\0')!=wide.npos)return {};
    return art::utf8(Path(wide));
}
static bool count(Vec v,size_t stride,size_t max,size_t& n){
    if(!stride || v.end<v.start || v.cap<v.end || (v.end && !v.start) || (v.end-v.start)%stride)return false;
    n=(v.end-v.start)/stride;return n<=max;
}
// Decode a private memory copy, never a world or a live save object.
// Every entry in the native task ledger starts with the completion tick
// (-1 is still open). A separate "found" flag is not a completion flag.
static contract::Tasks savedTasks(const Path& path){
    using contract::Tasks;
    if(!binding.decodeSave || !binding.dropSave || !binding.ledgerStride || binding.saveObjectSize>Binding::maxSaveObject ||
       binding.ledgerOffset+sizeof(Vec)>binding.saveObjectSize)return {};
    std::error_code ec;
    auto size=std::filesystem::file_size(path,ec);
    if(ec || size<24 || size>256*1024*1024)return {};
    std::ifstream file(path,std::ios::binary);
    if(!file)return {};
    vector<char> bytes(size);
    if(!file.read(bytes.data(),size) || memcmp(bytes.data(),"DIGSAVEG",8))return {};
    alignas(32) unsigned char object[Binding::maxSaveObject]{};
    auto small=object+16;
    memcpy(object,&small,sizeof small);
    using Decode=bool(*)(const char*,size_t,void*);
    using Drop=void(*)(void*);
    struct Release {void* object;Drop drop;~Release(){drop(object);}} release{object,code<Drop>(binding.dropSave)};
    if(!code<Decode>(binding.decodeSave)(bytes.data(),bytes.size(),object))return {};
    Vec ledger{};memcpy(&ledger,object+binding.ledgerOffset,sizeof ledger);
    size_t n=0;
    if(!count(ledger,binding.ledgerStride,16384,n))return {};
    unsigned done=0;
    for(size_t i=0;i<n;++i){
        int32_t tick;
        if(!copy(&tick,(void*)(ledger.start+i*binding.ledgerStride),4) || tick< -1)return {};
        done+=tick>=0;
    }
    return Tasks::counts(done,n);
}
static Path locate(Path p,bool save){
    auto profile=desk.dir.parent_path().parent_path();
    std::error_code ec;
    if(!p.has_extension() || (save && p.extension()!=".save")){
        if(!save && std::filesystem::is_directory(p,ec))p/=p.filename();
        p+=save?".save":".toml";
    }
    if(p.is_absolute() || std::filesystem::is_regular_file(p,ec))return p;
    for(auto& base:{profile,profile/(save?"saves":"sites"),gameFolder()/"data",gameFolder()/"data"/"sites"}){
        auto path=base/p;
        if(std::filesystem::is_regular_file(path,ec))return path;
    }
    return p;
}
static contract::Tasks probeTasks(const string& key,const string& file){
    try{
        Path path=locate(art::fromUtf8(key),false);
        if(file.empty())return contract::SiteTasks::read(path);
        auto saved=locate(art::fromUtf8(file),true);
        auto tasks=savedTasks(saved);
        // A saved map may refer to an archived version of the site. Its
        // own ledger contains every task for that version, including open tasks.
        if(tasks.known && tasks.total)return tasks;
        if(tasks.known)return contract::SiteTasks::read(path);
        auto sidecar=saved;sidecar+=".DirtTownMoneyMatters";
        std::ifstream stream(sidecar,std::ios::binary);
        uint32_t serial=1;Record r;
        while(stream.read((char*)&r,sizeof r) && r.intact(serial++)){
            if(r.kind==Objectives && (r.money&65535))
                tasks=contract::Tasks::counts(r.money>>16,r.money&65535);
        }
        return tasks;
    }catch(...){return {};}
}
static bool capture(Vec keys,Vec rows,vector<contract::Site>& result){
    size_t n=0,m=0;
    if(!count(keys,binding.keySize,4096,n) || !n || !count(rows,binding.rowSize,4096,m) || m!=n)return false;
    std::set<string> unique;
    vector<contract::Site> out;out.reserve(n);
    size_t total=0;
    for(size_t i=0;i<n;++i){
        Ptr row=rows.start+i*binding.rowSize;
        auto key=siteKey(keys.start+i*binding.keySize);
        auto title=narrow(row);
        if(key.empty() || key.size()>4095 || !unique.insert(key).second)return false;
        if(title.empty())title=contract::leaf(key);
        contract::Site site{key,title,{}};
        auto saves=read<Vec>(row+binding.savesAt);
        size_t k=0;
        if(!count(saves,binding.saveSize,16384,k) || (total+=k)>65536)return false;
        site.saves.reserve(k);
        for(size_t j=0;j<k;++j){
            string file=narrow(saves.start+j*binding.saveSize);
            if(file.empty())return false;
            site.saves.push_back(std::move(file));
        }
        out.push_back(std::move(site));
    }
    result=std::move(out);return true;
}
static bool context(MLImGui& ctx){
    // The loader publishes gameplay fonts in ML_FRAME. The start screen
    // has a different lifetime. Bind the context actually being rendered,
    // even if gameplay has not yet published its font table.
    auto g=read<ImGuiContext*>(Ptr(api->game)+binding.context);
    if(!g || !read<bool>(Ptr(g)+offsetof(ImGuiContext,WithinFrameScope)))return false;
    using Get=void(*)(ImGuiMemAllocFunc*,ImGuiMemFreeFunc*,void**);
    code<Get>(binding.allocators)(&ctx.alloc,&ctx.free,&ctx.user);
    if(!ctx.alloc || !ctx.free)return false;
    ImGui::SetAllocatorFunctions(ctx.alloc,ctx.free,ctx.user);
    ImGui::SetCurrentContext(g);ctx.context=g;
    ctx.scale=ImGui::GetIO().DisplaySize.y/1080.f;
    ctx.font_regular=ctx.font_bold=ImGui::GetFont();
    MLImGui fonts{};
    if(api->ImGui(&fonts) && fonts.context==g && fonts.font_regular && fonts.font_bold){
        ctx.font_regular=fonts.font_regular;ctx.font_bold=fonts.font_bold;
        ctx.font_black=fonts.font_black;ctx.font_mono=fonts.font_mono;ctx.font_mono_bold=fonts.font_mono_bold;
        if(std::isfinite(fonts.scale) && fonts.scale>0)ctx.scale=fonts.scale;
    }
    return ctx.font_regular!=nullptr;
}
static void setup(MLImGui& ctx,Ptr renderer){
    auto& g=desk.editor;
    view.black=(ImFont*)ctx.font_black;view.mono=(ImFont*)ctx.font_mono_bold;
    if(layout.button && layout.measureButton){
        view.nativeButton=code<ui::View::GameButton>(layout.button);
        view.measureButton=code<ui::View::MeasureButton>(layout.measureButton);
    }
    // Render this frame with the start screen’s renderer, including before the first map.
    auto screen=ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize(screen);
    if(ImGui::Begin("##contractShade",nullptr,ui::flags|ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoBringToFrontOnFocus))
        ImGui::GetWindowDrawList()->AddRectFilled({0,0},screen,IM_COL32(28,21,9,112));
    ImGui::End();
    if(ImGui::IsKeyPressed(ImGuiKey_F2,false)){view.admin=view.rules=false;view.ruleWarning=false;}
    if(view.admin){
        desk.inspectNext(sites);
        const auto launch=desk.launchIndex();
        view.launchMap=launch<desk.plan.jobs.size()?desk.plan.jobs[launch].title:"";
        const auto counts=desk.progress(launch);
        view.launchObjectives=counts.known && counts.total ?
            std::to_string(counts.done)+" / "+std::to_string(counts.total) : "Pending";
    }
    view.frame(g,false,ctx.scale,(ImFont*)ctx.font_regular,(ImFont*)ctx.font_bold,shopPictures(renderer));
    desk.advance();
}
static void prepare(){
    auto& g=desk.editor;
    g.profileSupported=walletReady;
    g.book->priceLimit=g.settings.priceMax;
    if(catalog(g.items)){
        for(const auto& input:pricingInputs(g)){
            auto q=valuation::evaluate(input,g.settings.priceMax);
            // Preview the new automatic quote until the map worker saves it.
            if(g.book->generated.count(input.id))g.book->prices[input.id]=q.price;
            // Supply a draft quote without recording a host override.
            if(auto it=g.items.find(input.id);it!=g.items.end())it->second.base=q.price;
            g.automatic.insert_or_assign(input.id,q);
        }
    }else g.tell("The shop catalog is unavailable until a site opens.");
    g.rescueSupported=recoveryActions && api->Controlled && layout.baseCount && layout.machines && layout.simulators && layout.occupied;
    g.attachmentSupported=attachmentActions;
    view=ui::View{};view.admin=true;
}
static bool open(){
    auto profile=localProfile();
    if(profile.empty())return false;
    steam.load();
    Id me=steam.id?steam.id:1;
    auto folder=profile/"DirtTownMoneyMatters"/"Contracts";
    if(desk.dir!=folder || desk.owner!=me || !desk.plan.number){
        desk=contract::Desk{};
        if(!desk.init(folder,me,steam.mine))return false;
    }else if(reload && desk.created){
        if(!desk.open(desk.plan.number)){desk.editor.failure=true;return false;}
    }
    reload=false;return true;
}
// Recheck metadata when the register changes, without decoding every
// save every frame. Prefer the site's own job definitions. A packaged
// site can instead be verified from its most recent native save.
struct JobCheck {
    using Time=std::filesystem::file_time_type;
    Time map{},edits{},save{};
    string latest;
    bool inspected=false,valid=false;
    void update(contract::Site& site){
        std::error_code ec;
        auto path=locate(art::fromUtf8(site.key),false);
        auto changed=std::filesystem::last_write_time(path,ec);
        auto patch=path;patch.replace_extension(".edits.toml");
        auto modified=std::filesystem::last_write_time(patch,ec);
        string name=site.saves.empty()?string{}:site.saves.front();
        Time timestamp{};
        if(!name.empty())timestamp=std::filesystem::last_write_time(locate(art::fromUtf8(name),true),ec);
        if(!inspected || map!=changed || edits!=modified || latest!=name || save!=timestamp){
            auto counts=contract::SiteTasks::read(path);
            if(!counts.known && !name.empty())counts=probeTasks(site.key,name);
            valid=counts.known && counts.total>0;inspected=true;
            map=changed;edits=modified;latest=name;save=timestamp;
        }
        site.hasJobs=valid;
    }
};
static std::map<string,JobCheck> jobChecks;
static bool refreshSites(Vec keys,Vec rows,bool force=false){
    const auto now=GetTickCount64();
    if(!force && now<refresh && keys.start==cachedKeys.start && keys.end==cachedKeys.end &&
       rows.start==cachedRows.start && rows.end==cachedRows.end)return true;
    if(!capture(keys,rows,sites)){
        refresh=0;
        if(!reported)api->Log(mod,"Waiting for matching Site Register rows and saves.");
        reported=true;
        return false;
    }
    for(auto& site:sites)jobChecks[site.key].update(site);
    cachedKeys=keys;cachedRows=rows;refresh=now+1000;
    if(reported || !logged)api->Log(mod,"Money Matters clipboard: %u sites.",unsigned(sites.size()));
    logged=true;reported=false;return true;
}
// Keep a rejected selection on its native page. Only the action is
// canceled. In particular the game still owns the result's string.
static unsigned blocked=0;
static void protectSave(Ptr result,Ptr state,Ptr keys=0){
    if(!result || (visible && desk.enabled) || !desk.plan.number)return;
    const U action=read<U>(result);
    if(action!=4 && action!=8 && action!=2)return; // Continue, Load, Host
    size_t i=read<size_t>(result+8),j=read<size_t>(result+16),n=0,k=0;
    Vec rows=read<Vec>(state);
    if(!count(rows,binding.rowSize,4096,n) || i>=n)return;
    Vec saves=read<Vec>(rows.start+i*binding.rowSize+binding.savesAt);
    if(!count(saves,binding.saveSize,16384,k) || j>=k)return;
    string site;
    if(keys){
        Vec ids=read<Vec>(keys);
        if(count(ids,binding.keySize,4096,k) && k==n)site=siteKey(ids.start+i*binding.keySize);
    }else if(sites.size()==n)site=sites[i].key;
    auto file=narrow(saves.start+j*binding.saveSize);
    auto number=desk.ownerOf(site,file);
    if(!number)return;
    U none=0;memcpy((void*)result,&none,sizeof none);
    blocked=number;pending=false;
}
static void showNotice(MLImGui& ctx){
    if(!blocked)return;
    namespace I=ImGui;
    auto screen=I::GetIO().DisplaySize;
    float s=std::clamp(std::min({ctx.scale,screen.x/540,screen.y/360}),.58f,2.f);
    ui::Theme theme(s);
    constexpr auto title="Money Matters##saveNotice";
    if(!I::IsPopupOpen(title))I::OpenPopup(title);
    I::SetNextWindowPos({screen.x/2,screen.y/2},ImGuiCond_Always,{.5f,.5f});
    if(I::BeginPopupModal(title,nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoMove)){
        I::PushFont((ImFont*)ctx.font_bold,22*s);
        I::TextColored(ui::red,"Money Does Matter.");I::PopFont();
        I::PushFont((ImFont*)ctx.font_regular,18*s);
        auto note=ui::View::wrapWords("This save is now part of Money Matters contract #"+std::to_string(blocked)+
            ". Please enable Money Matters and select this contract on the clipboard to continue.",412*s);
        I::PushTextWrapPos(-1.f);I::TextUnformatted(note.c_str());I::PopTextWrapPos();
        if(I::Button("OK",{415*s,36*s}) || I::IsKeyPressed(ImGuiKey_Escape,false)){
            blocked=0;I::CloseCurrentPopup();
        }
        I::PopFont();I::EndPopup();
    }
}
using Saves=Ptr(*)(Ptr,Ptr);
static Saves originalSaves=nullptr;
static Ptr savesPage(Ptr out,Ptr state){
    auto result=originalSaves(out,state);
    if(running && enabled && state && result==out)try{
        std::lock_guard lock(guard);
        protectSave(out,state);
        MLImGui ctx{};
        if(blocked && context(ctx))showNotice(ctx);
    }catch(...){api->Log(mod,"Could not check the selected save.");}
    return result;
}
static void page(Ptr result,Ptr keys,Ptr state){
    MLImGui ctx{};
    if(!context(ctx))return;
    auto g=ImGui::GetCurrentContext();
    auto parent=g->CurrentWindow;
    if(!parent || strcmp(parent->Name,"start screen") || parent->SkipItems)return;
    if(lastContext==g && lastFrame==g->FrameCount)return;
    const bool missedFooter=lastContext==g && lastFrame+1==g->FrameCount && launcherFrame!=lastFrame;
    lastContext=g;lastFrame=g->FrameCount;
    const Ptr renderer=current.context==g && current.frame==g->FrameCount?current.renderer:0;
    current={};
    pending=false;
    if(rt.playing){
        if(reload && rt.g.io)closing=rt.g.io;
        reset();refresh=0;view=ui::View{};
    }
    if(closing && closing->done.load())closing.reset();
    if(!closing && (!desk.plan.number || reload) && !open()){
        if(!reported)api->Log(mod,"Contract folder or selected contract is unavailable.");
        reported=true;return;
    }
    protectSave(result,state,keys);
    if(blocked)showNotice(ctx);
    desk.editor.current=GetTickCount64();
    desk.advance();
    if(view.admin || view.rules || view.ruleWarning){setup(ctx,renderer);return;}
    // A refresh can temporarily leave the two vectors out of sync.
    // Continue to present the clipboard and allow enabling a draft.
    refreshSites(read<Vec>(keys),read<Vec>(state));
    if(!visible){
        if((!footerReady || missedFooter) && sheet.openTab((ImFont*)ctx.font_bold))visible=true;
        return;
    }
    desk.probe=probeTasks;
    desk.inspectNext(sites);
    const bool before=desk.enabled;
    // Only an actual outstanding contract write can delay editing on
    // return. Keep the sheet in the same layout while that write drains.
    contract::Choice pick{};
    {
        ImGui::BeginDisabled(bool(closing));
        struct Finish {~Finish(){ImGui::EndDisabled();}} finish;
        pick=sheet.render(desk,sites,(ImFont*)ctx.font_regular,(ImFont*)ctx.font_bold,(ImFont*)ctx.font_mono);
    }
    if(closing)return;
    if(sheet.closeRequested){visible=false;return;}
    if(before!=desk.enabled)
        api->Log(mod,"Clipboard contract #%u: Money Matters %s.",desk.plan.number,desk.enabled?"enabled":"disabled");
    if(sheet.configure){prepare();return;}
    if(!pick.action || !result || read<U>(result)!=0 || read<size_t>(result+0x20)!=0 ||
       !desk.created || !desk.enabled || desk.busy() || desk.editor.failure)return;
    // Resolve one more time against the live register before returning
    // the chosen action to the game's own ticket processor.
    if(!refreshSites(read<Vec>(keys),read<Vec>(state),true)){
        desk.note="Site Register is refreshing. Try launching again.";return;
    }
    auto exact=desk.resolve(sites,pick.action==2 || pick.action==3);
    if(exact.action!=pick.action){
        desk.note="Site list changed. Check your selection.";return;
    }
    launchFile.clear();
    if(!walletReady){desk.note="Cannot verify the game's profile saves. Contract launch stopped.";return;}
    if(!pathsReady || !desk.prepareLaunch(sites,launchFile)){
        desk.note=pathsReady?"Contract save unavailable. Check the .mm.save file.":"Private save paths unavailable on this build.";
        return;
    }
    launchSite=sites[exact.site].key;
    loadingCopy=exact.action==8 || exact.action==2;
    memcpy((void*)(result+8),&exact.site,8);memcpy((void*)(result+16),&exact.save,8);
    memcpy((void*)result,&exact.action,4);
    pending=true;
    api->Log(mod,"Contract #%u launch: action %u, site %u, save %u.",desk.plan.number,
        exact.action,unsigned(exact.site),unsigned(exact.save));
}
static Ptr registerPage(Ptr out,Ptr keys,Ptr state){
    auto result=original(out,keys,state);
    if(running && enabled && keys && state)try{
        std::lock_guard lock(guard);
        page(result==out?out:0,keys,state);
    }catch(...){
        pending=false;refresh=0;
        if(!reported)api->Log(mod,"Could not draw contract clipboard. Original Site Register retained.");
        reported=true;
    }
    return result;
}
static bool attach(Ptr world,Id me,const Path& profile,Path& path,Session& session){
    if(!pending)return true;
    pending=false;
    auto native=path;native.replace_extension();
    auto site=narrow(world+binding.siteField);
    if(desk.dir!=profile/"DirtTownMoneyMatters"/"Contracts" ||
       contract::normal(art::utf8(native))!=contract::normal(launchFile) ||
       !desk.enter(site,art::utf8(native),me)){
        api->Log(mod,"Contract #%u did not match the loaded host, site or save. Keeping the map separate.",desk.plan.number);
        api->Toast("Contract could not attach. Check the selected site and save.");
        return false;
    }
    reload=true;session.contractNumber=desk.plan.number;session.headerBytes=desk.editor.headerBytes;path=desk.editor.path;
    api->Log(mod,"Contract #%u active on job %u.",desk.plan.number,unsigned(desk.editor.book->stage));
    return true;
}
}
