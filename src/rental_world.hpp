// Host station delivery. Use the requesting player's station position on the
// HOST, then assign the complete native spawn group to the host for saving.
using Duplicate=bool(*)(Ptr,int,Ptr);
using PaintFor=Ptr(*)(Ptr,size_t);
using InstanceName=Str*(*)(Str*,Ptr,Ptr);
static InstanceName oldInstance=nullptr;
// A stored lease must never match a later personal spawn with a recycled
// name. Use contract and dispatch serials only in the native instance label.
// Leave the class, item registry and personal delivery names untouched.
static Str* rentalInstance(Str* out,Ptr world,Ptr model){
    if(!dispatchName || !dispatchKey || world!=rt.site || !rt.g.host ||
       keyOf(model)!=keyOf(dispatchKey))return oldInstance(out,world,model);
    *out=Str{};out->data=out->extra;
    code<void(*)(Str*,const char*,size_t)>(menu::binding.stringInit)(out,dispatchName->data(),dispatchName->size());
    return out;
}
// The normal station derives "mine" from both purchase flags and live
// machines. Intercept only the two personal registry passes, never SHOP.
using BoardRow=bool(*)(const SV*);
static BoardRow oldBoardRow[2]{};
template<int N>static bool personalRow(const SV* raw){
    if(!oldBoardRow[N](raw))return false;
    if(!running || !rentalNative)return true;
    try{
        std::lock_guard lock(guard);
        if(!rt.site || normalShop() || !rt.g.armed())return true;
        auto view=read<SV>(Ptr(raw));
        auto key=bounded(view.p,view.n);
        if(!purchaseOnly(key))return true;
        return permitted(rt.site) && rt.g.book->owns(rt.g.self,key);
    }catch(...){return false;}
}
// Match an actual deployment, never just the model. The exact-name path
// also covers the interval between host spawn, replication and roster scan.
static bool leasedPiece(Ptr world,size_t index){
    auto& g=rt.g;
    if(!rentalNative || world!=rt.site || !world || normalShop() || !g.armed() ||
       (!g.inContract() && g.book->leases.empty() && g.book->previous.empty()))return false;
    auto list=read<Vec>(world+layout.machines);
    if(index==SIZE_MAX || !rowsOf(list,8,index+1))return false;
    auto body=read<Ptr>(list.start+index*8);
    if(!body)return false;
    auto text=read<Str>(body+8);
    char bytes[128];
    if(!text.len || text.len>=sizeof bytes || !copy(bytes,text.data,text.len))return false;
    std::string_view name(bytes,text.len);
    if(rentalIdentifier(name,g.contractNumber,&g.items))return true;
    auto cached=rt.rentalPieces.find(index);
    if(cached!=rt.rentalPieces.end() && cached->second.address==body && cached->second.instance==name)return true;
    // Older deployments may have a different label.
    auto matches=[&](const auto& l){
        if(name==l.instance)return true;
        for(auto& [key,tool]:l.tools)if(name==tool.instance)return true;
        return false;
    };
    for(auto& [id,l]:g.book->leases)if(matches(l))return true;
    for(auto& [id,l]:g.book->previous)if(matches(l))return true;
    return false;
}
using Candidate=bool(*)(Ptr,size_t);
static Candidate oldCandidate[4]{};
template<int N>static bool personalCandidate(Ptr world,size_t index){
    if(!oldCandidate[N](world,index))return false;
    if(!running || !rentalNative)return true;
    try{
        std::lock_guard lock(guard);
        return !leasedPiece(world,index);
    }catch(...){return false;}
}
static Duplicate oldDuplicate=nullptr;
static PaintFor oldPaint=nullptr;
static bool duplicateRental(Ptr world,int slot,Ptr key){
    if(dispatchKey && world==rt.site && key==dispatchKey && rt.g.host)return false;
    return oldDuplicate(world,slot,key);
}
// Immutable read-only views for the native renderer. The game's paint lookup
// reads a model tree and then an area tree. It keeps the pointers after the
// callback, so never lend it a temporary or mutate a player's paint profile.
namespace fleetPaint {
struct Node {uintptr_t black=1;Node *parent=nullptr,*left=nullptr,*right=nullptr;Str key{};};
struct Tree {uintptr_t unused=0,red=0;Node *root=nullptr,*left=nullptr,*right=nullptr;size_t count=0;};
struct Area {Node node;FleetColor rgb{};};
static_assert(sizeof(FleetColor)==3*sizeof(float));
struct Model {Node node;Tree areas;};
static_assert(sizeof(Node)==64 && offsetof(Model,areas)==64 && offsetof(Area,rgb)==64 && offsetof(Tree,root)==16);
struct Paint {
    Tree tree;Model model;
    string key;std::set<string> labels;
    vector<Area> colors;
    Node* fill(size_t lo,size_t hi,Node* parent){
        if(lo==hi)return nullptr;
        auto mid=(lo+hi)/2;auto n=&colors[mid].node;
        n->parent=parent;n->left=fill(lo,mid,n);n->right=fill(mid+1,hi,n);return n;
    }
    explicit Paint(const string& k,const std::set<string>& names,const FleetColor& paint):key(k),labels(names){
        labels.insert("plastics");colors.resize(labels.size());
        model.node.key={key.c_str(),key.size(),{}};
        model.node.parent=reinterpret_cast<Node*>(&tree.red);
        tree.root=tree.left=tree.right=&model.node;tree.count=1;
        size_t j=0;
        for(auto& label:labels){
            auto& area=colors[j++];
            area.node.key={label.c_str(),label.size(),{}};
            area.rgb=paint;
        }
        auto& t=model.areas;
        t.root=fill(0,j,reinterpret_cast<Node*>(&t.red));t.count=j;
        t.left=&colors.front().node;t.right=&colors.back().node;
    }
};
static Vec paintAreas(Str* key){
    __try{return read<Vec>(code<Ptr(*)(Str*)>(layout.rental.areas)(key));}
    __except(EXCEPTION_EXECUTE_HANDLER){return {};}
}
// The renderer assigns a palette immediately before drawing each body.
// Only the exact palette selected for a live rented tool on this render
// thread may override a material. The game sometimes copies the two
// pointers onto the stack, so match the tree, not the address of the pair.
static thread_local const Paint* activeTool=nullptr;
static Ptr toolRGB(Ptr pair){
    const auto* active=activeTool;
    if(!active || !pair || !running || !rentalNative ||
       read<Ptr>(pair)!=Ptr(&active->tree))return 0;
    return Ptr(active->colors.front().rgb.data());
}
using Named=Ptr(*)(Ptr,Ptr,Ptr);
using Surface=Ptr(*)(Ptr,Ptr,Ptr,Ptr);
static Named oldArea=nullptr;
static Surface oldSurface[5]{};
static Ptr namedArea(Ptr item,Ptr name,Ptr pair){
    if(auto rgb=toolRGB(pair))return rgb;
    return oldArea(item,name,pair);
}
template<size_t N> static Ptr surface(Ptr item,Ptr model,Ptr material,Ptr pair){
    if(auto rgb=toolRGB(pair))return rgb;
    return oldSurface[N](item,model,material,pair);
}
template<size_t... I> static auto installSurfaces(auto& install,std::index_sequence<I...>){
    auto& sites=layout.rental.toolSurfaces;
    return std::array{install(sites[I],surface<I>,oldSurface[I])...};
}
static Ptr palette(const string& key,const FleetColor& paint,bool isTool){
    // A model can be on hire from two fleets after a price change.
    // Keep both trees alive and immutable for the renderer.
    static std::map<FleetColor,std::map<string,std::unique_ptr<Paint>>> cache;
    auto& result=cache[paint][key];
    if(!result){
        Str arg{key.c_str(),key.size(),{}};
        Vec rows=paintAreas(&arg);
        std::set<string> names;
        if(rowsOf(rows,112,1) && (rows.end-rows.start)/112<=256)
            for(Ptr row=rows.start;row<rows.end;row+=112){
                auto name=keyOf(row);if(!name.empty())names.insert(name);
            }
        // A bucket may have no station paint page. Keep its native
        // named area in the profile even without the optional draw hooks.
        if(key=="bucket" || key.ends_with("_bucket"))names.insert("bucket");
        result=std::make_unique<Paint>(key,names,paint);
    }
    if(isTool)activeTool=result.get();
    return Ptr(&result->tree);
}
}
static Ptr rentalPaint(Ptr world,size_t index){
    fleetPaint::activeTool=nullptr;
    if(running && rentalNative)try{
        std::lock_guard lock(guard);
        if(rt.site==world && !normalShop() && rt.g.armed()){
            auto m=rt.rentalPieces.find(index);
            if(m!=rt.rentalPieces.end()){
                auto v=read<Vec>(world+layout.machines);
                if(rowsOf(v,8,index+1) && read<Ptr>(v.start+index*8)==m->second.address &&
                   keyOf(m->second.address+8)==m->second.instance){
                    auto& leases=rt.g.book->leases;
                    auto lease=leases.find(m->second.lease);
                    if(lease!=leases.end() && lease->second.company){
                        auto key=siteClass(world,index);
                        if(!key.empty()){
                            const auto& l=lease->second;
                            auto tool=l.tools.find(key);
                            bool issued=tool!=l.tools.end() && !tool->second.instance.empty() &&
                                        tool->second.instance==m->second.instance;
                            return fleetPaint::palette(key,rt.g.fleet.color(*l.company),issued);
                        }
                    }
                }
            }
        }
    }catch(...){}
    return oldPaint(world,index);
}
// Use the member list that native send-back actually consumes. A tool's
// current carrier is a distinct relationship and never a return target.
template<class Visit>
static bool rentalGroup(Ptr world,const SiteRoster& list,size_t index,Visit visit){
    const auto& r=layout.rental;
    Ptr p=0;
    if(!r.groups || !copy(&p,(const void*)(world+r.groups),sizeof p))return false;
    for(unsigned depth=0;p && depth<48;++depth){
        size_t key;
        if(!copy(&key,(const void*)(p+r.groupKey),sizeof key))return false;
        if(key!=index){
            if(!copy(&p,(const void*)(p+(index<key?r.left:r.right)),sizeof p))return false;
            continue;
        }
        Vec children{};
        if(!copy(&children,(const void*)(p+r.members),sizeof children))return false;
        if(children.start==children.end)return true;
        if(!rowsOf(children,sizeof(Ptr),1) || (children.end-children.start)/sizeof(Ptr)>list.n)return false;
        for(auto v=children.start;v<children.end;v+=sizeof(Ptr)){
            size_t slot;
            if(!copy(&slot,(const void*)v,sizeof slot))return false;
            if(slot<list.n && slot!=index && !visit(slot))return false;
        }
        return true;
    }
    return !p;
}
static void bindPieces(Ptr world,const SiteRoster& list,size_t index,uint32_t id){
    auto add=[&](size_t i){
        if(i>=list.n)return;
        if(Ptr p=read<Ptr>(list.machines.start+i*8))rt.rentalPieces[i]={p,id,keyOf(p+8)};
    };
    add(index);
    // A carrier and a detachable tool can have different issuers. An
    // explicitly matched tool or vehicle takes precedence over group
    // membership, in either scan order. Never adopt a separate delivery.
    rentalGroup(world,list,index,[&](size_t i){
        if(!rt.rentalPieces.count(i) && read<Ptr>(list.machines.start+i*8) && !siteHead(world,i))add(i);
        return true;
    });
}
static bool standOff(Ptr world,size_t index){
    __try{code<void(*)(Ptr,size_t)>(layout.rental.stand)(world,index);return true;}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool assignHost(Ptr world,size_t index){
    __try{code<void(*)(Ptr,size_t,int)>(layout.rental.assign)(world,index,0);return true;}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static int findRental(Ptr world,const SiteRoster& list,const string& name,const string& model,bool requireHead=true){
    if(name.empty() || model.empty())return -1;
    for(size_t i=0;i<list.n;++i){
        Ptr m=read<Ptr>(list.machines.start+i*8);
        if(!m || read<uint8_t>(list.states.start+i)!=2 || keyOf(m+8)!=name)continue;
        if(siteClass(world,i)==model && (!requireHead || siteHead(world,i)))return int(i);
    }
    return -1;
}
static bool validRentalRoot(const Vec& machines,const Runtime::RentalRoot& root,const string& name){
    return root.address && !name.empty() && rowsOf(machines,sizeof(Ptr),root.index+1) &&
        read<Ptr>(machines.start+sizeof(Ptr)*root.index)==root.address && keyOf(root.address+8)==name;
}
// A null carrier only means "loose" after verifying both membership and
// a successful read. A missing or stale snapshot is never a loose tool.
static bool currentCarrier(Ptr world,Ptr tool,Ptr& owner){
    if(!layout.tools || !layout.carrier || !tool)return false;
    auto list=read<Vec>(world+layout.tools);
    if(!rowsOf(list,sizeof(Ptr),1))return false;
    for(auto p=list.start;p<list.end;p+=sizeof(Ptr)){
        if(read<Ptr>(p)==tool)return copy(&owner,(const void*)(tool+layout.carrier),sizeof owner);
    }
    return false;
}
// A rental can pick up a tool outside the rental ledger. Confirm the
// carrier against all live tools before labelling its mount empty.
static bool rentalMountEmpty(uint32_t id,const Rental& lease){
    auto root=rt.rentalRoots.find(id);
    SiteRoster list;
    if(!rt.site || !layout.tools || !layout.carrier || root==rt.rentalRoots.end() ||
       !list.load(rt.site) || !validRentalRoot(list.machines,root->second,lease.instance))return false;
    auto tools=read<Vec>(rt.site+layout.tools);
    if(!rowsOf(tools,sizeof(Ptr),0))return false;
    for(auto p=tools.start;p<tools.end;p+=sizeof(Ptr)){
        Ptr tool=0,carrier=0;
        if(!copy(&tool,(const void*)p,sizeof tool))return false;
        if(tool && (!copy(&carrier,(const void*)(tool+layout.carrier),sizeof carrier) ||
                    carrier==root->second.address))return false;
    }
    return true;
}
static ToolLocation rentalToolLocation(uint32_t id,const string& part,const RentalTool& tool){
    auto it=rt.rentalTools.find({id,part});
    auto world=rt.site;
    if(!world || it==rt.rentalTools.end())return {};
    auto& g=rt.g;
    SiteRoster list;
    Ptr carrier=0;
    if(!list.load(world) || !validRentalRoot(list.machines,it->second,tool.instance))return {};
    if(!currentCarrier(world,it->second.address,carrier))return {};
    if(!carrier)return {ToolLocation::Loose,0,{},{}};
    for(size_t i=0;i<list.n;++i){
        if(read<Ptr>(list.machines.start+i*sizeof(Ptr))!=carrier)continue;
        auto key=siteClass(world,i);
        auto model=g.items.find(key);
        auto name=model==g.items.end()?key:model->second.title;
        if(name.empty())name="Machine";
        auto instance=keyOf(carrier+8);
        if(auto hired=g.book->leaseFor(instance))return {ToolLocation::Mounted,hired,name,instance};
        // Spawn identity survives a driver change. Never attribute a tool
        // to the current simulator, to the renter or to an arbitrary buyer.
        if(read<uint8_t>(list.states.start+i)!=2 || rentalIdentifier(instance,g.contractNumber,&g.items))return {ToolLocation::Mounted,0,name,instance};
        auto owners=read<Vec>(world+layout.spawnSteam);
        Id buyer=layout.spawnSteam && rowsOf(owners,sizeof(Id),i+1)?read<Id>(owners.start+i*sizeof(Id)):0;
        if(!buyer && layout.spawnOwner){
            auto slots=read<Vec>(world+layout.spawnOwner);
            int slot=rowsOf(slots,1,i+1)?int(read<uint8_t>(slots.start+i))-1:-1;
            if(slot>=0 && slot<layout.playerSlots && slot<int(g.online.size()))buyer=g.online[slot];
        }
        auto person=g.book->people.find(buyer);
        if(buyer && person!=g.book->people.end() && !person->second.name.empty() && g.book->owns(buyer,key))
            return {ToolLocation::Mounted,0,name+" · "+person->second.name,instance};
        return {ToolLocation::Mounted,0,name,instance};
    }
    return {};
}
static bool rentalVacant(const Rental& lease){
    SiteRoster list;
    if(!rt.site || !list.load(rt.site))return false;
    int i=findRental(rt.site,list,lease.instance,lease.model);
    uint8_t seat=1;
    return i>=0 && copy(&seat,(const void*)(list.seats.start+i),1) && !seat &&
        !(controllingVehicle(rt.site) && read<int>(rt.site+layout.controlledIndex)==i);
}
static bool returnRental(Ptr world,const string& name,const string& model,bool tool=false){
    SiteRoster list;
    if(!list.load(world))return false;
    int index=findRental(world,list,name,model,false);
    if(index<0)return true;
    if(!siteHead(world,index))return false;
    // A mounted rental has its own station delivery. Native removal of
    // that exact tool detaches it from an outside carrier. Never stand off
    // the carrier, transfer its ownership or remove a second delivery.
    if(tool && !layout.rental.detaches)return false;
    if(!rentalGroup(world,list,index,[&](size_t i){
        if(!read<Ptr>(list.machines.start+i*sizeof(Ptr)))return true;
        return !tool && !siteHead(world,i);
    }))return false;
    if((!tool && !standOff(world,index)) || !returnSiteMachine(world,index))return false;
    return list.load(world) && findRental(world,list,name,model,false)<0;
}
static bool returnRentalTools(Ptr world,const RentalTools& tools){
    for(auto& [key,t]:tools){
        // Also cover a restart after native delivery but before ToolPlaced.
        auto name=t.requester?rentalLabel(key,rt.g.contractNumber,t.revision):t.instance;
        if(!name.empty() && !returnRental(world,name,key,true))return false;
    }
    return true;
}
static bool delivery(Ptr world,int slot,const string& model,string& instance,size_t limit,uint32_t dispatchId){
    const auto label=rentalLabel(model,rt.g.contractNumber,dispatchId);
    if(label.empty())return false;
    SiteRoster before;
    if(!before.load(world) || label.size()>=limit)return false;
    // Recover an interrupted placement without creating a second vehicle.
    if(findRental(world,before,label,model)>=0){instance=label;return true;}
    Str k{model.c_str(),model.size(),{}};
    dispatchKey=Ptr(&k);dispatchName=&label;
    auto index=nativeDeliver(world,slot,&k);
    dispatchKey=0;dispatchName=nullptr;
    if(index<0)return false;
    SiteRoster list;
    if(!list.load(world) || size_t(index)>=list.n || siteClass(world,index)!=model)return false;
    instance=vehicleKey(world,index);
    if(instance!=label || !assignHost(world,index) ||
        findRental(world,list,instance,model)!=index){
        if(siteHead(world,index) && standOff(world,index))returnSiteMachine(world,index);
        instance.clear();return false;
    }
    return true;
}
static bool leaseWriting(uint32_t id,bool returned=false){
    auto& g=rt.g;
    auto match=[&](const Record& r){
        if(!returned && (rentalMove(r.kind) || toolMove(r.kind)))return RentalSelection(r.key).id==id;
        return r.request==id && (returned?r.kind==Returned:(r.kind>=Placed && r.kind<=Expire) || toolEvent(r.kind));
    };
    if(g.io && match(g.writing.row))return true;
    for(auto& job:g.todo)if(match(job.row))return true;
    return false;
}
// Both deliveries belong to the host before fitting. Never let a native
// "nearest machine of this class" lookup select a personal or sibling copy.
static bool attachRentalTool(Ptr world,size_t tool,size_t machine){
    const auto& r=layout.rental;
    if(!r.tools() || tool==machine)return false;
    __try{
        using CheckTool=const char*(*)(Ptr,size_t,size_t,bool);
        using Equip=const char*(*)(Ptr,size_t,size_t,bool,int);
        if(code<CheckTool>(r.inspectFit)(world,tool,machine,true))return false;
        return !code<Equip>(r.equip)(world,tool,machine,true,0);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static int rentalTilt(Ptr world,Ptr body){
    const auto& r=layout.rental;
    if(!r.tilt() || !body)return -1;
    __try{
        auto table=read<Ptr>(world+r.armTable);
        auto arm=table?code<Ptr(*)(Ptr,Ptr)>(r.armFor)(table,body):0;
        if(arm)return code<Ptr(*)(Ptr)>(r.tiltState)(arm)?1:0;
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    return -1;
}
static bool setRentalTilt(Ptr world,size_t machine,bool enabled){
    __try{
        code<void(*)(Ptr,size_t,bool)>(layout.rental.requestTilt)(world,machine,enabled);
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
// The game requests a tailgate change by roster slot. Check the exact
// delivery on the following tick before starting the rental clock.
static int rentalGateState(Ptr body){
    const auto& r=layout.rental;
    if(!r.gate() || !body)return -1;
    __try{
        auto table=read<Ptr>(body);
        if(!table)return -1;
        auto supported=read<Ptr>(table+r.gateSupported)-Ptr(api->game);
        auto fitted=read<Ptr>(table+r.gateState)-Ptr(api->game);
        if(supported>UINT32_MAX || fitted>UINT32_MAX || !r.methods.contains(U(supported)) ||
           !r.methods.contains(U(fitted)) || !code<bool(*)(Ptr)>(U(supported))(body))return -1;
        return code<bool(*)(Ptr)>(U(fitted))(body)?1:0;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
static bool requestRentalGate(Ptr world,size_t slot,bool on){
    __try{
        code<void(*)(Ptr,size_t,bool)>(layout.rental.requestGate)(world,slot,on);
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void dispatch(Ptr world,uint32_t id,const Rental& lease){
    auto& g=rt.g;
    if(g.todo.size()>=126)return;
    Record r;r.kind=Restock;r.request=id;r.user=g.rentalClock;r.money=lease.left(g.rentalClock);
    auto machine=rentalLabel(lease.model,g.contractNumber,lease.dispatchId);
    auto extra=lease.part.empty()?string{}:rentalLabel(lease.part,g.contractNumber,lease.dispatchId);
    auto [it,first]=rt.fitting.try_emplace(id,Runtime::Fitting{g.rentalClock});
    auto& stage=it->second;
    if(!r.money)stage.failed=true;
    else if(first){
        auto at=std::find(g.online.begin(),g.online.end(),lease.operatorId);
        int slot=int(at-g.online.begin());
        string spawned;
        stage.failed=!g.availableMachine(lease) || at==g.online.end() || (slot && identity(world,slot)!=lease.operatorId) ||
            !lease.allows(lease.part) ||
            (lease.gate>=0 && (lease.model!="hauler" || !layout.rental.gate())) ||
            (!lease.part.empty() && (!layout.rental.tools() || !layout.rental.detaches || !g.toolAvailable(lease.model,lease.part))) ||
            (lease.tilt && (!layout.rental.tilt() || !lease.options.count("tiltrotator"))) ||
            !delivery(world,slot,lease.model,spawned,sizeof r.key,lease.dispatchId) ||
            (!extra.empty() && !delivery(world,slot,lease.part,spawned,sizeof r.name,lease.dispatchId));
    }
    if(!stage.failed && lease.gate>=0){
        uint32_t elapsed=g.rentalClock-stage.start;
        if(!elapsed)return;
        SiteRoster list;
        int m=list.load(world)?findRental(world,list,machine,lease.model):-1;
        auto state=m<0?-1:rentalGateState(read<Ptr>(list.machines.start+size_t(m)*sizeof(Ptr)));
        if(state!=lease.gate){
            if(state>=0 && elapsed<3*rentalHz){
                if(stage.requestedGate)return;
                if(requestRentalGate(world,m,lease.gate==1)){stage.requestedGate=true;return;}
            }
            stage.failed=true;
        }
    }
    if(!stage.failed && !extra.empty()){
        // Like a normal station order, fit on the next simulation tick.
        // Re-read the roster after delivery. Both vectors may have moved.
        uint32_t elapsed=g.rentalClock-stage.start;
        if(!elapsed)return;
        SiteRoster list;
        bool loaded=list.load(world);
        int m=loaded?findRental(world,list,machine,lease.model):-1;
        int a=loaded?findRental(world,list,extra,lease.part):-1;
        stage.failed=m<0 || a<0 || m==a;
        if(!stage.failed && lease.model=="excavator" && (lease.tilt || layout.rental.tilt())){
            int tilt=rentalTilt(world,read<Ptr>(list.machines.start+size_t(m)*8));
            if(tilt!=int(lease.tilt)){
                if(tilt>=0 && elapsed<3*rentalHz){
                    if(stage.requestedTilt)return;
                    if(setRentalTilt(world,m,lease.tilt)){stage.requestedTilt=true;return;}
                }
                stage.failed=true;
            }
        }
        if(!stage.failed && !attachRentalTool(world,a,m))stage.failed=true;
    }
    if(stage.failed){
        // Retry cleanup if the engine has not yet released either piece.
        if(!returnRental(world,machine,lease.model) ||
           (!extra.empty() && !returnRental(world,extra,lease.part,true)))return;
        if(!r.money)r.kind=Expire;
        else g.tell("Station could not deliver the selected setup. The rental is ready to retry.");
        eventLog("RENTAL_RETRY id=%u model=%s tool=%s",id,lease.model.c_str(),lease.part.c_str());
    }else{
        r.kind=Placed;r.user=g.rentalClock;put(r.key,machine);put(r.name,extra);
        eventLog("RENTAL_READY id=%u model=%s tool=%s tilt=%d gate=%d",id,lease.model.c_str(),lease.part.c_str(),int(lease.tilt),lease.gate);
    }
    rt.fitting.erase(it);
    if(!g.enqueue(r))g.fault();
}
// Deliver only the selected tool, without running the vehicle fitting path.
// A retry reuses the same native label and does not start a new lease.
static void dispatchLooseTool(Ptr world,uint32_t id,const Rental& l,const string& key,const RentalTool& t){
    auto& g=rt.g;
    if(g.todo.size()>=126)return;
    auto player=std::find(g.online.begin(),g.online.end(),t.requester);
    int slot=int(player-g.online.begin());
    Record r;r.kind=ToolFailed;r.request=id;r.user=t.revision;put(r.key,key);
    string instance;
    auto expected=rentalLabel(key,g.contractNumber,t.revision);
    SiteRoster list;
    if(!list.load(world))return;
    if(findRental(world,list,expected,key,false)>=0)instance=expected;
    else if(player!=g.online.end() && (!slot || identity(world,slot)==t.requester) &&
            layout.rental.detaches && (l.standalone?g.looseToolAvailable(key):g.toolAvailable(l.model,key)))
        delivery(world,slot,key,instance,sizeof r.name,t.revision);
    if(!instance.empty() && instance==expected && put(r.name,instance)){
        r.kind=ToolPlaced;
        if(l.standalone && !l.counting())r.money=g.rentalClock;
    }
    else g.tell("The attachment could not be delivered. Try Spawn again.");
    if(!g.enqueue(r))g.fault();
}
static void rentalTick(Ptr world){
    auto& g=rt.g;auto& b=*g.book;
    g.drivenLease=0;
    if(!g.rentalSupported || !g.ready() || normalShop() || !b.stage || !g.armed()){
        rt.clearRentalRoster();return;
    }
    g.localClock=read<U>(world+layout.rental.clock);
    g.rentalClock=g.localClock+(g.host?0:g.clockOffset);
    if(b.leases.empty() && b.previous.empty()){rt.clearRentalRoster();rt.fitting.clear();return;}
    for(auto it=rt.fitting.begin();it!=rt.fitting.end();){
        auto l=b.leases.find(it->first);
        if(l==b.leases.end() || !l->second.pending)it=rt.fitting.erase(it);
        else ++it;
    }
    // A tool awaiting a safe return must not stall the entire fleet.
    std::set<uint32_t> waiting;
    if(g.host && g.accepting()){
        for(auto& [id,prev]:b.previous){
            if(prev.stamp!=b.maps[b.stage-1].stamp)continue;
            waiting.insert(prev.lease);
            if(leaseWriting(id,true))continue;
            Record r;r.kind=Returned;r.request=id;
            // Recheck after the disk write, just before the native return.
            // Expiry and whole-machine returns still reclaim their own tools.
            auto active=b.leases.find(prev.lease);
            if(prev.model.empty() && prev.instance.empty() && prev.tools.size()==1 && active!=b.leases.end() &&
               active->second.left(g.rentalClock)){
                auto& [part,old]=*prev.tools.begin();
                SiteRoster roster;
                if(!roster.load(world))continue;
                auto index=findRental(world,roster,old.instance,part,false);
                if(index>=0){
                    Ptr carrier=0;
                    auto ptr=read<Ptr>(roster.machines.start+index*sizeof(Ptr));
                    if(!currentCarrier(world,ptr,carrier) || carrier){
                        auto t=active->second.tools.find(part);
                        if(t==active->second.tools.end() || !t->second.instance.empty())continue;
                        r.user=t->second.revision;put(r.key,part);
                        if(!g.enqueue(r))g.fault();
                        return;
                    }
                }
            }
            if(returnRentalTools(world,prev.tools) &&
               (prev.instance.empty() || returnRental(world,prev.instance,prev.model))){
                g.enqueue(r);return;
            }
        }
    }
    // A reload can reorder the roster. Resolve by native name + class once,
    // then validate the object pointer on subsequent frames.
    SiteRoster list;
    if(!list.load(world))return;
    bool rescan=rt.rentalRevision!=b.journal.size() || rt.rentalRoster!=list.machines.start ||
                g.rentalClock-rt.rentalScan>=rentalHz;
    if(rescan){
        rt.clearRentalRoster();rt.rentalRevision=b.journal.size();
        rt.rentalRoster=list.machines.start;rt.rentalScan=g.rentalClock;
    }
    for(auto& [id,l]:b.leases){
        if(l.pending){
            if(g.host && !waiting.count(id) && !leaseWriting(id)){dispatch(world,id,l);return;}
            continue;
        }
        if(l.standalone){
            // A station hire has no vehicle root. Track only the tool, even
            // while it is mounted on somebody else's machine.
            const auto& t=l.tools.at(l.model);
            if(rescan && !t.instance.empty()){
                int j=findRental(world,list,t.instance,l.model,false);
                if(j>=0){
                    auto slot=size_t(j);
                    rt.rentalTools.emplace(std::make_pair(id,l.model),Runtime::RentalRoot{slot,read<Ptr>(list.machines.start+slot*sizeof(Ptr))});
                    bindPieces(world,list,slot,id);
                }
            }
            if(!g.host || leaseWriting(id) || waiting.count(id))continue;
            auto left=l.left(g.rentalClock);
            if(!left){
                if(!returnRentalTools(world,l.tools))continue;
                Record r;r.kind=Expire;r.request=id;r.user=g.rentalClock;g.enqueue(r);
                rt.clearRentalRoster();return;
            }
            if(t.requester){dispatchLooseTool(world,id,l,l.model,t);return;}
        }
        if(l.instance.empty()){
            // A voluntary Despawn keeps burning simulation time in the yard.
            // No roster entry is required to expire or checkpoint that copy.
            if(g.host && l.offsiteClock && !leaseWriting(id)){
                Record r;r.request=id;r.user=g.rentalClock;r.money=l.left(g.rentalClock);
                if(r.money && g.rentalClock-l.anchor<60*rentalHz)continue;
                r.kind=r.money?Checkpoint:Expire;g.enqueue(r);
            }
            continue;
        }
        if(rescan){
            int ix=findRental(world,list,l.instance,l.model);
            if(ix>=0){
                auto slot=size_t(ix);
                rt.rentalRoots.emplace(id,Runtime::RentalRoot{slot,read<Ptr>(list.machines.start+slot*sizeof(Ptr))});
                bindPieces(world,list,slot,id);
                rt.missingLease.erase(id);
            }else rt.missingLease.try_emplace(id,g.rentalClock);
            for(auto& [key,t]:l.tools)if(!t.instance.empty()){
                int j=findRental(world,list,t.instance,key,false);
                if(j>=0){
                    auto slot=size_t(j);
                    rt.rentalTools.emplace(std::make_pair(id,key),Runtime::RentalRoot{slot,read<Ptr>(list.machines.start+slot*sizeof(Ptr))});
                    bindPieces(world,list,slot,id);
                }
            }
        }
        if(!g.host || leaseWriting(id))continue;
        auto left=l.left(g.rentalClock);
        Record r;r.request=id;r.user=g.rentalClock;r.money=left;
        if(!left){
            if(!returnRentalTools(world,l.tools) ||
               !returnRental(world,l.instance,l.model))continue;
            r.kind=Expire;g.enqueue(r);
            eventLog("RENTAL_EXPIRED id=%u model=%s",id,l.model.c_str());
            rt.clearRentalRoster();
            return;
        }
        if(!waiting.count(id) && !rt.missingLease.count(id))for(auto& [key,t]:l.tools)if(t.requester){
            dispatchLooseTool(world,id,l,key,t);return;
        }
        if(rt.missingLease.count(id)){
            if(g.rentalClock-rt.missingLease.at(id)>=2*rentalHz){
                if(!returnRentalTools(world,l.tools))continue;
                r.kind=Restock;r.money=l.ticks;g.enqueue(r);rt.missingLease.erase(id);
            }
        }else if(g.rentalClock-l.anchor>=60*rentalHz){
            // Rebase after loading an older map tick. Never charge wall time.
            r.kind=Checkpoint;g.enqueue(r);
        }
    }
    int index=controllingVehicle(world)?read<int>(world+layout.controlledIndex):-1;
    auto it=rt.rentalPieces.find(size_t(index));
    if(index>=0 && size_t(index)<list.n && it!=rt.rentalPieces.end() &&
       read<Ptr>(list.machines.start+size_t(index)*8)==it->second.address)g.drivenLease=it->second.lease;
}
static void saveRentalTimes(bool exit){
    auto& g=rt.g;
    if(!g.host || g.failure || !g.rentalSupported || !g.loaded || !g.book->stage ||
       !g.armed())return;
    // Leave the ordinary register's asynchronous close intact. Wait only
    // for pending rental work, with a bounded wait on a slow disk.
    if(g.book->leases.empty() && (!exit || std::none_of(g.todo.begin(),g.todo.end(),
        [](const Task& t){return rentalRequest(t.row.kind);})))return;
    const auto deadline=GetTickCount64()+3000;
    auto drain=[&](){
        while(!g.failure && (g.io || !g.todo.empty())){
            if(g.io && !g.io->done.load()){
#ifdef _WIN32
                if(GetTickCount64()<deadline){Sleep(1);continue;}
#endif
                eventLog("RENTAL_SAVE_PENDING revision=%zu",g.book->journal.size());
                return false;
            }
            g.advance([](int,const Record&){return false;});
        }
        return !g.failure;
    };
    if(exit && !drain())return;
    for(auto& [id,l]:g.book->leases){
        if(!l.counting() || leaseWriting(id))continue;
        auto left=l.left(g.rentalClock);
        if(!left || left==l.ticks)continue;
        Record r;r.kind=Checkpoint;r.request=id;r.user=g.rentalClock;r.money=left;
        g.enqueue(r);
    }
    if(exit)drain();
}
