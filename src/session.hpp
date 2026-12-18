#pragma once
#include "storage.hpp"
#include <array>
namespace money {
constexpr int slots=64; // protocol ceiling, also bounded by the verified game roster
constexpr uint8_t prefix[8]={0xe7,'D','T','M','M',1,0,1};
// Keep the mismatch exchange independent of the ledger format.
struct Release {
    uint16_t major=0,minor=0,patch=0,format=1;
    bool operator==(const Release&)const=default;
    bool valid()const{return format==1 && (major || minor || patch);}
    string text()const{return std::to_string(major)+"."+std::to_string(minor)+"."+std::to_string(patch);}
};
inline constexpr Release buildVersion{0,2,56};
enum Msg:uint32_t {Hello=1,Request,State,TipReport,AcceptRecovery,VersionNotice,VersionOK};
struct Message {
    uint8_t signature[8]{};
    Id epoch=0, nonce=0, request=0, user=0;
    Cash quote=0;
    Msg type=Hello;
    uint32_t cursor=0,total=0,count=0;
    Result result=None;
    char name[64]{}, key[128]{};
    Release version=buildVersion;
    // State only. Use the original four padding bytes before the ledger
    // rows so Hello and version mismatch messages keep their layout.
    uint16_t playerCount=0,rosterRevision=0;
    Record rows[3]{};
    size_t size()const{return offsetof(Message,rows)+count*sizeof(Record);}
    Message(){memcpy(signature,prefix,8);}
    bool valid(size_t n)const{
        if(!version.valid() || memcmp(signature,prefix,8) || !nonce || count>3 || n!=size())return false;
        if(type==VersionNotice || type==VersionOK)
            return user && epoch && request && !quote && !cursor && !total && !count && result==None &&
                   clean(name) && !name[0] && clean(key) && !strcmp(key,"MM.armed");
        return total<=capacity
          && cursor<=capacity && clean(name) && clean(key) && validCash(quote) &&
          ((type==State && epoch && user && playerCount<=slots && cursor+count<=total && result<=Uncertain) ||
           ((type==Hello || (type==AcceptRecovery && user && epoch && key[0] && !request && !quote && total &&
                cursor>=total && (!strcmp(name,"respawn") || !strcmp(name,"despawn"))) || (type==TipReport && user && epoch && key[0] && !request && !quote && total) || (type==Request && epoch && request && key[0])) && !count && name[0]));
    }
};
static_assert(sizeof(Message)<=1024);
static_assert(sizeof(Release)==8 && offsetof(Message,rows)==272);
static_assert(sizeof("MM.armed#")+18*std::size(rentalCompanies)<=sizeof(Message::key));
struct Peer {
    uint16_t playerCount=0,rosterRevision=0;
    Id id=0,nonce=0,request=0,lastSend=0,seen=0;
    Result result=None;
    uint32_t cursor=0,dispatched=0,confirmed=0,received=0,submitted=0;
    Id confirmedAt=0;
    // Revision zero is a valid armed map created before the switch.
    uint32_t modeAck=UINT32_MAX;
    Id modeAckAt=0;
    bool dirty=false;
    Release version{};
    Id challenge=0;
    bool noticeSent=false,acknowledged=false,kickAttempted=false;
    uintptr_t source=0,connection=0;
};
struct Task {Record row;int slot=0;Id nonce=0;bool delivery=false;};
struct Session {
    Settings settings=localSettings;
    FleetPalette fleet=localFleet;
    Id self=0,epoch=0,nonce=0,current=0,sent=0,lastReply=0,lastTry=0,serial=0;
    uint32_t total=0,appliedRule=0,appliedMode=UINT32_MAX;
    bool askedHost=false,refreshRoster=false;
    Release version=buildVersion,hostVersion{};
    Id versionChallenge=0,challengeSequence=0;
    bool versionAccepted=false;
    bool mismatch()const{return !host && versionChallenge!=0;}
    // The join stays blocked until teardown. Only the prompt and mouse
    // capture end on OK, so the game can show its removal screen.
    bool versionPrompt()const{return mismatch() && !versionAccepted;}
    bool incompatible(const Peer& p)const{
        return host && loaded && !failure && armed() && p.id && p.version.valid() && p.version!=version;
    }
    int advertisedMode=-1;
    bool incomingAttached=false;
    Id appliedAt=0;
    // The previous session's saved count is not a live map verification.
    Cash liveObjectives=0;
    bool host=false,loaded=false,failure=false,profileSupported=false,ordinary=false;
    int local=0;
    Path path;
    size_t headerBytes=0;
    unsigned contractNumber=0;
    bool configurable()const{return host && contractNumber>=10000 && contractNumber<=99999;}
    string name,notice;
    Id noticeAt=0;
    Catalog items;
    valuation::Quotes automatic;
    std::shared_ptr<Book> book=std::make_shared<Book>();
    std::shared_ptr<Job> io;
    std::deque<Task> todo;
    Task writing{};
    std::array<Peer,slots> peers{};
    std::array<Id,slots> online{};
    uint16_t hostPlayerCount=0,hostRosterRevision=0;
    struct Income {
        Cash jobs=-1,sales=-1;
        int saleRemainder=5;
    } income;
    Message outgoing;
    struct Report {string key;Id driver=0,at=0;};
    std::array<Report,slots> reports{};
    Id hostSeconds=0,clockAt=0,lastReport=0;
    bool rescueSupported=false,attachmentSupported=false;
    bool ruleSupported(Kind k)const{
        return k==Spawner || (k==RescueRule && rescueSupported) || (k==AttachmentRule && attachmentSupported);
    }
    // All clients use the host's wall clock, never simulation time.
    int64_t (*wallTime)()=[](){return int64_t(std::time(nullptr));};
    int64_t now()const{
        return !host && hostSeconds ? int64_t(hostSeconds+(current-clockAt)/1000) : wallTime();
    }
    bool pendingEvent(Kind k,Id id,const string& key={})const{
        auto match=[&](const Record& r){return r.kind==k && id==r.user && (key.empty() || key==r.key);};
        if(io && writing.row.serial && match(writing.row))return true;
        for(const auto& t:todo)if(match(t.row))return true;
        return false;
    }
    struct Recovery {
        string key;
        uint32_t serial=0;
        Id epoch=0,submitted=0,lastSend=0;
        bool despawn=false,checked=false;
        uint32_t lease=0; // Only for the rental company's station buttons.
        const char* verb()const{return despawn?"despawn":"respawn";}
    } recovery;
    // An empty Book defaults to enabled for pre-switch save compatibility.
    // That default is never evidence of a contract on a remote host. Hello
    // asks for the current mode. A vanilla host can remain silent forever.
    bool unconfirmedGuest()const{return !host && local>0 && advertisedMode<0 && !mismatch();}
    bool armed()const{return host ? book->enabled : advertisedMode==1;}
    bool accepting()const{return armed() && !pendingSetting(SystemMode);}
    bool rescueActive()const{return armed() && book->feesActive();}
    void modeChanged(){
        recovery={};reports={};lastReport=0;appliedMode=UINT32_MAX;appliedRule=0;
        liveObjectives=0;lastTry=0;
        if(!book->enabled){sent=0;outgoing=Message{};}
    }
    const Record* incident()const{
        if(!recovery.serial || recovery.epoch!=epoch || !rescueActive())return nullptr;
        auto it=book->incidents.find(recovery.key);
        return it!=book->incidents.end() && it->second.serial==recovery.serial?&it->second:nullptr;
    }
    bool acceptFee(Id id,const string& key,uint32_t incidentId,const char* action){
        if(!host || !ready() || !accepting() || !rescueActive() || pendingSetting(RescueRule))return false;
        auto it=book->incidents.find(key);
        if(it==book->incidents.end() || it->second.kind!=Overturn || it->second.user!=id ||
           it->second.serial!=incidentId || pendingEvent(Recovered,id,key) || pendingEvent(Penalty,id,key) ||
           (strcmp(action,"respawn") && strcmp(action,"despawn")))return false;
        Record r;r.kind=Penalty;r.request=incidentId;r.money=rescueFee;r.user=id;
        return put(r.key,key) && put(r.name,action) && enqueue(r);
    }
    bool askRentalRecovery(const string& key,Kind action){
        if(action!=RentalDespawn || !rescueActive() || recovery.serial || !ready())return false;
        auto l=book->deployed(key);
        if(!l)return false;
        auto i=book->incidents.find(l->instance);
        if(i==book->incidents.end() || i->second.kind!=Overturn)return false;
        recovery={l->instance,i->second.serial,epoch,0,0,action==RentalDespawn,false,RentalSelection(key).id};
        return true;
    }
    bool confirmRecovery(){
        auto t=incident();
        if(!ready() || !t || t->kind!=Overturn || recovery.submitted ||
           !recovery.checked || now()>=t->when+t->money)return false;
        if(recovery.lease){
            if(!recovery.despawn || sent || book->leaseFor(t->key)!=recovery.lease)return false;
            buy(std::to_string(recovery.lease)+"/"+t->key,rescueFee,
                RentalDespawn,t->serial);
            if(!sent)return false;
            recovery={};
            return true;
        }
        if(t->user!=self)return false;
        if(host && !acceptFee(self,recovery.key,recovery.serial,recovery.verb()))return false;
        recovery.submitted=std::max<Id>(current,1);
        return true;
    }
    bool startingFundsLocked(Id id)const{
        auto it=book->people.find(id);
        return it!=book->people.end() && it->second.purchased;
    }
    void tell(const string& s){notice=s;noticeAt=current;}
    bool ready()const{return !failure && !mismatch() && loaded && self && book->people.count(self) &&
        (host || (epoch && book->journal.size()==total && current-lastReply<8000));}
    struct Crew {
        std::array<Id,slots> ids{};
        uint16_t count=0;
    };
    Crew payoutCrew()const{
        Crew crew;
        if(!host || !loaded || failure || ordinary || !accepting())return crew;
        // A native slot can exist before its user has joined Money Matters.
        // A queued account opening is safe because Earn follows it in the journal.
        for(int i=0;i<slots;++i){
            Id id=online[i];
            if(!id)continue;
            if(i==local ? id!=self : peers[i].id!=id || !peers[i].nonce || peers[i].version!=version)continue;
            if(!book->people.count(id) && !pendingEvent(Join,id))continue;
            auto end=crew.ids.begin()+crew.count;
            if(std::find(crew.ids.begin(),end,id)==end)crew.ids[crew.count++]=id;
        }
        return crew;
    }
    // Keep the division exact until the final cent. Funding uses tenths
    // and each operator receives 11/10 of an equal share.
    static Cash jobShare(Cash reward,int players,int funding){
        if(reward<=0 || reward>10000000000000LL || players<1 || players>slots ||
           funding<minFunding || funding>maxFunding)return 0;
        const Cash divisor=100*players;
        return (reward*funding*11+divisor/2)/divisor;
    }
    void collectIncome(Cash jobs,Cash sales){
        if(!host || !loaded || failure || ordinary || !accepting()){income={};return;}
        const auto increase=[](Cash previous,Cash now){return previous>=0 && now>previous?now-previous:0;};
        const Cash reward=increase(income.jobs,jobs),sale=increase(income.sales,sales);
        if(sales<income.sales)income.saleRemainder=5;
        income.jobs=jobs;income.sales=sales;
        if(!reward && !sale)return;
        const auto crew=payoutCrew();
        if(!crew.count)return;
        // Dirt Town has already divided material sales. Never give them
        // the job bonus, even when a sale and job arrive in the same tick.
        const Cash tenths=sale*book->fundingTenths+income.saleRemainder;
        income.saleRemainder=int(tenths%10);
        const Cash payout=jobShare(reward,crew.count,book->fundingTenths)+tenths/10;
        if(!payout)return;
        // Freeze the recipients and final cents at completion. Replaying
        // or flushing this entry later must not recount the crew.
        for(unsigned i=0;i<crew.count;++i){
            Record r;r.kind=Earn;r.user=crew.ids[i];r.money=payout;
            if(!enqueue(r)){fault();return;}
        }
    }
    void begin(bool owner,Id me,Id token,string who,int number,const Path& file,valuation::Inputs specs={},const Path& profile={},MapOpen mode=MapOpen::Play){
        settings=owner?localSettings:Settings{};
        fleet=owner?localFleet:FleetPalette{};
        book->priceLimit=settings.priceMax;
        self=me;nonce=token;host=owner;epoch=owner?token:0;name=std::move(who);path=file;local=number;
        online[local]=self;
        if(owner){
            if(path.empty() || !me){failure=true;return;}
            io=Job::launch(path,{},std::move(specs),SIZE_MAX,me,profile,headerBytes,contractNumber,mode,settings.priceMax);
        }
    }
    void answer(const Task& t,Result result){
        if(!t.row.request)return;
        if(!t.slot){tell(result==Success && rentalRequest(t.row.kind)?"Rental ledger updated":reason(result));sent=0;return;}
        Peer &p=peers[t.slot];
        if(p.id==t.row.user && p.nonce==t.nonce && p.request==t.row.request){
            p.result=result;p.dirty=true;
        }
    }
    bool enqueue(const Record& r,int slot=0,Id peerNonce=0){
        if(!host || failure || todo.size()>=128)return false;
        if(ordinary && r.kind!=Join)return false;
        // Enforce limits on new edits without invalidating historic ledgers,
        // earnings or funds brought forward from an eligible map.
        if(r.kind==SystemMode){
            const auto at=now();
            if(slot || !ready() || r.user || r.request || r.key[0] || r.name[0] || r.money<0 || r.money>1 ||
               bool(r.money)==book->enabled || pendingSetting(SystemMode) || pendingSetting(RescueRule) ||
               pendingSetting(Spawner) || pendingSetting(AttachmentRule) ||
               (!r.money && at<book->rulesLockedUntil()))return false;
        }else if(r.kind!=Join && !accepting())return false;
        if(r.kind==Forward){
            if(slot || !ready() || r.user || r.request || r.name[0] ||
               r.money<0 || r.money>1 || pendingSetting(Forward))return false;
            if(inContract()){
                if(!configurable() || strcmp(r.key,contractForwardTag) || bool(r.money)==book->contractForward)return false;
            }else if(r.key[0] || (r.money && (!profileSupported || !verifiedObjectives())))return false;
        }
        if(r.kind==FundingMultiplier && (slot || !configurable() || !ready() || r.user || r.request ||
           r.key[0] || r.name[0] || r.money<minFunding || r.money>maxFunding ||
           r.money==book->fundingTenths || pendingSetting(FundingMultiplier)))return false;
        if(r.kind==Price && (r.money<0 || r.money>settings.priceMax))return false;
        if(r.kind==Default || (r.kind==Start && (startingFundsLocked(r.user) || r.money<0 || r.money>settings.startMax)))return false;
        if(timedRule(r.kind)){
            const auto at=now();
            if(slot || !ready() || r.user || r.request || r.key[0] || r.name[0] || r.money<0 || r.money>1 ||
               (r.money && !ruleSupported(r.kind)) || bool(r.money)==book->ruleEnabled(r.kind) ||
               pendingSetting(r.kind) || at<=0 || at<book->ruleDeadline(r.kind))return false;
            // Capture the instant of confirmation even if another save is in progress.
            Record setting=r;setting.when=at;
            if(setting.money)put(setting.name,settings.lockSeconds==ruleLockSeconds?string(ruleLockTag):"s"+std::to_string(settings.lockSeconds));
            todo.push_back({setting});return true;
        }
        // The cab and automatic deadline use the existing penalty path.
        // Stamp the payer now so a reload never reinterprets an older debit.
        if(r.kind==Penalty && book->leaseFor(r.key)){
            Record fee=r;
            if(!put(fee.name,string("pool ")+(r.request?r.name:"timeout")))return false;
            todo.push_back({fee,slot,peerNonce,false});return true;
        }
        todo.push_back({r,slot,peerNonce,false});return true;
    }
    void identify(Id id,const string& who){
        if(!host || !id || failure || who.empty())return;
        const auto p=book->people.find(id);
        if(p!=book->people.end() && (p->second.name==who || placeholder(who)))return;
        Record r;r.user=id;r.kind=Join;
        if(!put(r.name,who) || !clean(r.name))return;
        // The host can see the connection before the first guest Hello.
        // Upgrade a queued label, or queue a correction after an active
        // flush. Never mutate an in-flight record or reopen the account.
        for(auto& t:todo)if(t.row.kind==Join && t.row.user==id){
            if(!placeholder(who))put(t.row.name,who);
            return;
        }
        if(io && io->row.serial && writing.row.kind==Join && writing.row.user==id &&
           (who==writing.row.name || placeholder(who)))return;
        put(r.key,"opening");enqueue(r);
    }
    bool verifiedObjectives()const{
        if(!armed() || !ready() || book->tasks()<=0)return false;
        if(!host)return true;
        auto pending=pendingSetting(Objectives);
        return liveObjectives>0 && (!pending || pending->money>0);
    }
    bool inContract()const{return contractNumber || book->stage;}
    bool forwardEnabled()const{return inContract()?book->contractForward:book->forward && verifiedObjectives();}
    bool activeForwarding()const{return accepting() && forwardEnabled();}
    bool edit(Kind k,Cash c,Id id=0,const string& key={}){
        if(!host || !ready() || (k!=Start && k!=Price && !timedRule(k) && k!=Forward && k!=SystemMode && k!=FundingMultiplier))return false;
        if(k==Start && (startingFundsLocked(id) || !book->people.count(id) || !key.empty() || c<0 || c>settings.startMax))return false;
        if(k==Forward && !key.empty())return false;
        if(k==Price && (!items.count(key) || !items.at(key).available))return false;
        Record r;r.kind=k;r.user=id;r.money=c;
        if(k==Forward && configurable())return put(r.key,contractForwardTag) && enqueue(r);
        if(k==Price)put(r.name,"host");
        return put(r.key,key) && enqueue(r);
    }
    bool restoreAutomatic(const string& key){
        auto it=items.find(key);
        auto q=automatic.find(key);
        if(!host || !ready() || it==items.end() || !it->second.autoPriced() || !it->second.available ||
           q==automatic.end() || q->second.price<=0)return false;
        Record r;r.kind=Price;r.money=q->second.price;put(r.name,"auto");
        return put(r.key,key) && enqueue(r);
    }
    bool restoreGame(const string& key){
        auto i=items.find(key);
        if(!host || !ready() || i==items.end() || !i->second.available || i->second.autoPriced())return false;
        Record r;r.kind=Price;r.money=i->second.defaultPrice(settings.priceMax);put(r.name,"game");
        return put(r.key,key) && enqueue(r);
    }
    const Record* pendingSetting(Kind setting=Spawner)const{
        if(!host)return nullptr;
        if(io && io->row.serial && writing.row.kind==setting)return &writing.row;
        for(const auto& task:todo)if(task.row.kind==setting)return &task.row;
        return nullptr;
    }
    bool blockQuickChange()const{
        if(ordinary || !loaded || !armed())return false;
        // During a long join the historical rows may include an old toggle.
        // Follow the verified current snapshot until replay catches up.
        if(!host && book->journal.size()<total)return incomingAttached;
        if(book->attached)return true;
        auto pending=pendingSetting(AttachmentRule);
        return pending && pending->money;
    }
    bool blockSpawner()const{
        if(mismatch())return true;
        if(!armed())return false;
        // After the host confirms Money Matters, wait for the rule replay.
        // A new map without a Spawner record defaults to allowed.
        if(!loaded || (!host && (!epoch || book->journal.size()!=total)))return true;
        if(book->disableSpawner)return true;
        auto pending=pendingSetting();
        return pending && pending->money;
    }
    // Guests report the last rule applied in an actual frame. A receipt
    // requires a current session, a synchronized ledger and the right state.
    bool appliedFrame(bool blocked){
        if(host || !ready() || blocked!=(armed() && book->disableSpawner))return false;
        if(appliedMode!=book->modeRevision){appliedMode=book->modeRevision;lastTry=0;}
        if(!armed() || !book->spawnerSerial)return false;
        bool changed=appliedRule!=book->spawnerSerial;
        appliedRule=book->spawnerSerial;appliedAt=current;
        return changed;
    }
    bool modeConfirmed(int slot)const{
        if(!host || slot<1 || slot>=slots || !online[slot] || pendingSetting(SystemMode))return false;
        const auto& p=peers[slot];
        return p.id==online[slot] && p.modeAck==book->modeRevision && current-p.modeAckAt<8000;
    }
    bool confirmed(int slot)const{
        if(!host || !armed() || slot<1 || slot>=slots || !online[slot] || !book->spawnerSerial || pendingSetting())return false;
        const auto& p=peers[slot];
        return p.id==online[slot] && p.confirmed==book->spawnerSerial && current-p.confirmedAt<8000;
    }
    void dispatched(int slot,const Message& m,bool ok){
        auto& p=peers[slot];
        if(m.type==VersionNotice){
            if(ok && p.challenge==m.request && p.nonce==m.nonce)p.noticeSent=true;
            if(!ok)p.dirty=true;
            return;
        }
        if(!ok){p.cursor=m.cursor;p.dirty=true;return;}
        p.submitted=std::max(p.submitted,m.cursor+m.count);
        for(unsigned j=0;j<m.count;j++)if(m.rows[j].serial==book->spawnerSerial)p.dispatched=m.rows[j].serial;
    }
    void resolve(Id id,bool delivered){
        if(!host || !ready() || !book->held.count(id) || io || !todo.empty())return;
        auto r=book->held.at(id);r.kind=delivered?Delivered:Cancel;enqueue(r);
    }
    bool rentalSupported=false;
    ToolLocation (*toolLocation)(uint32_t,const string&,const RentalTool&)=nullptr;
    bool (*emptyMount)(uint32_t,const Rental&)=nullptr;
    bool (*rentalVacant)(const Rental&)=nullptr;
    void (*sampleRentals)()=nullptr;
    using FitTest=bool(*)(std::string_view,std::string_view);
    FitTest rentalFit=nullptr;
    bool gateSupported=false;
    bool toolAvailable(std::string_view model,const string& part)const{
        auto i=items.find(part);
        if(i==items.end() || i->second.group!=Category::Attachments || !i->second.available ||
           !i->second.originKnown || !rentalKeyFits(part,true))return false;
        if(rentalModel(model))return !i->second.modded && rentalPart(model,part) &&
            (!rentalFit || rentalFit(model,part));
        // Only the live game can establish compatibility for a mod.
        return rentalFit && part!="tiltrotator" && rentalFit(model,part);
    }
    bool looseToolAvailable(const string& key)const{
        auto it=items.find(key);
        return it!=items.end() && it->second.available && it->second.originKnown &&
            it->second.group==Category::Attachments && key!="tiltrotator" && rentalKeyFits(key,true);
    }
    bool availableMachine(const Rental& l)const{
        auto i=items.find(l.model);
        return i!=items.end() && i->second.available && i->second.originKnown &&
            i->second.group==Category::Vehicles && i->second.modded==l.company->byPrice();
    }
    // An attachment follows the machine that takes it. Prefer a ready
    // rental so choosing a shared attachment does not target an unowned model.
    string forAttachment(const RentalCompany& c,const string& part,const string& preferred={})const{
        if(!c.byPrice()){
            auto m=c.forPart(part);
            return m && toolAvailable(m->key,part)?string(m->key):string{};
        }
        auto i=items.find(part);
        if(i==items.end() || (book->hasPrice(i->second) && !book->price(i->second)))return {};
        for(auto& [id,l]:book->leases)if(c.byPrice() && l.company==&c && l.model==preferred &&
            l.ready() && l.left(rentalClock) && availableMachine(l) && toolAvailable(l.model,part))return l.model;
        for(auto& [id,l]:book->leases)if(l.company==&c && l.ready() && l.left(rentalClock) &&
            availableMachine(l) && toolAvailable(l.model,part))return l.model;
        auto fits=[&](const Item& m){return book->vehicleCompany(m)==&c && toolAvailable(m.key,part);};
        if(auto it=items.find(preferred);it!=items.end() && fits(it->second))return preferred;
        for(auto& [key,m]:items)if(fits(m))return key;
        return {};
    }
    bool rentalOffer(const RentalCompany& company,const Item& item)const{
        if(item.group==Category::Attachments)return !forAttachment(company,item.key).empty();
        if(book->vehicleCompany(item)!=&company)return false;
        if(company.byPrice())return true;
        auto m=company.machine(item.key);
        return m && (m->included.empty() || toolAvailable(m->key,string(m->included)));
    }
    uint32_t rentalClock=0,drivenLease=0,localClock=0,clockOffset=0;
    unsigned rentalPlayers()const{return host?payoutCrew().count:hostPlayerCount;}
    Result quoteRental(const Record& row)const{
        if(!rentalSupported || !accepting() || !book->stage || !validCash(row.money))return Denied;
        if(book->receipts.count({row.user,row.request}))return Already;
        if(row.kind==Deposit && !book->canDonate(row.user,row.money))return row.money?Funds:Denied;
        if((toolMove(row.kind) || rentalMove(row.kind)) &&
           book->returningTool(RentalSelection(row.key).id,book->maps[book->stage-1].stamp))return Busy;
        if(toolMove(row.kind)){
            auto l=book->toolTarget(row);
            if(!l || !l->left(rentalClock) || !book->validAction(row))return Denied;
            if(pendingSetting(RescueRule))return Busy;
            RentalSelection choice(row.key);
            auto part=choice.part.substr(0,choice.part.find('/'));
            auto& t=l->tools.at(part);
            if(!t.instance.empty()){
                if(row.kind==ToolRespawn && rescueActive())return Denied;
                if(!toolLocation || toolLocation(choice.id,part,t).state!=ToolLocation::Loose)return Denied;
            }
            if(row.kind==ToolRespawn && !(l->standalone?looseToolAvailable(part):toolAvailable(l->model,part)))return Missing;
            return Success;
        }
        if(rentalMove(row.kind)){
            if(row.kind==RentalRespawn && rescueActive())return Denied;
            auto l=book->deployed(row.key);
            if(!l || l->movingTool() || !row.request || !row.user || !l->left(rentalClock) ||
               row.money!=(row.name[0]?rescueFee:0) || !book->approvedMove(*l,row.name))return Denied;
            if(pendingSetting(RescueRule))return Busy;
            if(row.name[0]){
                const auto& incident=book->incidents.at(l->instance);
                if(now()>=incident.when+incident.money || pendingEvent(Recovered,incident.user,l->instance) ||
                   pendingEvent(Penalty,incident.user,l->instance))return Denied;
            }
            if(rentalVacant && !rentalVacant(*l))return Busy;
            if(row.kind==RentalRespawn && (!availableMachine(*l) || (l->gate>=0 && !gateSupported) || !l->allows(l->part) ||
               (!l->part.empty() && !toolAvailable(l->model,l->part)) ||
               (l->tilt && !toolAvailable(l->model,"tiltrotator"))))return Missing;
            return Success;
        }
        if(row.kind==HireLoose){
            LooseOrder order(row.key);
            if(!order.company || !looseToolAvailable(order.key))return Missing;
            auto& tool=items.at(order.key);
            if(!rentalOffer(*order.company,tool))return Missing;
            auto expected=book->rentalPrice(tool,rentalPlayers(),order.company);
            if(!expected && !book->freeTool(tool,*order.company))return Missing;
            if(row.money!=expected)return Changed;
            if(row.money>0 && row.money>book->pool)return Funds;
        }
        if(row.kind==Hire || row.kind==HirePart){
            auto it=items.find(row.kind==Hire?string(row.key):RentalSelection(row.key).part);
            if(it==items.end() || (row.kind==Hire)!=(it->second.group==Category::Vehicles))return Missing;
            const RentalCompany* c=nullptr;
            if(row.kind==Hire){
                c=book->vehicleCompany(it->second);
                if(!c || !rentalOffer(*c,it->second))return Missing;
                if(issuer(row)!=c)return Changed;
            }else{
                RentalSelection s(row.key);
                auto l=book->leases.find(s.id);
                if(l==book->leases.end() || !l->second.left(rentalClock) || s.tilt || !availableMachine(l->second) ||
                   !toolAvailable(l->second.model,s.part))return Missing;
                c=l->second.company;
            }
            Cash expected=book->rentalPrice(it->second,rentalPlayers(),c);
            if(!expected && !(row.kind==HirePart && book->freeTool(it->second,*c)))return Missing;
            if(expected!=row.money)return Changed;
            if(row.money>0 && row.money>book->pool)return Funds;
        }
        if(row.kind==Dispatch){
            RentalSelection s(row.key);
            auto l=book->leases.find(s.id);
            if(l==book->leases.end() || !l->second.left(rentalClock) || !l->second.allows(s.part))return Denied;
            if(!availableMachine(l->second) || (s.gate>=0 && !gateSupported) || (!s.part.empty() && !toolAvailable(l->second.model,s.part)) ||
               (s.tilt && !toolAvailable(l->second.model,"tiltrotator")))return Missing;
        }
        return book->validAction(row)?Success:Denied;
    }
    void buy(const string& key,Cash quote,Kind operation=Buy,uint32_t incidentId=0){
        if(operation==RentalRespawn && rescueActive())return;
        if(operation!=Buy && (!rentalRequest(operation) || !rentalSupported || !book->stage))return;
        if(!accepting()){tell("Money Matters is off or changing mode.");return;}
        if(!ready() || sent){tell(reason(sent?Busy:Waiting));return;}
        if(operation==Deposit && !book->canDonate(self,quote)){tell(reason(Funds));return;}
        Record r;r.kind=operation;r.money=quote;r.user=self;
        if(!put(r.key,key)){tell(reason(Missing));return;}
        if(incidentId && rentalMove(operation))put(r.name,"rescue "+std::to_string(incidentId));
        do{sent=nonce+(++serial);}while(!sent || book->receipts.count({self,sent}));
        r.request=sent;lastTry=0;
        if(host){
            if(!enqueue(r)){sent=0;tell(reason(Busy));}
        }else{
            outgoing=Message{};outgoing.type=Request;outgoing.quote=quote;outgoing.request=sent;
            if(operation!=Buy)outgoing.total=uint32_t(operation);
            put(outgoing.key,key);
            if(incidentId && rentalMove(operation))put(outgoing.name,r.name);
        }
    }
    void fault(){
        failure=true;tell(reason(Disk));todo.clear();sent=0;
        for(auto &p:peers){p.result=Disk;p.dirty=true;}
    }
    // Advance only after the storage thread acknowledges a flush. A supply reserves
    // its funds before the single host call. Unfinished deliveries stay reviewable.
    template<class Deliver> void advance(Deliver deliver){
        if(!host || failure)return;
        if(io){
            if(!io->done.load())return;
            auto j=std::move(io);
            if(!j->good){fault();return;}
            if(!j->row.serial){
                ordinary=j->ordinary;
                automatic.merge(j->automatic);
                book=std::move(j->loaded);loaded=true;identify(self,name);
                for(auto& peer:peers)peer.dirty=true;
                if(j->skippedPrior)tell("Previous job unavailable. Starting with default funds and no previous purchases.");
                if(j->recovered)tell("Recovered the last complete transaction");
            }else{
                if(!book->apply(j->row)){fault();return;}
                if(j->row.kind==SystemMode)modeChanged();
                for(auto& p:peers)p.dirty=true;
                Task t=writing;auto& r=t.row;
                if(r.kind==Reserve){
                    bool ok=online[t.slot]==r.user && deliver(t.slot,r);
                    r.kind=ok?Delivered:Cancel;
                    t.delivery=true;todo.push_front(t);
                }else if(rentalRequest(r.kind) || r.kind==Buy || r.kind==Delivered || r.kind==Cancel){
                    answer(t,r.kind==Cancel?NoRoom:Success);
                }else if(r.kind==FundingMultiplier)tell("Funding multiplier saved");
                else if(r.kind==SystemMode)tell(r.money?"Money Matters armed":"Money Matters off. Normal game rules restored.");
                else if(r.kind==Spawner)tell(r.money?"F10 spawning disabled. "+settings.lockText():"F10 restriction removed");
                else if(r.kind==RescueRule)tell(r.money?"Rescue fees enabled. "+settings.lockText():"Rescue fees disabled");
                else if(r.kind==AttachmentRule)tell(r.money?"I'm Attached enabled. "+settings.lockText():"Quick attachment changes restored.");
                else if(r.kind==Forward)tell(r.money?"Forwarding enabled for all players":"Forwarding disabled");
                else if(r.kind==Price || r.kind==Default || r.kind==Start)tell("Changes saved");
            }
        }
        if(!loaded)return;
        while(!todo.empty()){
            Task t=todo.front();todo.pop_front();
            auto& r=t.row;
            if(r.kind==Forward && !r.key[0] && r.money && (!verifiedObjectives() || !profileSupported)){
                tell("Forwarding unavailable until objectives are verified.");
                continue;
            }
            if(r.kind==Join && !strcmp(r.key,"opening")){
                auto account=book->people.find(r.user);
                if(account!=book->people.end()){
                    if(placeholder(r.name) || account->second.name==r.name)continue;
                    put(r.key,"name");r.money=0;
                }else{
                    auto found=book->carried.find(r.user);
                    r.money=found!=book->carried.end()?found->second:settings.startMax;
                }
            }
            if(rentalRequest(r.kind)){
                if(online[t.slot]!=r.user || (t.slot && (peers[t.slot].nonce!=t.nonce || peers[t.slot].version!=version))){
                    answer(t,Denied);continue;
                }
                if(r.kind==HireLoose)put(r.name,"s"+std::to_string(settings.rentalSeconds));
                if(r.kind==Hire){
                    auto it=items.find(r.key);
                    auto company=it==items.end()?nullptr:book->vehicleCompany(it->second);
                    if(!company){answer(t,Missing);continue;}
                    string tag="s"+std::to_string(settings.rentalSeconds);
                    if(company->byPrice())tag+="/"+string(company->id);
                    put(r.name,tag);
                }
                if(rentalMove(r.kind) && rescueActive() && sampleRentals){
                    // Recheck at the host, including a guest whose ledger is
                    // one update behind. Commit a newly observed fault first.
                    if(auto l=book->deployed(r.key)){
                        sampleRentals();
                        auto fault=std::find_if(todo.begin(),todo.end(),[&](const Task& job){
                            return job.row.kind==Overturn && job.row.key==l->instance;
                        });
                        if(fault!=todo.end()){
                            auto first=*fault;todo.erase(fault);
                            todo.push_front(t);todo.push_front(first);continue;
                        }
                    }
                }
                auto result=quoteRental(r);
                if(result!=Success){
                    answer(t,result);
                    if(!t.slot && result==Denied && !r.money)askRentalRecovery(r.key,r.kind);
                    continue;
                }
                if(rentalMove(r.kind)){
                    r.money=book->deployed(r.key)->left(rentalClock);
                    if(r.kind==RentalDespawn && !r.name[0])put(r.name,"clock "+std::to_string(rentalClock));
                }
            }
            if(r.kind==Buy){
                if(online[t.slot]!=r.user || (t.slot && peers[t.slot].nonce!=t.nonce)){answer(t,Denied);continue;}
                auto result=order(*book,items,r);
                if(result!=Success){answer(t,result);continue;}
                if(r.kind==Buy && headerBytes && contractNumber && !book->unlockInfo.count(r.key)){
                    // Store one description per distinct item before its first
                    // committed purchase. Revalidate the order after the flush.
                    auto& item=items.at(r.key);
                    auto title=item.title.empty()?string(r.key):item.title;
                    for(auto& c:title)if((unsigned char)c<32 || c==127)c=' ';
                    if(title.size()>=sizeof r.name){
                        size_t end=sizeof r.name-1;
                        while(end && (title[end]&0xc0)==0x80)--end;
                        title.resize(end);
                    }
                    Record details;details.kind=UnlockInfo;details.request=Id(item.group);
                    put(details.key,r.key);put(details.name,title);
                    todo.push_front(t);t=Task{details};
                }
            }
            if((r.kind!=Overturn && !timedRule(r.kind)) || !r.when)r.when=now();
            r.seal(uint32_t(book->journal.size()+1));
            // A purchase queued ahead of a host edit may have completed
            // while the editor was open. Check again before saving the edit.
            if(r.kind==Start && startingFundsLocked(r.user)){
                tell("This player made their first purchase. Starting funds cannot be edited.");
                continue;
            }
            if(!book->accepts(r)){
                if(t.delivery || book->journal.size()>=capacity){fault();return;}
                if(r.request)answer(t,Denied);
                else tell("Change refused. Check the amount and existing spending.");
                continue;
            }
            if(ordinary){
                // Keep the normal multiplayer handshake, including name changes,
                // entirely in memory. No transaction can reach the disk writer.
                if(r.kind!=Join || !book->apply(r)){fault();return;}
                for(auto& p:peers)p.dirty=true;
                continue;
            }
            writing=t;io=Job::launch(path,r,{},SIZE_MAX,0,{},headerBytes,contractNumber);break;
        }
    }
    void fromGuest(int slot,Id authenticated,const Message& m){
        if(!host || slot<1 || slot>=slots || !authenticated || authenticated!=online[slot] ||
           authenticated==self || m.type==State || m.type==VersionNotice || !m.valid(m.size()))return;
        auto& p=peers[slot];
        if(m.type==VersionOK){
            if(incompatible(p) && p.noticeSent && !p.kickAttempted && p.id==authenticated &&
               m.user==authenticated && m.epoch==epoch && m.nonce==p.nonce &&
               m.version==p.version && m.request==p.challenge){
                p.acknowledged=true;p.seen=current;
            }
            return;
        }
        if(m.type==Hello){
            if(m.user && m.user!=authenticated)return;
            if(p.id==authenticated && p.nonce==m.nonce && p.version.valid() && p.version!=m.version)return;
            if(m.version!=version){
                if(p.id!=authenticated || p.nonce!=m.nonce){
                    p={};p.id=authenticated;p.nonce=m.nonce;p.version=m.version;
                }
                p.seen=current;p.dirty=true;
                return;
            }
        }else if(m.version!=version || incompatible(p))return;
        if(m.type==AcceptRecovery){
            if(m.epoch==epoch && authenticated==m.user && p.id==authenticated && p.nonce==m.nonce &&
               m.cursor<=book->journal.size()){
                p.seen=current;p.cursor=m.cursor;p.dirty=true;
                acceptFee(authenticated,m.key,m.total,m.name);
            }
            return;
        }
        if(m.type==TipReport){
            // A report is a hint about the sender only. The host must verify
            // the seat, machine identity and live chassis before any fee.
            if(accepting() && rescueActive() && m.total==book->rescueRevision && m.epoch==epoch && m.user==authenticated &&
               p.id==authenticated && p.nonce==m.nonce && book->people.count(authenticated))
                reports[slot]={m.key,authenticated,current};
            return;
        }
        // Old clients leave Hello.key empty. Never credit a bare cursor, a
        // purchase request, or a receipt from an earlier join or map.
        bool receipt=m.type==Hello && m.key[0];
        if(receipt && (m.epoch!=epoch || m.user!=authenticated || p.id!=authenticated || p.nonce!=m.nonce))return;
        const bool connecting=p.id!=authenticated || p.nonce!=m.nonce;
        if(connecting){
            // A restarted host asks a guest with an obsolete purchase to resync.
            if(m.type!=Hello && m.epoch==epoch)return;
            p={};p.id=authenticated;p.nonce=m.nonce;
        }
        p.version=m.version;
        // Steam may supply the local name only after the first handshake.
        // A Hello can label only its own connection, never an ID it names.
        if(m.type==Hello && (connecting || m.epoch==epoch) && (!m.user || m.user==authenticated))
            identify(authenticated,m.name);
        p.seen=current;
        p.cursor=m.epoch==epoch && m.cursor<=book->journal.size()?m.cursor:0;
        p.dirty=true;
        if(p.cursor<=p.submitted)p.received=std::max(p.received,p.cursor);
        auto revision=book->spawnerSerial;
        if(revision && p.cursor>=revision && p.dispatched!=revision)p.cursor=revision-1;
        // Only a matching, connected guest can acknowledge an applied mode.
        // Hello has no purchase amount, so its spare quote field echoes the
        // revision and the actual on/off bit after a guest frame.
        if(m.type==Hello && m.epoch==epoch && m.user==authenticated && m.cursor &&
           m.cursor>=book->modeRevision && m.cursor<=p.submitted && m.quote==Cash(book->modeRevision)*2+book->enabled){
            p.modeAck=book->modeRevision;p.modeAckAt=current;
        }
        if(armed() && receipt && revision && p.cursor>=revision && m.total==revision &&
           !strcmp(m.key,book->disableSpawner?"F10.blocked":"F10.allowed")){
            p.confirmed=revision;p.confirmedAt=current;
        }
        if(m.type==Request && m.epoch==epoch && p.request!=m.request){
            if(p.result==Waiting)return;
            p.request=m.request;
            Record r;r.user=p.id;r.kind=Buy;r.request=m.request;r.money=m.quote;put(r.key,m.key);
            // Request.total is a whitelisted action, never a trusted record type.
            if(m.total && !rentalRequest(Kind(m.total))){p.result=Denied;return;}
            if(m.total)r.kind=Kind(m.total);
            if(rentalMove(r.kind) && r.money)put(r.name,m.name);
            p.result=failure?Disk:(!accepting() || m.cursor<book->modeRevision)?Denied:
                (!ready() || !enqueue(r,slot,m.nonce)?Busy:Waiting);
        }
    }
    bool forGuest(int slot,Message& m){return forGuest(slot,m,payoutCrew().count);}
    bool forGuest(int slot,Message& m,uint16_t players){
        if(!host || slot<1 || slot>=slots || (!loaded && !failure))return false;
        auto &p=peers[slot];
        if(!p.id || online[slot]!=p.id || current-p.seen>8000)return false;
        if(p.version!=version){
            if(!incompatible(p) || p.acknowledged || p.kickAttempted ||
               (!p.dirty && p.challenge && current-p.lastSend<1500))return false;
            if(!p.challenge)p.challenge=++challengeSequence;
            m=Message{};m.type=VersionNotice;m.version=version;
            m.epoch=epoch;m.user=p.id;m.nonce=p.nonce;m.request=p.challenge;put(m.key,"MM.armed");
            p.dirty=false;p.lastSend=current;
            return true;
        }
        if(p.playerCount!=players){
            p.playerCount=players;++p.rosterRevision;p.dirty=true;
        }
        if(!p.dirty && p.cursor>=book->journal.size() && current-p.lastSend<2500)return false;
        m=Message{};m.type=State;m.quote=now();m.nonce=p.nonce;m.epoch=epoch;m.user=p.id;
        m.playerCount=players;m.rosterRevision=p.rosterRevision;
        m.version=version;
        if(!put(m.key,book->enabled?"MM.armed"+fleet.suffix():string("MM.off")))return false;
        if(book->attached)put(m.name,"MM.attached");
        if(!book->leases.empty())put(m.name,string(m.name)+"/"+std::to_string(rentalClock));
        if(settings!=Settings{} && !put(m.name,string(m.name)+"#"+settings.wire()))return false;
        m.result=failure?Disk:p.result;m.request=p.request;
        m.total=uint32_t(book->journal.size());m.cursor=std::min(m.total,p.cursor);
        m.count=std::min(3u,m.total-m.cursor);
        for(uint32_t i=0;i<m.count;i++)m.rows[i]=book->journal[m.cursor+i];
        p.cursor=m.cursor+m.count;p.lastSend=current;p.dirty=false;
        return true;
    }
    bool forHost(Message& m){
        if(mismatch()){
            if(!versionAccepted || (lastTry && current-lastTry<750))return false;
            m=Message{};m.type=VersionOK;m.version=version;m.user=self;m.nonce=nonce;
            m.epoch=epoch;m.request=versionChallenge;put(m.key,"MM.armed");
            lastTry=current;return true;
        }
        if(!host && recovery.submitted && ready() && current-recovery.submitted<8000 &&
           (!recovery.lastSend || current-recovery.lastSend>=650) && (!lastTry || current-lastTry>=60)){
            auto tip=incident();
            if(tip && tip->kind==Overturn && tip->user==self){
                m=Message{};m.type=AcceptRecovery;m.nonce=nonce;m.user=self;m.epoch=epoch;
                m.total=tip->serial;m.cursor=uint32_t(book->journal.size());
                put(m.name,recovery.verb());put(m.key,recovery.key);
                m.version=version;recovery.lastSend=lastTry=current;return true;
            }
        }
        if(!host && !sent && ready() && rescueActive() && !reports[local].key.empty() && current-reports[local].at<=2500){
            auto& report=reports[local];
            if(!book->incidents.count(report.key) && (!lastReport || current-lastReport>=500) && (!lastTry || current-lastTry>=50)){
                m=Message{};m.type=TipReport;m.nonce=nonce;m.user=self;m.epoch=epoch;
                m.total=book->rescueRevision;put(m.name,name);put(m.key,report.key);
                m.version=version;lastReport=current;return true;
            }
        }
        if(host || failure || !nonce || (lastReport && current-lastReport<50) || (lastTry && current-lastTry<(sent?1100:refreshRoster?100:1800)))return false;
        m=sent?outgoing:Message{};m.epoch=epoch;m.nonce=nonce;
        m.version=version;
        if(!sent && epoch)m.user=self;
        if(!sent && ready() && appliedMode==book->modeRevision)
            m.quote=Cash(appliedMode)*2+armed();
        m.cursor=uint32_t(book->journal.size());
        if(!m.name[0])put(m.name,name);
        // Use spare fields of the existing Hello, without changing the wire
        // size or interfering with a queued purchase.
        if(!sent && ready() && armed() && appliedRule && appliedRule==book->spawnerSerial && current-appliedAt<2500){
            m.user=self;m.total=appliedRule;
            put(m.key,book->disableSpawner?"F10.blocked":"F10.allowed");
        }
        if(m.type==Hello){askedHost=true;refreshRoster=false;}
        lastTry=current;return true;
    }
    void fromHost(const Message& m){
        if(host || !askedHost || m.nonce!=nonce || !m.valid(m.size()) || (self && self!=m.user))return;
        if(m.type==VersionNotice){
            if(m.version==version || (epoch && epoch!=m.epoch) || mismatch() || loaded)return;
            self=m.user;epoch=m.epoch;hostVersion=m.version;versionChallenge=m.request;
            versionAccepted=false;lastTry=0;return;
        }
        if(m.type!=State || mismatch() || m.version!=version)return;
        FleetPalette colors;
        std::string_view mode(m.key);
        if(mode.starts_with("MM.armed#")){
            if(!colors.decode(mode.substr(sizeof("MM.armed#")-1)))return;
            mode="MM.armed";
        }
        const int reply=mode=="MM.armed"?1:mode=="MM.off"?0:-1;
        std::string_view tags(m.name);
        Settings policy;
        if(auto separator=tags.find('#');separator!=tags.npos){
            if(!policy.decode(tags.substr(separator+1)))return;
            tags=tags.substr(0,separator);
        }
        auto slash=tags.find('/');
        auto rule=tags.substr(0,slash);
        if(reply<0 || (!rule.empty() && rule!="MM.attached"))return;
        const bool attached=!rule.empty();
        uint64_t clock=0;
        if(slash!=tags.npos){
            auto digits=tags.substr(slash+1);
            if(digits.empty() || digits.size()>10)return;
            for(auto c:digits){if(c<'0'||c>'9')return;clock=clock*10+c-'0';}
            if(clock>UINT32_MAX)return;
        }
        if(m.result==Disk){fault();return;}
        if(!m.total || (epoch!=m.epoch && !m.count))return;
        if(epoch!=m.epoch){
            if(m.cursor){lastTry=0;sent=0;return;}
            if(sent)tell("Host session changed. Check Purchased Items before buying again.");
            book=std::make_shared<Book>();epoch=m.epoch;sent=0;loaded=false;appliedRule=0;appliedAt=0;
            hostPlayerCount=hostRosterRevision=0;
            recovery={};reports={};appliedMode=UINT32_MAX;hostSeconds=0;self=m.user;online[local]=self;total=0;
        }
        if(m.user!=self || m.cursor>book->journal.size()){lastTry=0;return;}
        for(uint32_t j=0;j<m.count;j++){
            auto &r=m.rows[j];
            if(j+m.cursor<book->journal.size()){
                if(memcmp(&book->journal[j+m.cursor],&r,sizeof r)){fault();return;}
            }else if(!book->replay(r)){fault();return;}
            else if(r.kind==SystemMode)modeChanged();
        }
        // Only commit a validated response for the current join. An old
        // packet or a lost heartbeat cannot switch an active guest to stock.
        if(m.total>=total){
            if(m.total==book->journal.size() && (book->enabled!=bool(reply) || book->attached!=attached)){fault();return;}
            if(slash!=tags.npos){
                clockOffset=uint32_t(clock)-localClock;rentalClock=uint32_t(clock);
            }else clockOffset=0;
            settings=policy;fleet=colors;book->priceLimit=policy.priceMax;
            advertisedMode=reply;incomingAttached=attached;hostVersion=m.version;
            // Membership may change without a ledger write. Ignore a
            // delayed roster even when its journal length is identical.
            if(uint16_t(m.rosterRevision-hostRosterRevision)<0x8000){
                hostPlayerCount=m.playerCount;hostRosterRevision=m.rosterRevision;
            }
        }
        if(m.quote>0){hostSeconds=m.quote;clockAt=current;}
        total=std::max(total,m.total);lastReply=current;loaded=true;
        if(sent && sent==m.request && m.result!=Waiting && m.result!=None && book->journal.size()==total){
            tell(m.result==Success && outgoing.total?"Rental ledger updated":reason(m.result));sent=0;
            if(m.result==Denied && !outgoing.quote)askRentalRecovery(outgoing.key,Kind(outgoing.total));
        }
    }
};
}
