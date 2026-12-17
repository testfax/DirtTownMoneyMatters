#pragma once
// Called on the host's simulation thread after a numbered contract attaches.
// A machine's name is a mission identifier. Its class comes from Dirt Town,
// including when the map author gave it an unrelated name.
struct SiteEquipment {
    size_t slot;
    Ptr machine;
    string name,model;
    bool alwaysRemove;
};
struct SiteSweep {
    vector<SiteEquipment> pending;
    Id next=0;
    bool captured=false;
};

struct JobMachines {
    std::set<string> names,every;
};
static bool alwaysRemoveVehicle(const Item& item){
    if(item.group!=Category::Vehicles)return false;
    if(item.key=="dozer" || item.key=="excavator" || item.key=="hauler")return true;
    if(!item.modded)return false;
    const auto label=ui::lower(item.key+" "+item.title);
    return label.find("dozer")!=string::npos || label.find("excavator")!=string::npos ||
           label.find("articulated hauler")!=string::npos || label.find("articulated_hauler")!=string::npos;
}
static bool ordinaryEquipment(const Item& item){
    if(item.group!=Category::Vehicles && item.group!=Category::Trailers)return false;
    if(item.key=="truck" || item.key=="forward_station" || item.key=="feeder" ||
       item.key=="wheeled_crusher" || item.key=="screener")return false;
    // Processing machinery can register as a vehicle or towable. Include
    // add-ons that use either spelling of "conveyor".
    const auto label=ui::lower(item.key+" "+item.title);
    for(auto word:{"conveyor","conveyer","crusher","screener","feeder"})
        if(label.find(word)!=string::npos)return false;
    return true;
}
static Ptr siteModel(Ptr world,size_t index){
    __try{return code<Ptr(*)(Ptr,size_t)>(layout.fleet.model)(world,index);}
    __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static string siteClass(Ptr world,size_t index){
    auto key=siteModel(world,index);
    return key?keyOf(key):string{};
}
static bool siteHead(Ptr world,size_t index){
    __try{return code<bool(*)(Ptr,size_t)>(layout.fleet.head)(world,index);}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool canReturnSiteMachine(Ptr world,size_t index){
    __try{
        // Only the head of a native group can be removed. The second
        // call rejects occupied, carried or unsafe groups, including a
        // machine whose original bucket is lying detached on the ground.
        return siteHead(world,index) &&
               !code<Ptr(*)(Ptr,size_t)>(layout.fleet.check)(world,index);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool returnSiteMachine(Ptr world,size_t index){
    __try{
        code<void(*)(Ptr,size_t)>(layout.fleet.sendBack)(world,index);
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}

struct SiteRoster {
    Vec machines{},specs{},states{},seats{},sims{};
    size_t n=0;
    bool load(Ptr world){
        machines=read<Vec>(world+layout.machines);
        if(!rowsOf(machines,sizeof(Ptr),1))return false;
        n=(machines.end-machines.start)/sizeof(Ptr);
        specs=read<Vec>(world+layout.fleet.descriptors);
        states=read<Vec>(world+layout.spawnState);
        seats=read<Vec>(world+layout.occupied);
        sims=read<Vec>(world+layout.simulators);
        return rowsOf(specs,sizeof(Ptr),n) && rowsOf(states,1,n) &&
               rowsOf(seats,1,n) && rowsOf(sims,sizeof(int),n);
    }
    Ptr placed(size_t i)const{
        // Native site ownership is state 0. Never operate on a personal
        // spawn or infer ownership from a missing player / Steam ID.
        uint8_t state=255;
        if(i>=n || !copy(&state,(const void*)(states.start+i),1) || state!=0 ||
           !read<Ptr>(specs.start+i*sizeof(Ptr)))return 0;
        return read<Ptr>(machines.start+i*sizeof(Ptr));
    }
};
