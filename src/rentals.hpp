// Included inside money, after Catalog. Contract-wide assets are independent
// of purchase ownership and Forward Funds. The journal serial is the lease ID.
// A hire's journal serial is unique across every model, map and provider
// in this contract. Dispatch IDs and roster indexes can change on pickup.
inline string rentalNumber(uint32_t id){return "#"+std::to_string(id);}
constexpr uint32_t rentalTerm=defaultRentalSeconds*rentalHz;
inline bool toolMove(Kind k){return k==ToolDespawn || k==ToolRespawn;}
inline bool toolEvent(Kind k){return k==ToolPlaced || k==ToolFailed;}
inline bool rentalMove(Kind k){return k==RentalRespawn || k==RentalDespawn;}
// A free Despawn records the authoritative map tick. An untagged
// Despawn written before 0.2.44 still replays as paused.
inline bool yardTick(const Record& r,uint32_t& at){
    std::string_view name=r.name;
    uint64_t value=0;
    if(r.kind!=RentalDespawn || !name.starts_with("clock ") ||
       !whole(name.substr(6),UINT32_MAX,value))return false;
    at=uint32_t(value);return true;
}
inline bool paidMove(const Record& r){return rentalMove(r.kind) && !strncmp(r.name,"rescue ",7);}
inline bool rentalRequest(Kind k){return k==Deposit || k==Hire || k==HireLoose || k==HirePart || k==Dispatch || rentalMove(k) || toolMove(k);}
// Dirt Town and Gauges derive the class by stripping ONE numeric suffix.
// Fixed widths keep separate contracts and dispatches unambiguous.
inline string rentalLabel(const string& model,unsigned contract,uint32_t serial){
    if(contract<10000 || contract>99999 || !serial || serial>capacity)return {};
    char suffix[24];snprintf(suffix,sizeof suffix,"_9%05u%07u",contract,serial);
    return model+suffix;
}
// A fixed fleet has priority over the price bands. Stable company IDs are
// also saved on banded hires so a price change cannot move a paid rental.
struct RentalMachine {
    std::string_view key;
    std::span<const std::string_view> parts{};
    std::string_view included{};
    constexpr bool fits(std::string_view part)const{
        if(!included.empty() && part==included)return true;
        return std::find(parts.begin(),parts.end(),part)!=parts.end();
    }
};
using FleetColor=std::array<float,3>;
struct RentalCompany {
    const char *id,*tab,*name,*footer;
    std::span<const RentalMachine> fleet;
    int minimum=-1,exclusiveEnd=-1;
    FleetColor paint{.170f,.650f,.630f};
    constexpr bool byPrice()const{return minimum>=0;}
    constexpr bool empty()const{return !byPrice() && fleet.empty();}
    constexpr bool covers(Cash price,Cash limit)const{
        return byPrice() && price>0 && price<=limit &&
               price*100>=minimum*limit && price*100<exclusiveEnd*limit;
    }
    constexpr const RentalMachine* machine(std::string_view key)const{
        for(auto& m:fleet)if(m.key==key)return &m;
        return nullptr;
    }
    constexpr const RentalMachine* forPart(std::string_view part)const{
        for(auto& m:fleet)if(m.fits(part))return &m;
        return nullptr;
    }
    constexpr bool offers(Category group,std::string_view key)const{
        return (group==Category::Vehicles && machine(key)) ||
               (group==Category::Attachments && forPart(key));
    }
};
// These IDs are the superset for contract replay. The live station also
// checks Dirt Town's compatibility predicate for this model on this build.
inline constexpr std::string_view excavatorExtras[]={"breaker","rock_claw","planing_bucket","rock_bucket","tiltrotator"};
inline constexpr std::string_view loaderExtras[]={"bucket","loader_planing_bucket","loader_rock_bucket","plow","flipper","forks","jib"};
inline constexpr RentalMachine ironhornFleet[]={
    {"hauler"},{"large_loader",loaderExtras,"large_bucket"},{"compactor"},{"excavator",excavatorExtras,"excavator_bucket"},{"dozer"}
};
inline constexpr RentalCompany rentalCompanies[]={
    {"ironhorn","IRONHORN","Ironhorn Earthmoving & Civil, LLC",
     "Vehicle Rental Contracts   /   Moving mountains on schedule.",ironhornFleet},
    {"blackridge","BLACKRIDGE","Blackridge Construction",
     "Vehicle Rental Contracts   /   Built on Solid Ground.",{},0,35,{.950f,.900f,.180f}},
    {"redstone","REDSTONE","Redstone Heavy Industries",
     "Vehicle Rental Contracts   /   Heavy Iron. Hard Work.",{},35,66,{.910f,.000f,.000f}},
    {"gravel_creek","GRAVEL CREEK","Gravel Creek Excavating",
     "Vehicle Rental Contracts   /   We Dig What Others Won’t.",{},66,101,{.790f,.790f,.770f}},
    {"hired_gun","HIRED GUN","Hired Gun Earthworks","We Finish What Others Start.",{}}
};
// One palette per session. The loader owns the local INI, and joining a
// host must never change the colors used when hosting a subsequent game.
struct FleetPalette {
    std::array<FleetColor,std::size(rentalCompanies)> rgb{};
    constexpr FleetPalette(){
        for(size_t i=0;i<rgb.size();++i)rgb[i]=rentalCompanies[i].paint;
    }
    bool operator==(const FleetPalette&)const=default;
    const FleetColor& color(const RentalCompany& c)const{
        for(size_t i=0;i<rgb.size();++i)if(&c==&rentalCompanies[i])return rgb[i];
        return c.paint;
    }
    static std::string_view trim(std::string_view v){
        auto begin=v.find_first_not_of(" \t\r\n");
        if(begin==v.npos)return {};
        return v.substr(begin,v.find_last_not_of(" \t\r\n")-begin+1);
    }
    // Use the same precision for the renderer and the network copy.
    static constexpr unsigned units=100000;
    bool set(size_t i,std::string_view text){
        if(i>=rgb.size())return false;
        text=trim(text);
        if(text.starts_with('[') && text.ends_with(']'))text=text.substr(1,text.size()-2);
        FleetColor value{};
        for(size_t ch=0;ch<value.size();++ch){
            auto comma=text.find(',');
            if((comma==text.npos)!=(ch==value.size()-1))return false;
            auto part=trim(text.substr(0,comma));
            if(part.empty())return false;
            double channel=0;
            auto end=part.data()+part.size();
            auto read=std::from_chars(part.data(),end,channel,std::chars_format::fixed);
            if(read.ec!=std::errc{} || read.ptr!=end || !(channel>=0 && channel<=1))return false;
            value[ch]=float(std::round(channel*units)/units);
            if(comma!=text.npos)text.remove_prefix(comma+1);
        }
        rgb[i]=value;
        return true;
    }
    // Six decimal digits per channel fit in the existing State key.
    // The original handshake and version mismatch packets stay unchanged.
    string suffix()const{
        if(*this==FleetPalette{})return {};
        string out="#";
        for(const auto& color:rgb)for(float channel:color){
            char digits[7];
            snprintf(digits,sizeof digits,"%06u",unsigned(std::round(channel*units)));
            out+=digits;
        }
        return out;
    }
    bool decode(std::string_view text){
        if(text.size()!=rgb.size()*18)return false;
        FleetPalette parsed;
        for(auto& color:parsed.rgb)for(auto& channel:color){
            uint64_t n;
            if(!whole(text.substr(0,6),units,n))return false;
            channel=float(n)/units;
            text.remove_prefix(6);
        }
        *this=parsed;
        return true;
    }
};
inline FleetPalette localFleet;
inline constexpr const RentalCompany* rentalProvider(std::string_view key){
    for(auto& c:rentalCompanies)if(c.machine(key))return &c;
    return nullptr;
}
inline bool rentalModel(std::string_view key){return rentalProvider(key)!=nullptr;}
inline bool rentalPart(std::string_view model,std::string_view part){
    auto provider=rentalProvider(model);
    return provider && provider->machine(model)->fits(part);
}
inline std::string_view standardTool(std::string_view model){
    auto provider=rentalProvider(model);
    return provider?provider->machine(model)->included:std::string_view{};
}
// Leave room in the ledger for the dispatch suffix and the longest
// lease number on a return. Tool labels must also fit Placed.name.
inline bool rentalKeyFits(std::string_view key,bool tool=false){
    return !key.empty() && key.size()<=(tool?49u:105u) && key!="forward_station" &&
        key.find_first_of("/+\\")==key.npos && key.find(char(0))==key.npos;
}
inline const RentalCompany* bandCompany(Cash price,Cash limit){
    for(auto& company:rentalCompanies)if(company.covers(price,limit))return &company;
    return nullptr;
}
// Ironhorn keeps its original 's<seconds>' record. Other companies add
// their stable ID to that tag, independently of the installed catalog.
inline const RentalCompany* issuer(const Record& r){
    std::string_view tag=r.name;
    auto slash=tag.find('/');
    if(termSeconds(tag.substr(0,slash),true)<=0)return nullptr;
    if(slash==tag.npos)return rentalProvider(r.key);
    if(!slash || rentalModel(r.key) || !rentalKeyFits(r.key))return nullptr;
    for(auto& c:rentalCompanies)if(c.byPrice() && tag.substr(slash+1)==c.id)return &c;
    return nullptr;
}
struct LooseOrder {
    const RentalCompany* company=nullptr;
    string key;
    explicit LooseOrder(std::string_view order){
        auto slash=order.find('/');
        if(slash==order.npos || !rentalKeyFits(order.substr(slash+1),true))return;
        key=order.substr(slash+1);
        if(key=="tiltrotator" || rentalModel(key))return;
        for(auto& c:rentalCompanies)if(order.substr(0,slash)==c.id && (c.byPrice() || c.forPart(key))){
            company=&c;break;
        }
    }
};
// A guest may receive a native spawn before the host's next ledger page.
// Recognize only the reserved company model and exact dispatch format.
inline bool rentalIdentifier(std::string_view name,unsigned contract,const Catalog* catalog=nullptr,std::string_view expected={}){
    auto split=name.rfind('_');
    if(split==name.npos || name.size()-split!=14 || name[split+1]!='9')return false;
    unsigned job=0,serial=0;
    for(char digit:name.substr(split+2)){
        if(digit<'0' || digit>'9')return false;
    }
    for(char digit:name.substr(split+2,5))job=job*10+digit-'0';
    for(char digit:name.substr(split+7))serial=serial*10+digit-'0';
    if(job<10000 || (contract && job!=contract) || !serial || serial>capacity)return false;
    auto model=name.substr(0,split);
    if(!expected.empty())return model==expected;
    for(auto& c:rentalCompanies)if(c.machine(model) || c.forPart(model))return true;
    if(!catalog || !rentalKeyFits(model))return false;
    auto i=catalog->find(string(model));
    return i!=catalog->end() && (i->second.autoPriced() || i->second.group==Category::Attachments);
}
inline Cash hireRate(Cash base,unsigned players,bool extra){
    if(base<=0 || base>sourcePriceLimit || !players || players>64)return 0;
    // One rounding operation to the nearest cent, after both factors.
    return std::max<Cash>(1,(base*(50+5*(players-1))*(extra?75:100)+5000)/10000);
}
// A tool has a stable hire number, but a fresh deployment revision
// after each move. A late click cannot recall a replacement.
struct RentalTool {
    string instance;
    uint32_t revision=0;
    Id requester=0;
    string actionKey(uint32_t id,const string& part)const{
        return std::to_string(id)+"/"+part+"/"+std::to_string(revision);
    }
};
using RentalTools=std::map<string,RentalTool>;
// A missing carrier read is not evidence that a tool is on the ground.
struct ToolLocation {
    enum State {Unknown,Loose,Mounted} state=Unknown;
    uint32_t lease=0;
    string machine,instance;
};
struct Rental {
    string model,instance,part;
    const RentalCompany* company=&rentalCompanies[0];
    RentalTools tools;
    bool movingTool()const{
        for(auto& [key,t]:tools)if(t.requester)return true;
        return false;
    }
    // Replay reconstructs the number from the original HirePart row.
    std::map<string,uint32_t> options;
    string toolNumber(uint32_t id,const string& key)const{
        if(standalone && key==model)return rentalNumber(id);
        auto hire=options.find(key);
        if(hire!=options.end())return rentalNumber(hire->second);
        // Included tools have no separate purchase record.
        return !key.empty() && key==standardTool(model)?rentalNumber(id)+"-A":string{};
    }
    uint32_t ticks=rentalTerm,anchor=0;
    Id operatorId=0;
    uint32_t dispatchId=0;
    bool pending=false,tilt=false,offsiteClock=false,standalone=false;
    int gate=-1; // -1 preserves the game default for orders without a gate choice.
    bool counting()const{return offsiteClock || !instance.empty();}
    bool allows(std::string_view tool)const{
        if(tool.empty())return standardTool(model).empty();
        return tool!="tiltrotator" && (company->byPrice() || rentalPart(model,tool)) &&
            (tool==standardTool(model) || options.count(string(tool)));
    }
    bool ready()const{return !standalone && instance.empty() && !pending;}
    void store(){
        instance.clear();tools.clear();part.clear();tilt=pending=offsiteClock=false;anchor=0;
        if(standalone)tools[model]={{},dispatchId,0};
    }
    uint32_t left(uint32_t clock)const{
        if(!counting())return ticks;
        uint32_t elapsed=clock-anchor;
        return elapsed>0x7fffffffU?ticks:elapsed>=ticks?0:ticks-elapsed;
    }
};
struct RentalSelection {
    uint32_t id=0;
    string part;
    bool tilt=false;
    int gate=-1;
    explicit RentalSelection(std::string_view text){
        auto slash=text.find('/');
        if(!slash || slash==text.npos || slash>7 || text[0]=='0')return;
        uint32_t n=0;
        for(char c:text.substr(0,slash)){if(c<'0'||c>'9')return;n=n*10+c-'0';}
        id=n;part=text.substr(slash+1);
        if(part=="+tailgate" || part=="+no-tailgate"){
            gate=part=="+tailgate";part.clear();return;
        }
        // The tiltrotator goes on the dipper arm independently of its tool.
        constexpr std::string_view suffix="+tiltrotator";
        if(part.ends_with(suffix)){tilt=true;part.resize(part.size()-suffix.size());}
    }
};
struct Rentals {
    Cash pool=0;
    // One row per Steam ID, rebuilt from the journal on load and guest join.
    // A rescue never reduces the player's contributions or frees deposit
    // headroom. Equipment charges affect the available pool alone.
    struct PoolEntry {
        Cash gains=0,losses=0;
        bool operator==(const PoolEntry&)const=default;
    };
    std::map<Id,PoolEntry> poolActivity;
    void chargeRentalRescue(Id driver){
        pool-=rescueFee;
        poolActivity[driver].losses-=rescueFee;
    }
    std::map<uint32_t,Rental> leases;
    struct Previous {string stamp,model,instance;RentalTools tools;uint32_t lease;};
    std::map<uint32_t,Previous> previous;
    bool returningTool(uint32_t id,const string& stamp)const{
        for(auto& [seq,p]:previous)
            if(p.lease==id && p.instance.empty() && p.stamp==stamp)return true;
        return false;
    }
    void retire(uint32_t id,const string& stamp,const Rental& r){
        auto seq=++lastReturn;
        if(!r.instance.empty() || (r.standalone && !r.tools.at(r.model).instance.empty()))
            previous[seq]={stamp,r.model,r.instance,r.tools,id};
    }
    void transfer(const string& stamp){
        for(auto& [id,r]:leases){
            // One record can transfer multiple vehicles. Keep independent IDs
            // in the retired map, keyed by a monotonic journal-independent index.
            retire(id,stamp,r);r.store();
        }
    }
    uint32_t lastReturn=0;
    size_t quantity(const string& model,const RentalCompany* provider=nullptr)const{
        size_t n=0;
        for(auto& [id,r]:leases)if(r.model==model && (!provider || provider==r.company))++n;
        return n;
    }
    // Bind a request to one deployment, not just a lease or machine type.
    // A delayed second click must never recall the replacement vehicle.
    const Rental* deployed(std::string_view key)const{
        RentalSelection s(key);
        auto i=leases.find(s.id);
        if(i==leases.end() || s.tilt || s.part.empty() || i->second.pending ||
           i->second.instance!=s.part)return nullptr;
        return &i->second;
    }
    uint32_t leaseFor(std::string_view instance)const{
        if(!instance.empty())for(auto& [id,l]:leases)
            if(!l.pending && l.instance==instance)return id;
        return 0;
    }
    const Rental* toolTarget(const Record& row)const{
        RentalSelection s(row.key);
        auto p=leases.find(s.id);
        if(!toolMove(row.kind) || p==leases.end() || row.money || s.tilt)return nullptr;
        auto& l=p->second;
        if((l.instance.empty() && !l.standalone) || l.pending || l.movingTool())return nullptr;
        auto key=s.part.substr(0,s.part.find('/'));
        auto tool=l.tools.find(key);
        if(tool==l.tools.end() || tool->second.actionKey(s.id,key)!=row.key ||
           (row.kind==ToolDespawn && tool->second.instance.empty()))return nullptr;
        return &l;
    }
    bool validAction(const Record& r)const{
        if(!r.user || !r.request || (r.kind!=Hire && r.kind!=HireLoose && !rentalMove(r.kind) && r.name[0]))return false;
        if(r.kind==Deposit){
            auto it=poolActivity.find(r.user);
            return !strcmp(r.key,"pool") && r.money>0 && validBalance(pool+r.money) &&
                (it==poolActivity.end() || validCash(it->second.gains+r.money));
        }
        if(toolMove(r.kind))return toolTarget(r)!=nullptr;
        if(rentalMove(r.kind)){
            auto l=deployed(r.key);
            // The host fills in the remaining simulation ticks at commit.
            return l && !l->movingTool() && r.money>0 && r.money<=l->ticks;
        }
        if(r.money>0 && r.money>pool)return false;
        if(r.kind==HireLoose)return !leases.count(r.serial) && LooseOrder(r.key).company &&
            r.name[0] && termSeconds(r.name,true)>0;
        if(r.kind==Hire)return !leases.count(r.serial) && r.money>0 && issuer(r);
        RentalSelection s(r.key);
        auto it=leases.find(s.id);
        if(it==leases.end() || !it->second.ready())return false;
        auto& lease=it->second;
        if(r.kind==HirePart){
            bool valid=lease.company->byPrice() ? (rentalKeyFits(s.part,true) && s.part!="tiltrotator" && s.part!=lease.model)
                                                : rentalPart(lease.model,s.part);
            return valid && !s.tilt && s.gate<0 && s.part!=standardTool(lease.model) &&
                validCash(r.money) && !lease.options.count(s.part);
        }
        // Allow empty historical dispatches during journal replay only.
        return r.kind==Dispatch && !r.money && (s.gate<0 || lease.model=="hauler") &&
            (s.part.empty() || lease.allows(s.part)) &&
            (!s.tilt || (!s.part.empty() && lease.model=="excavator" && lease.options.count("tiltrotator")));
    }
    bool validEvent(const Record& r,const string& stamp)const{
        if(!r.request || r.request>UINT32_MAX || r.user>UINT32_MAX)return false;
        if(r.kind==Returned){
            auto old=previous.find(uint32_t(r.request));
            if(old==previous.end() || old->second.stamp!=stamp || r.money || r.name[0])return false;
            if(!r.key[0])return !r.user;
            // A tool picked up during a journal flush stays on its carrier.
            // The cancellation must match the exact outstanding movement.
            auto& p=old->second;
            auto lease=leases.find(p.lease);
            if(!p.instance.empty() || p.tools.size()!=1 || !p.tools.count(r.key) || lease==leases.end())return false;
            auto& tools=lease->second.tools;
            auto t=tools.find(r.key);
            return t!=tools.end() && t->second.instance.empty() && r.user==t->second.revision;
        }
        auto i=leases.find(uint32_t(r.request));
        if(i==leases.end())return false;
        auto& l=i->second;
        if(toolEvent(r.kind)){
            auto t=l.tools.find(r.key);
            bool starts=l.standalone && !l.counting() && r.kind==ToolPlaced;
            if(t==l.tools.end() || !t->second.requester || r.user!=t->second.revision ||
               (starts?r.money>UINT32_MAX:r.money!=0))return false;
            if(r.kind==ToolFailed)return !r.name[0];
            std::string_view name=r.name;
            if(!rentalIdentifier(name,0,nullptr,t->first))return false;
            uint64_t revision=0;
            if(!whole(name.substr(name.size()-7),capacity,revision) || revision!=t->second.revision)return false;
            for(auto& [id,active]:leases){
                if(active.instance==r.name)return false;
                for(auto& [key,tool]:active.tools)if(tool.instance==r.name)return false;
            }
            return true;
        }
        if(l.standalone && (r.kind==Placed || r.kind==Restock))return false;
        if(r.kind==Placed){
            if(!l.pending || !r.key[0] || (!r.money || r.money!=l.left(uint32_t(r.user))) || (l.part.empty() != !r.name[0]))return false;
            for(auto& [id,other]:leases)if(other.instance==r.key)return false;
            return true;
        }
        if(r.kind==Restock)return !l.ready() && r.money && r.money<=l.ticks;
        if(!l.counting() || r.money>l.ticks)return false;
        return r.kind==Checkpoint?r.money>0:r.kind==Expire && !r.money;
    }
    void applyRental(const Record& r,const string& stamp){
        switch(r.kind){
        case Deposit:
            pool+=r.money;poolActivity[r.user].gains+=r.money;return;
        case HireLoose:{
            LooseOrder order(r.key);
            auto& l=leases[r.serial];pool-=r.money;
            l.standalone=true;l.company=order.company;l.model=order.key;l.dispatchId=r.serial;
            l.ticks=uint32_t(termSeconds(r.name,true))*rentalHz;
            l.tools[l.model]={{},r.serial,r.user};
            return;
        }
        case Hire:{
            auto& l=leases[r.serial];l.model=r.key;pool-=r.money;
            l.company=issuer(r);
            std::string_view tag=r.name;
            l.ticks=uint32_t(termSeconds(tag.substr(0,tag.find('/')),true))*rentalHz;return;
        }
        case HirePart:case Dispatch:{
            RentalSelection s(r.key);
            auto& l=leases.at(s.id);
            if(r.kind==HirePart){pool-=r.money;l.options.emplace(s.part,r.serial);}
            else {l.part=s.part;l.tilt=s.tilt;l.gate=s.gate;l.operatorId=r.user;l.dispatchId=r.serial;l.pending=true;}
            return;
        }
        case ToolDespawn:case ToolRespawn:{
            RentalSelection selected(r.key);
            auto key=selected.part.substr(0,selected.part.find('/'));
            auto& t=leases.at(selected.id).tools.at(key);
            if(!t.instance.empty())previous[++lastReturn]={stamp,{},{},{{key,t}},selected.id};
            t={{},r.serial,r.kind==ToolRespawn?r.user:Id(0)};
            return;
        }
        case ToolPlaced:case ToolFailed:{
            auto& l=leases.at(uint32_t(r.request));
            auto& t=l.tools.at(r.key);
            t.instance=r.name;t.requester=0;
            if(l.standalone && !l.counting() && r.kind==ToolPlaced){
                l.anchor=uint32_t(r.money);l.offsiteClock=true;
            }
            return;
        }
        case RentalRespawn:case RentalDespawn:{
            auto& l=leases.at(RentalSelection(r.key).id);
            retire(RentalSelection(r.key).id,stamp,l);
            l.ticks=uint32_t(r.money);
            if(r.kind==RentalDespawn){
                l.store();
                l.offsiteClock=yardTick(r,l.anchor);
            }
            else{
                // Keep the fitted setup and options. The new dispatch has
                // its own identity and only starts ticking after placement.
                l.instance.clear();l.tools.clear();l.anchor=0;
                l.operatorId=r.user;l.dispatchId=r.serial;l.pending=true;
            }
            return;
        }
        case Returned:{
            auto old=previous.find(uint32_t(r.request));
            if(r.key[0]){
                auto& p=old->second;
                auto& t=leases.at(p.lease).tools.at(r.key);
                t.instance=p.tools.at(r.key).instance;
                t.requester=0; // Retain the newer revision to reject stale clicks.
            }
            previous.erase(old);return;
        }
        default:break;
        }
        auto& l=leases.at(uint32_t(r.request));
        if(r.kind==Expire){retire(uint32_t(r.request),stamp,l);leases.erase(uint32_t(r.request));return;}
        l.ticks=uint32_t(r.money);l.anchor=uint32_t(r.user);
        if(r.kind==Placed){
            l.offsiteClock=l.pending=false;l.instance=r.key;
            for(auto& [key,number]:l.options)if(key!="tiltrotator")l.tools[key]={{},l.dispatchId,0};
            if(!l.part.empty())l.tools[l.part]={r.name,l.dispatchId,0};
        }
        if(r.kind==Restock){
            bool keep=l.offsiteClock;l.store();
            if(keep){l.offsiteClock=true;l.anchor=uint32_t(r.user);}
        }
    }
};
