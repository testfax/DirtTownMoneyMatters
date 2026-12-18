#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <charconv>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <ctime>
#include <map>
#include <set>
#include <span>
#include <string>
#include <vector>
#include <limits>
#include <memory>
#include <atomic>
#include <deque>
#include <utility>
#include <string_view>
namespace money {
using Id=uint64_t;
using Cash=int64_t;
using std::string;
using std::vector;
constexpr Cash openingFunds=2040000; // $20,400 for first-time players
constexpr Cash ceiling=100000000000LL;
constexpr Cash maxPrice=120000000; // Default price limit in cents. Live limits come from the host.
// Older maps and source catalogs can contain higher values. Accept the
// original range when reading them so past transactions replay exactly.
constexpr Cash sourcePriceLimit=1000000000;
constexpr uint32_t capacity=2000000;
constexpr Cash rescueFee=1000000; // cents
constexpr int64_t ruleLockSeconds=24*60*60;
constexpr char ruleLockTag[]="24h";
#include "settings.hpp"
// Untagged Forward records belong to the old standalone map transfer.
constexpr char contractForwardTag[]="contract";
// Only new ContractMap entries that reset equipment carry this marker.
// Replaying an older cash-only transition must preserve its original purchases.
constexpr Id resetEquipmentOnEntry=1;
inline bool validBalance(Cash c){return c>=-ceiling && c<=ceiling;}
inline bool validCash(Cash c){return c>=0 && c<=ceiling;}
template<size_t N> bool put(char (&to)[N],std::string_view from){
    if(from.size()>=N || from.find('\0')!=std::string_view::npos)return false;
    memset(to,0,N);
    if(from.size())memcpy(to,from.data(),from.size());
    return true;
}
template<size_t N> bool clean(const char (&s)[N]){
    if(s[N-1])return false;
    bool end=false;
    for(unsigned char c:s){if(!c)end=true;else if(end || c<32 || c==127)return false;}
    return true;
}
inline uint32_t checksum(const void* data,size_t n){
    auto p=static_cast<const uint8_t*>(data);
    uint32_t c=~0u;
    while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^((0u-(c&1))&0xedb88320u);}
    return ~c;
}
enum Kind:uint32_t {Join=1, Default, Start, Price, Earn, Buy, Reserve, Delivered, Cancel, Spawner, Forward, Carry, MapInfo, Objectives, Spawned, RescueRule, Overturn, Recovered, Penalty, InheritedItem, PriorDelivery, SystemMode, ContractMap, ContractStatus, FundingMultiplier, CompletedSave, UnlockInfo, RemoveMap, AttachmentRule, Deposit, Hire, HirePart, Dispatch, Placed, Checkpoint, Restock, Expire, Returned, RentalRespawn, RentalDespawn, ToolDespawn, ToolRespawn, ToolPlaced, ToolFailed, HireLoose};
constexpr bool timedRule(Kind k){return k==RescueRule || k==Spawner || k==AttachmentRule;}
constexpr int minFunding=10,maxFunding=50;
inline string fundingText(int tenths){
    return std::to_string(tenths/10)+"."+std::to_string(tenths%10)+"0x";
}
struct Record {
    Id user=0, request=0;
    Cash money=0;
    int64_t when=0;
    char name[64]{}, key[128]{};
    Kind kind=Join;
    uint32_t serial=0, magic=0x314d5444, crc=0;
    void seal(uint32_t i){serial=i;crc=checksum(this,sizeof(*this)-4);}
    bool intact(uint32_t i)const{
        return serial==i && magic==0x314d5444 && crc==checksum(this,sizeof(*this)-4)
            && when>=0 && when<32503680000LL && (validCash(money) ||
                ((kind==Carry || (kind==Join && !memcmp(key,"opening",8))) && validBalance(money))) && clean(key) && clean(name);
    }
};
static_assert(sizeof(Record)==240);
// The same placeholders occur in older save files, purchase rows and
// initial handshakes while Steam is still resolving a persona.
inline bool placeholder(std::string_view name){
    return name.empty() || name=="Host" || name=="[unknown]" || name=="(unknown)" ||
           name.find_first_not_of(' ')==name.npos ||
           (name.size()==11 && name.starts_with("Player ") && name.find_first_not_of("0123456789",7)==name.npos);
}
struct Account {
    Cash start=0, cash=0;
    // Derived from committed records only. Starting funds and balance
    // edits are neither earnings nor purchases.
    Cash accrued=0,spent=0;
    bool custom=false,purchased=false;
    bool spawned=false; // Legacy spawn records only, for historical Default and Start edits.
    string name;
    std::set<string> owns;
};
// Values 0..3 are the station's row categories, independent of the shop tabs.
enum class Category : uint8_t { Vehicles,Attachments,Trailers,Materials,Other,Mods,All };
struct Item {
    string key,title;
    Cash base=0;
    Category group=Category::Vehicles;
    bool gamePrice=true,modded=false,available=true;
    // Only generate prices after identifying the built-in catalog.
    bool originKnown=true;
    // Map defaults for the five exact stock IDs. No game files change.
    Cash preset()const{
        if(!originKnown || modded)return 0;
        if(group==Category::Attachments && key=="tipper")return 500000;
        if(group!=Category::Vehicles)return 0;
        if(key=="dozer")return 1200000;
        if(key=="large_loader")return 800000;
        if(key=="hauler")return 1000000;
        if(key=="excavator")return 2000000;
        return 0;
    }
    Cash defaultPrice(Cash limit=maxPrice)const{auto p=preset();return std::min(p?p:base,limit);}
    bool hasDefault()const{return gamePrice || preset()>0;}
    bool autoPriced()const{return originKnown && modded && group==Category::Vehicles;}
    bool supply()const{return group==Category::Materials;}
};
using Catalog=std::map<string,Item>;
#include "rentals.hpp"
struct Book : Rentals {
    // Earlier ledgers have no mode row and were always active. A fresh
    // ledger commits an explicit off row before its first account opens.
    bool enabled=true;
    int fundingTenths=minFunding;
    // Indexed by contract position, independent of the order of visits.
    // The same journal reconstructs maps and account totals for every peer.
    struct MapState {
        string stamp;
        Cash progress=-1;
        // Only a verified world entry counts. A copied 100% save may
        // already have a stamp and task counts without ever being played.
        bool played=false,signedOff=false,forward=false;
        std::set<Id> spawned,buyers;
        bool complete()const{return progress>0 && (progress>>16)==(progress&65535);}
        bool finished()const{return complete() || signedOff;}
    };
    vector<MapState> maps;
    // Contract-local item names survive changes to the installed mod list.
    // A catalog entry alone never grants ownership or changes a balance.
    Catalog unlockInfo;
    bool linked(size_t i)const{return i<maps.size() && !maps[i].stamp.empty();}
    bool played(size_t i)const{return i<maps.size() && maps[i].played;}
    size_t nextOpen()const{
        size_t i=0;while(i<maps.size() && maps[i].finished())++i;
        return i;
    }
    bool restricted()const{return !held.empty() || !incidents.empty();}
    uint32_t modeRevision=0;
    bool disableSpawner=false,rescues=false,attached=false;
    bool feesActive()const{return enabled && rescues;}
    // A paid incident stays latched until recovery, even across a restart.
    std::map<string,Record> incidents;
    uint32_t rescueRevision=0;
    // The host timestamp is part of the existing 240-byte map record.
    // Never restart a lock when replaying the journal on load or join.
    int64_t rescueUnlockAt=0,spawnerUnlockAt=0,attachmentUnlockAt=0;
    bool ruleEnabled(Kind k)const{
        return k==Spawner?disableSpawner:k==RescueRule?rescues:k==AttachmentRule && attached;
    }
    int64_t ruleDeadline(Kind k)const{
        if(!ruleEnabled(k))return 0;
        return k==Spawner?spawnerUnlockAt:k==RescueRule?rescueUnlockAt:attachmentUnlockAt;
    }
    int64_t rescueLockLeft(int64_t utc)const{
        return rescues && rescueUnlockAt>utc ? rescueUnlockAt-utc : 0;
    }
    int64_t spawnerLockLeft(int64_t utc)const{
        return disableSpawner && spawnerUnlockAt>utc ? spawnerUnlockAt-utc : 0;
    }
    int64_t rulesLockedUntil()const{
        return std::max({ruleDeadline(RescueRule),ruleDeadline(Spawner),ruleDeadline(AttachmentRule)});
    }
    uint32_t spawnerSerial=0,nameRevision=0;
    std::set<string> generated;
    Cash legacyInitial=10000000;
    // Contracts predating this setting carried the ledger between jobs.
    bool contractForward=true;
    bool forward=false;
    // Keep the fixed-width journal format. Upper and lower 16 bits contain
    // completed and total counts. Zero means unverified or no objectives.
    Cash objectives=0;
    static Cash progress(unsigned done,unsigned count){return (Cash(done)<<16)+count;}
    int done()const{return int(objectives>>16);}
    int tasks()const{return int(objectives&65535);}
    bool complete()const{return tasks()>0 && done()==tasks();}
    bool eligible()const{return enabled && forward && complete();}
    uint32_t stage=0;
    bool resetsOnEntry(size_t i)const{
        return stage && !contractForward && !played(i) && (i>=maps.size() || !maps[i].finished());
    }
    bool noGoals=false,signedOff=false;
    Id mapHost=0;
    string mapName,sourceMap;
    std::map<Id,Cash> carried;
    // A transfer may arrive long before the authenticated buyer joins.
    // Never create a player, spend cash, or reserve a delivery on import.
    std::map<Id,std::set<string>> equipment;
    size_t priorCount=0,priorDeliveries=0;
    static bool inherited(Kind k){return k==InheritedItem || k==PriorDelivery;}
    std::map<Id,Account> people;
    Cash priceLimit=maxPrice;
    std::map<string,Cash> prices;
    std::map<Id,Record> held;
    std::set<std::pair<Id,Id>> receipts;
    vector<Record> journal;
    vector<uint32_t> history;
    const char* buyerName(const Record& r)const{
        // Keep the original receipt sealed. Resolve old placeholder names
        // for both display and search by the original buyer's Steam ID.
        if(placeholder(r.name)){
            auto p=people.find(r.user);
            if(p!=people.end() && !placeholder(p->second.name))return p->second.name.c_str();
        }
        return r.name;
    }
    bool owns(Id id,const string& key)const{
        auto p=people.find(id);return p!=people.end() && p->second.owns.count(key);
    }
    Cash balance(Id id)const{
        auto p=people.find(id);return p==people.end()?0:p->second.cash;
    }
    bool canDonate(Id id,Cash amount)const{
        return amount>0 && amount<=balance(id);
    }
    bool hasPrice(const Item& item)const{
        return prices.count(item.key) && (item.autoPriced() || !generated.count(item.key));
    }
    Cash price(const Item& item)const{
        // Bound live quotes on both peers. Keep the ledger and receipts intact.
        return hasPrice(item)?std::min(prices.at(item.key),priceLimit):item.defaultPrice(priceLimit);
    }
    bool useGameAccess(const Item& item,Id user)const{
        // Items absent from SHOP have no native purchase price.
        // Leave access to the game until the host sets a map override.
        return !item.autoPriced() && !item.hasDefault() && !hasPrice(item) && !owns(user,item.key);
    }
    bool includedTool(const Item& item)const{
        if(item.group!=Category::Attachments || !item.available || item.modded || !item.originKnown)return false;
        for(auto& c:rentalCompanies)if(auto m=c.forPart(item.key))return m->included==item.key;
        return false;
    }
    bool unpricedExtra(const Item& item)const{
        // An explicit zero is always a host exclusion. A tool with no
        // purchase price in the game can still be selected on a lease.
        if(item.group!=Category::Attachments || !item.available || !item.originKnown ||
           item.modded || hasPrice(item) || item.defaultPrice(priceLimit)!=0)return false;
        for(auto& c:rentalCompanies)if(auto m=c.forPart(item.key))return m->included!=item.key;
        return false;
    }
    const RentalCompany* vehicleCompany(const Item& item)const{
        if(!item.available || !item.originKnown || item.group!=Category::Vehicles ||
           !rentalKeyFits(item.key) || price(item)<=0)return nullptr;
        if(auto fixed=rentalProvider(item.key))return item.modded?nullptr:fixed;
        // A native price or a manual override never enrolls a vehicle.
        if(!item.autoPriced() || !generated.count(item.key) || !hasPrice(item))return nullptr;
        return bandCompany(price(item),priceLimit);
    }
    bool freeTool(const Item& item,const RentalCompany& c)const{
        if(!c.byPrice())return unpricedExtra(item);
        return item.group==Category::Attachments && item.available && item.originKnown &&
               !hasPrice(item) && !item.defaultPrice(priceLimit);
    }
    Cash rentalPrice(const Item& item,unsigned players,const RentalCompany* provider=nullptr)const{
        if(!item.available || !item.originKnown || (!hasPrice(item) && !item.hasDefault()))return 0;
        if(item.group==Category::Vehicles){
            auto current=vehicleCompany(item);
            if(!current || (provider && current!=provider))return 0;
            return hireRate(price(item),players,quantity(item.key)>0);
        }
        if(item.group!=Category::Attachments || ((!provider || !provider->byPrice()) &&
           (item.modded || includedTool(item))))return 0;
        return hireRate(price(item),players,false);
    }
    // A paid station move is one journal entry. Match the exact incident
    // and deployment before debiting the shared pool or returning a machine.
    bool approvedMove(const Rental& l,const char* approval)const{
        auto i=incidents.find(l.instance);
        if(i==incidents.end() || i->second.kind!=Overturn)return !*approval;
        return feesActive() && approval=="rescue "+std::to_string(i->second.serial) &&
               validBalance(pool-rescueFee);
    }
    bool accepts(const Record& r,bool historyEntry=false)const{
        if(journal.size()>=capacity || !r.intact(uint32_t(journal.size()+1)))return false;
        auto id=r.user;
        auto a=people.find(id);
        switch(r.kind){
        case Deposit:case Hire:case HireLoose:case HirePart:case Dispatch:case RentalRespawn:case RentalDespawn:case ToolDespawn:case ToolRespawn:{
            if(!enabled || !stage || a==people.end() || receipts.count({id,r.request}) || !validAction(r))return false;
            // A new banded hire must match the active automatic price. Old
            // hires retain their issuing company across changes of policy.
            if(r.kind==Hire && !historyEntry && !rentalModel(r.key) &&
               (!generated.count(r.key) || !prices.count(r.key) ||
                issuer(r)!=bandCompany(std::min(prices.at(r.key),priceLimit),priceLimit)))return false;
            // Honor previously committed donations on credit when replaying older contracts.
            if(r.kind==Deposit)return historyEntry?validBalance(a->second.cash-r.money):canDonate(id,r.money);
            if(!rentalMove(r.kind))return true;
            auto& lease=*deployed(r.key);
            uint32_t clock;
            if(yardTick(r,clock))return r.money==lease.left(clock) && approvedMove(lease,"");
            return approvedMove(lease,r.name);
        }
        case Placed:case Checkpoint:case Restock:case Expire:case Returned:case ToolPlaced:case ToolFailed:
            return stage && validEvent(r,maps.at(stage-1).stamp);
        case Default:
            if(id || r.key[0])return false;
            for(auto &[i,p]:people)if(!p.custom && !p.spawned && !validBalance(p.cash+r.money-p.start))return false;
            return true;
        case Objectives:return !id && !r.request && !r.key[0] && !r.name[0] &&
            (r.money&65535)<=16384 && (r.money>>16)<=(r.money&65535);
        case FundingMultiplier:
            return !id && !r.request && !r.key[0] && !r.name[0] && r.money>=minFunding && r.money<=maxFunding;
        case ContractStatus:
            // A manual sign-off can only finish a site with a confirmed
            // empty task list. It never sets objectives or enables forwarding.
            return !id && !r.request && !r.key[0] && !r.name[0] && stage && enabled && !signedOff &&
                   (r.money==0 ? noGoals : r.money==1 ? !noGoals && !tasks() :
                    r.money==2 && noGoals && !tasks() && held.empty() && incidents.empty());
        case RemoveMap:
            // Replay must still accept 0.2.14 records that removed played
            // maps. The host checks eligibility before writing a new edit.
            // request stores the immutable size of the original route.
            return !id && enabled && mapHost && !r.key[0] && !r.name[0] &&
                   r.request>0 && Id(r.money)>r.request && Id(r.money)<=maps.size() &&
                   (r.money!=stage || !restricted());
        case UnlockInfo:
            return !id && !r.money && mapHost && r.key[0] && r.name[0] &&
                   r.request<=Id(Category::All) && !unlockInfo.count(r.key);
        case CompletedSave:
            // A previously played native save can already have every task
            // complete before its first Money Matters launch. Record that
            // exact count and save identity without opening a new stage.
            return !id && mapHost && enabled && !restricted() && r.money>=1 && r.money<=4096 &&
                   r.request>=1 && r.request<=16384 && r.key[0] && strlen(r.name)==16 &&
                   (!linked(size_t(r.money-1)) || (maps[size_t(r.money-1)].progress<0 &&
                    maps[size_t(r.money-1)].stamp==r.name));
        case ContractMap:{
            if(id || !mapHost || !enabled || r.money<1 || r.money>4096 ||
               r.money==stage || !r.key[0] || strlen(r.name)!=16 || (stage && restricted()))return false;
            size_t i=size_t(r.money-1);
            if(r.request && (r.request!=resetEquipmentOnEntry || !resetsOnEntry(i)))return false;
            if(linked(i) && maps[i].stamp!=r.name)return false;
            // Only the earliest unfinished stop and verified 100% saves
            // are valid destinations, including during replay of a journal.
            return (linked(i) && maps[i].complete()) || i==nextOpen();
        }
        case MapInfo:return id && !mapHost && r.key[0] && !r.money && !r.request;
        case Carry:return id && !mapHost && people.empty() && !carried.count(id) && carried.size()<4096;
        case InheritedItem:case PriorDelivery:{
            if(!id || mapHost || !people.empty() || !carried.count(id) || !r.key[0] ||
               !r.request || journal.size()!=carried.size()+priorCount)return false;
            auto items=equipment.find(id);
            return r.kind==PriorDelivery || items==equipment.end() || !items->second.count(r.key);
        }
        case SystemMode:
            return !id && !r.request && !r.key[0] && !r.name[0] && r.money<=1 &&
                (!modeRevision || enabled!=bool(r.money)) && (r.money || r.when>=rulesLockedUntil());
        case RescueRule:case Spawner:case AttachmentRule:{
            // Untagged settings predate the confirmation for their rule.
            // Keep those settings without starting a timer on upgrade.
            if(r.kind==AttachmentRule && (!enabled || !r.when || attached==bool(r.money) ||
                                           (r.money && !r.name[0])))return false;
            return !id && !r.request && !r.key[0] && r.money<=1 && r.when>=ruleDeadline(r.kind) &&
                (!r.name[0] || (r.money==1 && r.when>0 && termSeconds(r.name,false)>=0));
        }
        case Forward:
            return !id && !r.request && !r.name[0] && r.money<=1 &&
                   (!r.key[0] || (mapHost && enabled && !strcmp(r.key,contractForwardTag)));
        case Price:return !id && r.key[0] && r.money<=sourcePriceLimit;
        case Join:return id && r.name[0] && (a!=people.end() || people.size()<4096);
        default:break;
        }
        if(!id || a==people.end())return false;
        auto &p=a->second;
        switch(r.kind){
        case Start:
            // Through 0.2.19 an operator could adjust funds after buying but
            // before spawning. Replay that saved amount without allowing a new edit.
            return (!p.purchased || (historyEntry && !p.spawned)) && validCash(p.cash+r.money-p.start);
        case Spawned:return !p.spawned && r.key[0] && !r.money && !r.request;
        case Overturn:return feesActive() && !r.request && r.key[0] && r.when && !incidents.count(r.key) &&
            (r.money==900 || r.money==1800);
        case Recovered:case Penalty:{
            auto t=incidents.find(r.key);
            if(!feesActive() || t==incidents.end() || t->second.user!=id)return false;
            if(r.kind==Recovered)return !r.money && !r.request;
            const Record& tip=t->second;
            // A voluntary fee must refer to this exact incident, even if a
            // later vehicle reuses the same name. Legacy timeouts have no ID.
            bool pooled=!strncmp(r.name,"pool ",5);
            // Preserve amounts charged to personal accounts by older builds.
            if((pooled || !historyEntry) && pooled!=bool(leaseFor(r.key)))return false;
            auto action=r.name+(pooled?5:0);
            bool due=r.request ? r.request==tip.serial && (!strcmp(action,"respawn") || !strcmp(action,"despawn"))
                               : r.when>=tip.when+tip.money && (!pooled || !strcmp(action,"timeout"));
            return tip.kind==Overturn && r.money==rescueFee && due &&
                validBalance((pooled?pool:p.cash)-rescueFee);
        }
        case Earn:return r.money>0 && validBalance(p.cash+r.money);
        case Buy:case Reserve:
            return r.request && r.key[0] && !receipts.count({id,r.request}) &&
                (r.kind==Reserve || !owns(id,r.key)) && !held.count(id) && r.money<=p.cash;
        case Delivered:case Cancel:{
            auto h=held.find(id);
            return h!=held.end() && r.request==h->second.request && r.money==h->second.money
                && !strcmp(r.key,h->second.key) && (r.kind!=Cancel || validBalance(p.cash+r.money));
        }
        default:return false;
        }
    }
    bool replay(const Record& r){return apply(r,true);}
    bool apply(const Record& r,bool historyEntry=false){
        if(!accepts(r,historyEntry))return false;
        auto id=r.user;
        switch(r.kind){
        case Deposit:case Hire:case HireLoose:case HirePart:case Dispatch:case RentalRespawn:case RentalDespawn:case ToolDespawn:case ToolRespawn:
            receipts.insert({id,r.request});
            if(paidMove(r)){
                // A teammate can confirm a recovery for the original driver.
                auto incident=incidents.find(deployed(r.key)->instance);
                chargeRentalRescue(incident->second.user);
                incidents.erase(incident);
            }
            if(r.kind==Deposit){auto& p=people.at(id);p.cash-=r.money;p.spent+=r.money;}
            [[fallthrough]];
        case Placed:case Checkpoint:case Restock:case Expire:case Returned:case ToolPlaced:case ToolFailed:
            applyRental(r,maps.at(stage-1).stamp);break;
        case Default:
            for(auto &[i,p]:people)if(!p.custom && !p.spawned){p.cash+=r.money-p.start;p.start=r.money;}
            legacyInitial=r.money;break;
        case FundingMultiplier:fundingTenths=int(r.money);break;
        case ContractStatus:
            noGoals=r.money==1;signedOff=r.money==2;
            maps[stage-1].progress=r.money?0:-1;
            maps[stage-1].signedOff=signedOff;break;
        case RemoveMap:
            // Keep the receipts in their original order. Only the positions
            // used by later map records move, identically on host and guest.
            maps.erase(maps.begin()+r.money-1);
            if(stage==r.money){
                stage=0;objectives=0;signedOff=noGoals=forward=false;mapName.clear();
                for(auto& [player,p]:people)p.purchased=p.spawned=false;
            }else if(stage>r.money)--stage;
            break;
        case UnlockInfo:
            unlockInfo.emplace(r.key,Item{r.key,r.name,0,Category(r.request)});break;
        case CompletedSave:{
            if(maps.size()<size_t(r.money))maps.resize(size_t(r.money));
            auto& target=maps[size_t(r.money-1)];
            target.stamp=r.name;target.progress=progress(unsigned(r.request),unsigned(r.request));break;
        }
        case ContractMap:{
            const bool resetFunds=resetsOnEntry(size_t(r.money-1));
            if(stage){
                auto& old=maps[stage-1];
                transfer(old.stamp);
                old.forward=forward;old.spawned.clear();old.buyers.clear();
                for(auto& [player,account]:people){
                    if(account.spawned)old.spawned.insert(player);
                    if(account.purchased)old.buyers.insert(player);
                }
            }
            stage=uint32_t(r.money);mapName=r.key;
            if(maps.size()<stage)maps.resize(stage);
            auto& target=maps[stage-1];
            // Drop active unlocks, including any waiting for an offline buyer.
            // Receipts, catalog metadata and operator totals span the contract.
            const bool resetEquipment=r.request==resetEquipmentOnEntry;
            if(resetEquipment)equipment.clear();
            target.stamp=r.name;target.played=true;
            signedOff=target.signedOff;noGoals=target.progress==0 && !signedOff;
            objectives=std::max<Cash>(0,target.progress);
            forward=target.forward && tasks()>0;
            for(auto& [player,account]:people){
                if(resetFunds)account.cash=account.start;
                if(resetEquipment)account.owns.clear();
                account.spawned=target.spawned.count(player)!=0;
                account.purchased=target.buyers.count(player)!=0;
            }
            break;
        }
        case MapInfo:mapHost=id;mapName=r.key;sourceMap=r.name;break;
        case Carry:carried[id]=r.money;break;
        case InheritedItem:case PriorDelivery:
            if(r.kind==InheritedItem)equipment[id].insert(r.key);
            else ++priorDeliveries;
            ++priorCount;
            history.push_back(r.serial-1);
            break;
        case Objectives:
            objectives=r.money;
            if(stage && tasks())maps[stage-1].progress=objectives;
            if(tasks())noGoals=false;
            // An invalid reading revokes the previous opt-in atomically.
            // A later verified reading never checks the box on its own.
            if(!tasks())forward=false;
            break;
        case Forward:
            if(r.key[0])contractForward=r.money!=0;
            else forward=r.money!=0 && tasks()>0;
            break;
        case Start:{
            auto &p=people.at(id);p.cash+=r.money-p.start;p.start=r.money;p.custom=true;break;
        }
        case Join:{
            auto [it,fresh]=people.try_emplace(id);
            if(fresh){
                // Existing saves used an implicit $100,000 initial balance.
                // New Join records contain the host's exact opening amount.
                bool explicitStart=!strcmp(r.key,"opening");
                it->second.start=it->second.cash=explicitStart?r.money:legacyInitial;
                it->second.custom=explicitStart && carried.count(id);
                if(auto unlocked=equipment.find(id);unlocked!=equipment.end()){
                    it->second.owns=std::move(unlocked->second);
                    equipment.erase(unlocked);
                }
            }
            if(fresh || !placeholder(r.name)){
                it->second.name=r.name;nameRevision=r.serial;
            }
            break;
        }
        case SystemMode:
            enabled=r.money!=0;modeRevision=r.serial;
            // Retain the configured rules, balances, prices and ownership.
            // A rescue cannot outlive a return to the normal game.
            if(!enabled){incidents.clear();noGoals=false;if(!stage || !complete())objectives=0;}
            if(rescues)rescueRevision=r.serial;
            if(enabled && spawnerSerial)spawnerSerial=r.serial;
            break;
        case Spawned:people.at(id).spawned=true;break;
        case RescueRule:
            rescues=r.money!=0;rescueRevision=r.serial;
            rescueUnlockAt=rescues && r.name[0] ? r.when+termSeconds(r.name,false) : 0;
            if(!rescues)incidents.clear();
            break;
        case Overturn:incidents.emplace(r.key,r);break;
        case Recovered:incidents.erase(r.key);break;
        case Penalty:
            if(!strncmp(r.name,"pool ",5))chargeRentalRescue(id);
            else{people.at(id).cash-=rescueFee;people.at(id).spent+=rescueFee;}
            incidents.at(r.key).kind=Penalty;break;
        case Spawner:
            disableSpawner=r.money!=0;spawnerSerial=r.serial;
            spawnerUnlockAt=disableSpawner && r.name[0] ? r.when+termSeconds(r.name,false) : 0;
            break;
        case AttachmentRule:
            attached=r.money!=0;attachmentUnlockAt=attached?r.when+termSeconds(r.name,false):0;
            break;
        case Price:
            // The name field was unused for prices. 0.1.5 wrote its initial
            // generated prices before the first Join. No host could edit then.
            // Never infer a manual edit from a matching dollar amount.
            if(!strcmp(r.name,"game")){
                prices.erase(r.key);generated.erase(r.key);
            }else{
                prices[r.key]=r.money;
                if(!strcmp(r.name,"auto") || (people.empty() && !r.name[0] && r.money>0))
                    generated.insert(r.key);
                else generated.erase(r.key);
            }
            break;
        case Earn:people.at(id).cash+=r.money;people.at(id).accrued+=r.money;break;
        case Buy:case Reserve:
            receipts.insert({id,r.request});
            people.at(id).cash-=r.money;
            if(r.kind==Reserve){held[id]=r;break;}
            people.at(id).owns.insert(r.key);
            [[fallthrough]];
        case Delivered:{
            if(r.kind==Delivered)held.erase(id);
            auto& buyer=people.at(id);
            buyer.purchased=true;
            buyer.spent+=r.money;
            history.push_back(r.serial-1);
            break;
        }
        case Cancel:people.at(id).cash+=r.money;held.erase(id);break;
        }
        journal.push_back(r);return true;
    }
};
enum Result:uint32_t {None,Success,Denied,Changed,Funds,Already,Missing,Busy,NoRoom,Disk,Waiting,Uncertain};
inline const char* reason(Result code){
    switch(code){
    case Success:return "Purchase saved";
    case Changed:return "Price changed. Check the new price and buy again.";
    case Funds:return "Insufficient funds";
    case Already:return "You already own this item";
    case Missing:return "This item is unavailable";
    case Busy:return "Shop is busy. Please try again.";
    case NoRoom:return "Delivery refused. Your funds were returned.";
    case Disk:return "The host cannot save purchases. Shop paused.";
    case Waiting:return "Waiting for the host";
    case Uncertain:return "A delivery needs host review";
    default:return "Purchase declined";
    }
}
inline Result order(const Book& b,const Catalog& catalog,Record& r){
    if(!b.enabled)return Denied;
    auto i=catalog.find(r.key);
    if(i==catalog.end() || !i->second.available)return Missing;
    if(!b.people.count(r.user) || !r.request)return Denied;
    if(b.held.count(r.user))return Uncertain;
    if(b.receipts.count({r.user,r.request}))return Denied;
    if(!i->second.supply() && b.owns(r.user,r.key))return Already;
    Cash cost=b.price(i->second);
    if(cost<=0)return Missing;
    if(cost!=r.money)return Changed;
    if(b.balance(r.user)<cost)return Funds;
    r.kind=i->second.supply()?Reserve:Buy;
    put(r.name,b.people.at(r.user).name);
    return Success;
}
inline bool maySpawn(const Book& b,const Catalog& items,Id user,const string& key,Id permit=0){
    auto i=items.find(key);
    if(i==items.end())return true;
    if(b.useGameAccess(i->second,user))return true;
    if(!i->second.supply())return b.owns(user,key);
    auto h=b.held.find(user);
    return permit && h!=b.held.end() && h->second.request==permit && key==h->second.key;
}
inline bool versionOK(const char *s){
    unsigned a=0,b=0,c=0;
    if(!s || sscanf(s,"%u.%u.%u",&a,&b,&c)!=3)return false;
    return a>4 || (a==4 && (b || c>=1));
}
}
