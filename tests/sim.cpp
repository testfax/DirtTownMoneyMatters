#include "session.hpp"
#include "rescue.hpp"
#include "ui.hpp"
#include "artwork.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <random>
using namespace money;
int deliveries=0;
bool supplyOk=true;
bool give(int number,const Record& r){
    assert(number>=0 && number<slots && r.kind==Reserve && !strcmp(r.key,"pipe"));++deliveries;return supplyOk;
}
void flush(Session& s){
    for(int i=0;i<512 && (s.io || !s.todo.empty()) && !s.failure;++i)s.advance(give);
    assert(s.failure || (!s.io && s.todo.empty()));
}
void hi(Session &h,Session &c,int slot,Id id){
    c.current=h.current+=2222;c.lastTry=0;
    Message req;
    assert(c.forHost(req));assert(req.valid(req.size()));
    h.online[slot]=id;
    h.fromGuest(slot,id,req);
    flush(h);
    for(size_t i=0;i<5000;++i){Message m;if(!h.forGuest(slot,m))break;
        assert(m.valid(m.size()));h.dispatched(slot,m,true);c.fromHost(m);}
    assert(c.ready() && c.self==id && c.book->journal.size()==h.book->journal.size());
}
Session make(Path path,int slot,Id id,string who,Id nonce,bool armForTest=true){
    Session s;
    s.items.emplace("loader",Item{"loader","Loader",110000,Category::Vehicles});
    s.items.emplace("pipe",Item{"pipe","Water pipe",9000,Category::Materials});
    // Construct historical ledgers for the compatibility and migration tests.
    s.begin(slot==0,id,nonce,who,slot,path,{},{},MapOpen::CreateLegacy);
    if(slot==0){
        flush(s);
        if(armForTest && s.ready() && !s.armed()){assert(s.edit(SystemMode,1));flush(s);}
    }
    return s;
}
int main(){
    assert(versionOK("4.0.1") && versionOK("5.0.0") && !versionOK("4.0.0") && !versionOK("3.9.9"));
    Cash amount=0;
    assert(ui::parse("19.50",maxPrice,amount) && amount==1950);
    assert(ui::cash(153020)=="$1,530.20");
    ui::NumberStyle comma{'.',','};
    assert(ui::amountText(230000000)=="2,300,000");
    assert(ui::amountText(230000000,comma)=="2.300.000");
    assert(ui::cash(230000025,comma)=="$2.300.000,25");
    static_assert(maxPrice==120000000);
    assert(ui::parse("1,200,000.00",maxPrice,amount) && amount==maxPrice);
    assert(!ui::parse("1,200,000.01",maxPrice,amount));
    assert(ui::parse("1.200.000,00",maxPrice,amount,comma) && amount==maxPrice);
    assert(!ui::parse("1.200.000,01",maxPrice,amount,comma));
    assert(ui::parse("2,300,000.50",ceiling,amount) && amount==230000050);
    assert(ui::parse("2.300.000,50",ceiling,amount,comma) && amount==230000050);
    assert(ui::parse("2300000,5",ceiling,amount,comma) && amount==230000050);
    assert(!ui::parse("2.300.000,50",ceiling,amount));
    assert(!ui::parse("2,300,000.50",ceiling,amount,comma));
    assert(!ui::parse("19.50",maxPrice,amount,comma));
    assert(!ui::parse("19,50",maxPrice,amount));
    assert(!ui::parse("1,2,3",maxPrice,amount));
    for(ui::NumberStyle style:{ui::NumberStyle{},comma,ui::NumberStyle{' ',','},
                              ui::NumberStyle{',','.',3,2},ui::NumberStyle{',','.',0,0}}){
        for(Cash value:{Cash(0),Cash(1),Cash(134),Cash(7000),Cash(123499),Cash(230000000),maxPrice,ceiling}){
            assert(ui::parse(ui::amountText(value,style),ceiling,amount,style) && amount==value);
        }
    }
    for(const char* p:{"-1","0.002","9e2","..","", "999999999999999999999.00","NaN"})assert(!ui::parse(p,ceiling,amount));
    auto folder=std::filesystem::temp_directory_path()/("money-test-"+std::to_string(std::random_device{}()));
    assert(std::filesystem::create_directories(folder));
    {
        // Currency is integer cents. Apply the bonus to the unrounded
        // share and match the native task label to the journal.
        constexpr Cash reward=25000000;
        assert(Session::jobShare(reward,1,10)==27500000);
        assert(Session::jobShare(reward,2,10)==13750000);
        assert(Session::jobShare(reward,3,10)==9166667);
        assert(Session::jobShare(reward,4,10)==6875000);
        assert(Session::jobShare(reward,8,50)==17187500);
        assert(Session::jobShare(1,4,10)==0 && !Session::jobShare(reward,0,10));
        assert(ui::jobPayoutHint(1,10)=="Solo payout = job reward + 10%");
        assert(ui::jobPayoutHint(4,10)=="Payout per player = (job reward / 4 players) + 10%");
        assert(ui::jobPayoutHint(4,23)=="Payout per player = (job reward x 2.30 / 4 players) + 10%");
        auto path=folder/"job-reward";
        auto h=make(path,0,42,"Host",610);
        auto a=make({},1,61,"Alex",611);
        auto b=make({},2,62,"Bea",612);
        auto c=make({},3,63,"Chris",613);
        hi(h,a,1,61);hi(h,b,2,62);hi(h,c,3,63);hi(h,a,1,61);
        assert(h.payoutCrew().count==4 && a.hostPlayerCount==4);
        h.online[4]=61;h.peers[4]=h.peers[1]; // duplicate identity
        h.online[5]=999; // terrain loading
        assert(h.payoutCrew().count==4);
        h.online[4]=0;h.peers[4]={};
        h.collectIncome(0,0);
        h.collectIncome(reward,10000); // first sale was already split by Dirt Town
        assert(h.todo.size()==4);
        h.online[3]=0; // departure during disk flush cannot take away the share
        flush(h);
        for(Id id:{42,61,62,63}){
            assert(h.book->balance(id)==openingFunds+6885000);
            assert(h.book->people.at(id).accrued==6885000);
        }
        hi(h,a,1,61);
        assert(a.hostPlayerCount==3 && a.book->balance(61)==openingFunds+6885000);
        Message back,away;
        h.online[3]=63;
        assert(h.forGuest(1,back) && !back.count && back.playerCount==4);
        h.dispatched(1,back,true);
        h.online[3]=0;
        assert(h.forGuest(1,away) && !away.count && away.playerCount==3);
        h.dispatched(1,away,true);
        a.fromHost(away);a.fromHost(back);
        a.current+=105;a.refreshRoster=true;
        Message ping;
        assert(a.forHost(ping) && ping.type==Hello && !a.refreshRoster);
        assert(a.hostPlayerCount==3);
        back.playerCount=slots+1;assert(!back.valid(back.size()));
        h.online[3]=63;h.peers[3]={}; // returning name without a current handshake
        assert(h.payoutCrew().count==3);
        h.collectIncome(2*reward,10000);flush(h);
        h.collectIncome(2*reward,10000);flush(h);
        for(Id id:{42,61,62})assert(h.book->balance(id)==openingFunds+6885000+9166667);
        assert(h.book->balance(63)==openingFunds+6885000);
        auto replay=make(path,0,42,"Host",620);
        assert(replay.payoutCrew().count==1 && replay.book->balance(61)==h.book->balance(61));
        replay.collectIncome(2*reward,10000);assert(replay.todo.empty());
        puts("PASS equal job shares, 10% bonus, sale isolation, roster changes without transactions, delayed counts and exact replay.");
    }
    {
        auto h=make(folder/"version-host",0,42,"Host",101);
        auto other=make({},1,56,"Player",102);
        hi(h,other,1,56);
        assert(other.hostVersion==buildVersion && h.peers[1].version==buildVersion);
        const auto rows=h.book->journal.size();
        auto c=make({},2,77,"Guest",103);
        ++c.version.minor;
        Message hello,notice,ok,packet;
        h.online[2]=77;
        assert(c.forHost(hello) && hello.version==c.version);
        h.fromGuest(2,77,hello);
        assert(h.forGuest(2,notice) && notice.type==VersionNotice && notice.valid(notice.size()));
        assert(!h.forGuest(2,packet) && !notice.count && !notice.total);
        assert(h.todo.empty() && h.book->journal.size()==rows && !h.book->people.count(77));
        h.dispatched(2,notice,false);
        assert(h.forGuest(2,packet) && notice.request==packet.request);
        auto reject=[&](Message bad){c.fromHost(bad);assert(!c.mismatch() && !c.armed());};
        auto bad=notice;bad.user=56;reject(bad);
        bad=notice;bad.version=c.version;reject(bad);
        bad=notice;++bad.nonce;reject(bad);
        bad=notice;bad.count=1;reject(bad);
        bad=notice;put(bad.key,"MM.off");reject(bad);
        bad=notice;bad.version={};reject(bad);
        bad=notice;bad.request=0;reject(bad);
        c.fromHost(notice);
        assert(c.mismatch() && !c.ready() && !c.armed() && c.blockSpawner());
        assert(c.hostVersion==h.version && c.version!=c.hostVersion);
        c.buy("loader",0);assert(!c.sent);
        c.current+=120000;
        assert(!c.forHost(ok));
        c.versionAccepted=true;
        assert(c.forHost(ok) && ok.valid(ok.size()) && ok.type==VersionOK);
        h.fromGuest(2,77,ok);assert(!h.peers[2].acknowledged);
        h.dispatched(2,packet,true);
        c.fromHost(notice);assert(c.versionAccepted && !c.forHost(ok));
        c.current+=1000;assert(c.forHost(ok));
        h.fromGuest(1,56,ok);assert(!h.peers[1].acknowledged && !h.peers[2].acknowledged);
        h.fromGuest(2,77,ok);assert(h.peers[2].acknowledged);
        assert(!h.forGuest(2,packet));
        hi(h,other,1,56);
        assert(h.book->journal.size()==rows && other.ready());
        auto updated=make({},2,77,"Guest",104);hi(h,updated,2,77);
        h.fromGuest(2,77,ok);updated.fromHost(notice);
        assert(!h.peers[2].acknowledged && !updated.mismatch() && updated.ready());
        auto disabled=make(folder/"different-disabled",0,42,"Host",105,false);
        assert(!disabled.armed());
        disabled.online[2]=77;disabled.fromGuest(2,77,hello);
        assert(!disabled.forGuest(2,packet) && !disabled.incompatible(disabled.peers[2]));
        puts("PASS version protocol, wrong and missing notices, no ledger, dropped ACK, second guest, rejoin and disabled host.");
    }
    {
        // No mod on the host. Discovery must not take over the game, even
        // after many unanswered Hellos. Exercise a late host on the same join.
        auto guest=make({},4,902,"Guest",733);
        Message hello;
        for(int i=0;i<100;++i){
            guest.current+=60000;
            assert(guest.forHost(hello) && hello.type==Hello && hello.nonce==733);
            assert(guest.unconfirmedGuest() && !guest.armed() && !guest.accepting());
            assert(!guest.blockSpawner() && !guest.rescueActive() && !guest.ready());
        }
        auto host=make(folder/"delayed-host",0,42,"Host",1234);
        host.current=guest.current;
        assert(host.edit(Spawner,1));flush(host);
        host.online[4]=902;host.fromGuest(4,902,hello);flush(host);
        Message response;assert(host.forGuest(4,response));
        assert(!strcmp(response.key,"MM.armed") && response.count<response.total);
        auto unsolicited=make({},4,902,"Guest",733);
        unsolicited.fromHost(response);
        assert(unsolicited.unconfirmedGuest() && !unsolicited.armed() && !unsolicited.epoch);
        auto bad=response;bad.nonce++;guest.fromHost(bad);
        bad=response;bad.user++;guest.fromHost(bad);
        bad=response;bad.key[0]=0;guest.fromHost(bad);
        assert(guest.unconfirmedGuest() && !guest.blockSpawner() && !guest.failure);
        guest.fromHost(response);
        assert(guest.armed() && !guest.ready() && guest.blockSpawner());
        while(host.forGuest(4,response))guest.fromHost(response);
        assert(guest.armed() && guest.ready() && guest.blockSpawner());
        guest.current+=60000;
        assert(!guest.ready() && guest.armed() && guest.blockSpawner());
        hi(host,guest,4,902);assert(guest.armed() && guest.ready());
        auto nextJoin=make({},4,902,"Guest",734);
        assert(nextJoin.forHost(hello) && hello.nonce==734);
        nextJoin.fromHost(response);
        assert(nextJoin.unconfirmedGuest() && !nextJoin.armed() && !nextJoin.blockSpawner());
        puts("PASS slot 4, 100 silent requests, stale and unknown replies, delayed host, replay, link loss and rejoin.");
    }
    {
        auto profile=folder/"player",saves=folder/"saves";
        std::filesystem::create_directories(profile);
        std::filesystem::create_directories(saves);
        auto pointer=profile/"DirtTownMoneyMatters-42.last";
        auto runNormal=[&](Path side){
            Session h;h.begin(true,42,111,"Host",0,side,{},profile);
            flush(h);
            assert(h.ordinary && h.ready() && !h.armed() && !h.failure && !h.edit(SystemMode,1));
            Session guest;guest.begin(false,51,112,"Guest",1,{});
            hi(h,guest,1,51);
            assert(!guest.armed() && !guest.blockSpawner() && guest.ready());
            h.identify(51,"Updated name");flush(h);hi(h,guest,1,51);
            assert(!h.io && !h.failure && !guest.armed());
            assert(!std::filesystem::exists(pointer));
        };
        auto side=saves/"player-test.112.save.DirtTownMoneyMatters";
        auto original=saves/"player-test.112.save";
        std::ofstream(original)<<"regular map";
        runNormal(side);runNormal(side);
        assert(!std::filesystem::exists(side));
        // Reproduce cleanup of an old, inactive sidecar and its pointer.
        Session legacy;legacy.begin(true,42,113,"Host",0,side,{},profile,MapOpen::CreateLegacy);
        flush(legacy);assert(!legacy.armed() && std::filesystem::exists(pointer));
        std::filesystem::remove(pointer);
        auto bytes=[](const Path& f){std::ifstream in(f,std::ios::binary);return string(std::istreambuf_iterator<char>(in),{});};
        auto old=bytes(side);assert(!old.empty());
        runNormal(side);assert(bytes(side)==old);
        std::filesystem::remove(side);
        runNormal(side);
        auto other=saves/"workshop-3855973040.save.DirtTownMoneyMatters";
        runNormal(other);
        assert(!std::filesystem::exists(side) && !std::filesystem::exists(other) && bytes(original)=="regular map");
        puts("PASS normal games, name updates and guest joins create no files. Archived ledgers and .last stay absent.");
    }
    {
        auto file=folder/"arming";
        auto h=make(file,0,42,"Tim",1300,false);
        assert(h.ready() && !h.armed() && !h.blockSpawner() && !h.activeForwarding());
        assert(!h.edit(Price,15000,0,"loader") && !h.edit(Spawner,1));
        assert(!h.startingFundsLocked(42));
        h.buy("loader",110000);assert(!h.sent && h.todo.empty());
        constexpr int count=16;
        vector<Session> clients;
        for(int i=1;i<count;i++)clients.push_back(make({},i,400+i,"Guest",1400+i));
        auto sync=[&](bool enabled,bool block){
            for(int i=1;i<count;i++){
                auto& c=clients[i-1];hi(h,c,i,400+i);
                assert(c.armed()==enabled && c.blockSpawner()==block && !c.edit(SystemMode,!enabled));
                c.appliedFrame(block);hi(h,c,i,400+i);
                assert(h.peers[i].modeAck==h.book->modeRevision && h.modeConfirmed(i));
            }
        };
        sync(false,false);
        assert(h.edit(SystemMode,1) && !h.edit(SystemMode,1));flush(h);
        assert(h.armed() && h.edit(Spawner,1) && h.edit(Price,45000,0,"loader"));flush(h);
        sync(true,true);
        auto& guest=clients.front();
        guest.buy("loader",45000);hi(h,guest,1,401);
        assert(h.book->owns(401,"loader") && h.book->balance(401)==openingFunds-45000);
        auto& late=clients.back();late.buy("loader",45000);
        Message oldRequest;late.lastTry=0;assert(late.forHost(oldRequest) && oldRequest.type==Request);
        auto active=make(file,0,42,"Tim",1600,false);
        assert(active.armed() && active.blockSpawner() && active.book->owns(401,"loader"));
        assert(!h.edit(SystemMode,0));
        h.wallTime=[](){return int64_t(std::time(nullptr))+ruleLockSeconds;};
        assert(h.edit(SystemMode,0));flush(h);sync(false,false);
        assert(!h.book->eligible() && h.book->disableSpawner && !h.book->feesActive());
        auto paused=make(file,0,42,"Tim",1700,false);
        assert(!paused.armed() && !paused.blockSpawner() && paused.book->owns(401,"loader"));
        auto reconnect=make({},18,777,"Late",2000);hi(h,reconnect,18,777);
        assert(!reconnect.armed() && !reconnect.blockSpawner() && reconnect.book->history.size()==1);
        assert(h.edit(SystemMode,1));flush(h);sync(true,true);
        oldRequest.request++;h.fromGuest(count-1,400+count-1,oldRequest);flush(h);
        assert(h.peers[count-1].result==Denied && h.book->history.size()==1);
        assert(h.book->owns(401,"loader") && h.book->balance(401)==openingFunds-45000);
        assert(guest.book->owns(401,"loader") && guest.book->price(guest.items.at("loader"))==45000);
        // An existing pre-switch save with a real account must stay active.
        auto legacy=folder/"legacy-active";
        Record join;join.kind=Join;join.user=42;join.money=openingFunds;put(join.key,"opening");put(join.name,"Tim");join.seal(1);
        assert(Job::launch(legacy,join)->good);
        auto upgrade=make(legacy,0,42,"Tim",2345,false);
        assert(upgrade.ready() && upgrade.armed() && !upgrade.book->modeRevision);
        auto oldGuest=make({},1,56,"Guest",2348);hi(upgrade,oldGuest,1,56);
        assert(!upgrade.modeConfirmed(1));oldGuest.appliedFrame(false);hi(upgrade,oldGuest,1,56);
        assert(upgrade.modeConfirmed(1));upgrade.current+=8001;assert(!upgrade.modeConfirmed(1));
        assert(upgrade.edit(SystemMode,0));flush(upgrade);
        assert(!make(legacy,0,42,"Tim",2346,false).armed());
        std::cout<<"PASS: off on new maps, on for old saves, 15 guest acknowledgments, late join, stale request, retained accounts and off/on reload.\n";
    }
    {
        // An older host changed funds after buying but before spawning.
        // Restore the exact historic balance and reject any new adjustment.
        const auto old=folder/"historic-funding-change";
        auto host=make(old,0,42,"Host",3701);
        host.buy("loader",110000);
        assert(!host.startingFundsLocked(42) && host.edit(Start,150000,42));
        flush(host);
        assert(host.book->people.at(42).start==openingFunds && host.book->balance(42)==openingFunds-110000);
        assert(host.startingFundsLocked(42) && !host.edit(Start,130000,42));
        Record amount;amount.kind=Start;amount.user=42;amount.money=130000;
        amount.seal(host.book->journal.size()+1);
        assert(!host.book->accepts(amount) && !host.book->apply(amount));
        assert(Job::launch(old,amount)->good);
        Record block;block.kind=Spawner;block.money=1;block.when=std::time(nullptr);
        block.seal(amount.serial+1);assert(Job::launch(old,block)->good);
        auto back=make(old,0,42,"Host",3702);
        assert(back.ready() && back.startingFundsLocked(42) && back.book->balance(42)==20000);
        assert(back.blockSpawner() && !back.book->spawnerUnlockAt && back.edit(Spawner,0));
        flush(back);
        auto guest=make({},1,73,"Guest",3703);hi(back,guest,1,73);
        assert(guest.startingFundsLocked(42) && !guest.startingFundsLocked(73) && guest.book->balance(42)==20000);
        assert(!back.edit(Start,140000,42) && back.edit(Start,300000,73));flush(back);
        const auto before=deliveries;
        supplyOk=false;guest.buy("pipe",9000);hi(back,guest,1,73);
        assert(!back.startingFundsLocked(73) && back.edit(Start,200000,73));flush(back);
        supplyOk=true;guest.buy("pipe",9000);hi(back,guest,1,73);
        assert(back.startingFundsLocked(73) && guest.startingFundsLocked(73) && !back.edit(Start,200000,73));flush(back);
        assert(back.book->balance(73)==191000 && deliveries==before+2);
        guest.buy("loader",110000);hi(back,guest,1,73);
        assert(guest.book->owns(73,"loader") && back.book->balance(73)==81000);
        deliveries=before;
        for(auto group:{Category::Attachments,Category::Trailers}){
            auto buyer=make(folder/("purchase-"+std::to_string(int(group))),0,42,"Host",3704);
            buyer.items["item"]={"item","Item",1000,group};
            buyer.buy("item",999);flush(buyer);
            assert(!buyer.startingFundsLocked(42) && buyer.edit(Start,150000,42));flush(buyer);
            buyer.buy("item",1000);flush(buyer);
            assert(buyer.startingFundsLocked(42) && !buyer.edit(Start,150000,42));flush(buyer);
            buyer.buy("loader",110000);flush(buyer);
            assert(buyer.startingFundsLocked(42) && !buyer.edit(Start,120000,42));
            buyer.items["second"]={"second","Another loader",5000,Category::Vehicles};
            buyer.buy("second",5000);flush(buyer);
            assert(buyer.book->owns(42,"second") && buyer.book->balance(42)==34000);
        }
        puts("PASS the first purchase of any item locks starting funds. Further purchases work. Legacy edits, F10, deliveries, attachments and trailers passed.");
    }
    {
        static int64_t t=1797508800;
        const auto start=t;
        auto file=folder/"attached";
        auto h=make(file,0,42,"Host",830),c=make({},1,61,"Guest",831);
        h.wallTime=[](){return t;};
        assert(!h.blockQuickChange() && !h.edit(AttachmentRule,1) && !c.blockQuickChange());
        // Put the toggle beyond the first three-row network packet.
        for(int i=0;i<5;++i){assert(h.edit(Price,100000+i,0,"loader"));flush(h);}
        h.attachmentSupported=true;
        assert(h.edit(AttachmentRule,1) && h.blockQuickChange());
        assert(!h.edit(AttachmentRule,1) && !h.edit(AttachmentRule,0) && !h.edit(SystemMode,0));
        t+=5;flush(h);
        Message hello,part;
        c.current=h.current+=2222;h.online[1]=61;
        assert(c.forHost(hello));h.fromGuest(1,61,hello);flush(h);
        assert(!c.blockQuickChange() && h.forGuest(1,part) && part.count<part.total);
        h.dispatched(1,part,true);c.fromHost(part);
        assert(!c.ready() && !c.book->attached && c.blockQuickChange());
        hi(h,c,1,61);
        const auto until=start+ruleLockSeconds;
        assert(h.book->attachmentUnlockAt==until && c.book->attachmentUnlockAt==until);
        assert(h.blockQuickChange() && c.blockQuickChange() && !c.edit(AttachmentRule,0));
        assert(!h.blockSpawner() && !h.rescueActive() && !h.edit(SystemMode,0));
        auto other=make(folder/"separate-contract",0,42,"Host",832);
        assert(!other.blockQuickChange() && !other.book->rulesLockedUntil());
        auto back=make(file,0,42,"Host",833),late=make({},2,63,"Late",834);
        back.attachmentSupported=true;back.wallTime=h.wallTime;
        t=until-1;hi(back,late,2,63);
        assert(back.blockQuickChange() && late.blockQuickChange() && !back.edit(AttachmentRule,0));
        assert(back.edit(Spawner,1));flush(back);
        t=until;
        assert(back.blockQuickChange() && back.edit(AttachmentRule,0) && back.blockQuickChange());
        flush(back);hi(back,late,2,63);
        assert(!back.blockQuickChange() && !late.blockQuickChange() && !back.book->attachmentUnlockAt);
        assert(back.blockSpawner() && !back.edit(Spawner,0) && !back.edit(SystemMode,0));
        puts("PASS attachment rule, pending save, host clock, late join, restart, separate ledger and independent 24-hour locks.");
    }
    {
        static int64_t simulatedUTC=1797508800;
        constexpr int64_t day=86400;
        const auto start=simulatedUTC;
        auto wall=[](){return simulatedUTC;};
        auto file=folder/"rescue-lock";
        auto h=make(file,0,42,"Host",909),g=make({},8,71,"Guest",910);
        h.wallTime=wall;h.rescueSupported=true;
        assert(h.edit(RescueRule,1) && !h.edit(RescueRule,1) && !h.edit(RescueRule,0));
        assert(!h.book->rescues && h.pendingSetting(RescueRule)->when==start);
        assert(!h.edit(SystemMode,0));
        simulatedUTC+=15; // a slow save must not shift the deadline
        h.advance(give);
        assert(!h.edit(RescueRule,0));
        flush(h);hi(h,g,8,71);
        assert(h.book->rescues && h.book->rescueUnlockAt==start+day);
        assert(g.book->rescues && g.book->rescueUnlockAt==h.book->rescueUnlockAt);
        assert(g.book->rescueLockLeft(g.now())==day-15 && !g.edit(RescueRule,0));
        assert(!h.edit(RescueRule,1) && !h.edit(RescueRule,0));
        h.current+=day*2000; // simulation uptime is independent of real time
        assert(h.book->rescueLockLeft(h.now())==day-15 && !h.edit(RescueRule,0));
        assert(h.edit(Spawner,1) && h.blockSpawner() && !h.edit(Spawner,0));
        simulatedUTC+=5;flush(h);assert(h.book->disableSpawner && h.book->spawnerUnlockAt==start+day+15);
        assert(!h.edit(Spawner,0));
        auto other=make(folder/"other-map",0,42,"Host",911);
        assert(!other.book->rescues && !other.book->rescueUnlockAt && !other.book->disableSpawner && !other.book->spawnerUnlockAt);
        simulatedUTC=start+day-1;
        auto resumed=make(file,0,42,"Host",912);
        resumed.wallTime=wall;resumed.rescueSupported=true;
        assert(resumed.book->rescues && resumed.book->rescueLockLeft(resumed.now())==1);
        Record early;early.kind=RescueRule;early.when=start+day;
        assert(!resumed.enqueue(early)); // an incoming timestamp cannot bypass the host
        early.when=simulatedUTC;early.seal(uint32_t(resumed.book->journal.size()+1));
        assert(!resumed.book->accepts(early) && !resumed.edit(RescueRule,0));
        early.kind=SystemMode;early.seal(uint32_t(resumed.book->journal.size()+1));
        assert(!resumed.book->accepts(early) && !resumed.edit(SystemMode,0));
        auto lockTest=make(file,0,42,"Host",3001,false);lockTest.wallTime=wall;
        assert(!lockTest.edit(SystemMode,0));
        hi(resumed,g,8,71);assert(g.book->rescueLockLeft(g.now())==1);
        simulatedUTC++;
        assert(!resumed.book->rescueLockLeft(resumed.now()) && resumed.book->rescues);
        assert(!lockTest.edit(SystemMode,0) && !lockTest.edit(Spawner,0));
        assert(g.book->spawnerUnlockAt==start+day+15 && !g.edit(Spawner,0));
        assert(resumed.book->spawnerLockLeft(simulatedUTC)==15);
        simulatedUTC+=14;assert(!lockTest.edit(Spawner,0));
        simulatedUTC++;assert(lockTest.edit(Spawner,0) && !lockTest.edit(SystemMode,0));
        lockTest.todo.clear();assert(lockTest.edit(SystemMode,0));
        lockTest.todo.clear();
        assert(resumed.edit(RescueRule,0));flush(resumed);hi(resumed,g,8,71);
        assert(!resumed.book->rescues && !resumed.book->rescueUnlockAt && !g.book->rescues);
        assert(resumed.edit(Spawner,0));flush(resumed);hi(resumed,g,8,71);
        assert(!resumed.blockSpawner() && !g.blockSpawner() && !resumed.book->spawnerUnlockAt);
        assert(resumed.edit(RescueRule,1));flush(resumed);
        assert(resumed.book->rescueUnlockAt==start+2*day+15);
        simulatedUTC+=day+60;
        auto back=make(file,0,42,"Host",913);back.wallTime=wall;
        assert(back.book->rescues && !back.book->rescueLockLeft(back.now()) && back.edit(RescueRule,0));
        flush(back);assert(!back.book->rescues);
        // A 0.1.11 host never agreed to a lock. Preserve that state on upgrade.
        auto legacy=folder/"rescue-before-confirmation";
        Record old;old.kind=RescueRule;old.money=1;old.when=simulatedUTC-5;old.seal(1);
        assert(Job::launch(legacy,old)->good);
        auto unlocked=make(legacy,0,42,"Host",914);unlocked.wallTime=wall;
        assert(unlocked.book->rescues && !unlocked.book->rescueUnlockAt && unlocked.edit(RescueRule,0));
        flush(unlocked);assert(!unlocked.book->rescues);
        std::cout<<"PASS: 24-hour rescue lock, delayed flush, independent maps, host clock, guest sync, restart, 23:59:59 refusal, 24:00:00 unlock, renewal and legacy saves.\n";
    }
    {
        assert(ui::cash(-100001,comma)=="-$1.000,01" && ui::cash(-1)=="-$0.01");
        assert(rescueSeconds(200000)==900 && rescueSeconds(200000.01)==1800);
        auto file=folder/"rescue-replay";
        auto h=make(file,0,42,"Chris",505);
        auto c=make({},7,89,"Alex",408);
        hi(h,c,7,89);
        assert(!h.edit(RescueRule,1));h.rescueSupported=true;assert(h.edit(RescueRule,1));
        assert(h.edit(Start,210000,89));flush(h);
        c.buy("loader",110000);hi(h,c,7,89);
        assert(h.book->owns(89,"loader") && h.startingFundsLocked(89));
        assert(!h.edit(Start,300000,89) && !h.edit(Start,openingFunds,89) && h.edit(Start,1900000,42));
        flush(h);hi(h,c,7,89);
        assert(c.startingFundsLocked(89) && h.book->balance(89)==100000 && !h.startingFundsLocked(42));
        Record edit;edit.kind=Start;edit.user=89;edit.money=openingFunds;edit.seal(uint32_t(h.book->journal.size()+1));
        assert(!h.book->accepts(edit) && !h.enqueue(edit));
        RescueWatch host,guest;
        host.resetIfNeeded(h);guest.resetIfNeeded(c);
        const char* key="loader_1";
        assert(c.book->rescues && !c.edit(RescueRule,0));
        host.observe(h,key,1,7,89,200000);guest.observe(c,key,1,7,89,0);
        c.current=h.current+=500;
        guest.observe(c,key,0,7,89,0);
        Message report;assert(c.forHost(report) && report.type==TipReport && report.valid(report.size()));
        Message forged=report;forged.user=42;
        h.fromGuest(7,89,forged);assert(h.reports[7].key.empty());
        forged=report;forged.epoch++;
        h.fromGuest(7,89,forged);assert(h.reports[7].key.empty());
        h.fromGuest(7,89,report);
        assert(h.reports[7].driver==89 && h.todo.empty());
        // The guest stepped out before the next replicated orientation arrived.
        host.observe(h,key,0,-1,0,200000);
        host.observe(h,key,-.8,0,42,200000);
        assert(h.todo.size()==1 && h.todo.front().row.user==89 && h.todo.front().row.money==900);
        flush(h);hi(h,c,7,89);
        assert(c.book->incidents.at(key).user==89);
        h.online[7]=0;
        host.observe(h,key,-.6,0,42,200000);assert(h.todo.empty());
        auto& incident=h.book->incidents.at(key);
        incident.when=h.now()-899;
        host.observe(h,key,-.6,-1,0,200000);assert(h.todo.empty());
        // Store a time-shifted start to exercise the full persistence path without sleeping.
        incident.when=h.now()-901;
        auto& row=h.book->journal.at(incident.serial-1);
        row.when=incident.when;row.seal(row.serial);
        {std::fstream out(file,std::ios::in|std::ios::out|std::ios::binary);
         out.seekp((row.serial-1)*sizeof(row));out.write((char*)&row,sizeof(row));assert(out);}
        auto again=make(file,0,42,"Chris",602);
        host.resetIfNeeded(again);
        assert(again.startingFundsLocked(89) && !again.edit(Start,2040000,89));
        host.observe(again,key,NAN,-1,0,0);assert(again.todo.empty());
        host.observe(again,key,-.8,0,42,200000);
        host.observe(again,key,-.9,-1,0,200000);assert(again.todo.size()==1);
        flush(again);assert(again.book->balance(89)==-900000 && again.book->balance(42)==1900000);
        auto back=make(file,0,42,"Chris",603);
        host.resetIfNeeded(back);host.observe(back,key,-.4,-1,0,200000);
        assert(back.book->incidents.at(key).kind==Penalty && back.todo.empty() && back.book->balance(89)==-900000);
        auto reconnect=make({},1,89,"Alex",129);
        hi(back,reconnect,1,89);assert(reconnect.book->balance(89)==-900000 && reconnect.startingFundsLocked(89));
        Record pay;pay.kind=Earn;pay.user=89;pay.money=5000;assert(back.enqueue(pay));flush(back);
        assert(back.book->balance(89)==-895000);
        host.observe(back,key,.88,-1,0,0);flush(back);assert(back.book->incidents.empty());
        host.observe(back,key,1,0,42,200001);
        host.observe(back,key,-.01,0,42,200001);flush(back);
        assert(back.book->incidents.at(key).money==1800 && back.book->incidents.at(key).user==42);
        host.observe(back,key,1,-1,0,0);flush(back);
        assert(back.book->incidents.empty() && back.book->balance(42)==1900000);
        host.observe(back,"already_down",-1,0,42,1);assert(back.todo.empty());
        for(int i=0;i<16;i++){
            string k="loader_"+std::to_string(i);
            host.observe(back,k,1,0,42,51000);host.observe(back,k,0,0,42,51000);
        }
        flush(back);assert(back.book->incidents.size()==16);
        back.rescueSupported=true;assert(!back.edit(RescueRule,0));
        assert(back.book->incidents.size()==16);
        back.wallTime=[](){return int64_t(std::time(nullptr))+ruleLockSeconds;};
        assert(back.edit(RescueRule,0));flush(back);
        assert(!back.book->rescues && back.book->incidents.empty());
        std::cout<<"PASS: locks, guest reports, seat changes, limits, recovery, 16 simultaneous tips, disconnect, negative balance and no duplicate charge on replay.\n";
    }

    {
        auto h=make(folder/"contact.save.DirtTownMoneyMatters",0,42,"Chris",765);
        h.rescueSupported=true;assert(h.edit(RescueRule,1));flush(h);
        static int64_t clock=2000000000;
        h.wallTime=[](){return clock;};
        auto& cases=h.book->incidents;
        auto funds=h.book->balance(42);
        RescueWatch watch;watch.resetIfNeeded(h);
        Condition reading;reading.point={12,34,true};reading.spinning=true;
        auto poll=[&](int contact,int total,int n=1){
            reading.grounded=contact;reading.wheels=total;
            while(n--){
                h.current+=250;
                watch.observe(h,"loader_9",1,0,42,20000,reading);
                flush(h);
            }
        };
        // A pre-update timer with all wheels down, now past its deadline.
        Record saved;saved.kind=Overturn;saved.user=42;saved.money=900;saved.when=clock-901;
        put(saved.key,"loader_9");put(saved.name,"stuck 1200 3400 4 4");
        assert(h.enqueue(saved));flush(h);assert(cases.size()==1);
        poll(4,4);assert(cases.size()==1 && h.book->balance(42)==funds);
        poll(4,4);assert(cases.empty() && h.book->balance(42)==funds);
        poll(4,4,20);assert(cases.empty());
        poll(3,4,12);assert(cases.empty());poll(3,4);
        assert(cases.size()==1 && cases.begin()->second.when==clock+15);
        clock+=916;
        poll(-1,0,4);poll(2,6,4);assert(cases.size()==1 && h.book->balance(42)==funds);
        reading.point.x+=3;poll(-1,0);assert(cases.empty() && h.book->balance(42)==funds);
        poll(2,4,14);assert(cases.size()==1);
        clock+=916;poll(2,4,3);
        assert(h.book->balance(42)==funds-rescueFee);
        std::cout<<"PASS: supported old warning clears free, missing contacts cannot bill, verified stranding charges once.\n";
    }
    {
        auto file=folder/"flood.save.DirtTownMoneyMatters";
        auto h=make(file,0,42,"Chris",800),c=make({},1,89,"Alex",801);
        h.rescueSupported=true;assert(h.edit(RescueRule,1));flush(h);hi(h,c,1,89);
        RescueWatch watch,guest;watch.resetIfNeeded(h);guest.resetIfNeeded(c);
        Condition dry,wet,unknown;
        wet.flooded=true;unknown.engineKnown=false;
        string key="loader_9";
        auto& cases=h.book->incidents;
        // No first sight charge for a vehicle someone found underwater.
        watch.observe(h,key,NAN,1,89,200001,wet);
        watch.observe(h,key,1,1,89,200001,wet);
        assert(h.todo.empty());
        watch.observe(h,key,NAN,1,89,200001,dry);
        guest.observe(c,key,NAN,1,89,0,dry);
        c.current=h.current+=250;
        guest.observe(c,key,NAN,1,89,0,wet);
        Message report;assert(c.forHost(report) && report.type==TipReport);
        // A guest may exit during replication. Neither the guest report
        // nor a missing reading by itself can start the host's timer.
        h.fromGuest(1,89,report);assert(h.todo.empty());
        watch.observe(h,key,NAN,-1,0,200001,unknown);assert(h.todo.empty());
        watch.observe(h,key,NAN,-1,0,200001,wet);flush(h);
        auto first=cases.at(key);
        assert(first.money==1800 && first.user==89 && !strcmp(first.name,"flooded"));
        hi(h,c,1,89);assert(c.book->incidents.at(key).serial==first.serial);
        watch.observe(h,key,0,0,42,200001,wet);
        watch.observe(h,key,0,0,42,200001,dry);
        watch.observe(h,key,NAN,-1,0,200001,dry);
        assert(h.todo.empty() && cases.at(key).serial==first.serial);
        watch.observe(h,key,1,-1,0,200001,dry);flush(h);
        assert(cases.empty() && h.book->balance(89)==openingFunds);
        // Opposite order. Righting a tipped vehicle does not cancel the
        // remaining flood, or create a second timer when it tips again.
        watch.observe(h,key,1,1,89,200000,dry);
        watch.observe(h,key,0,1,89,200000,dry);flush(h);
        auto original=cases.at(key);
        watch.observe(h,key,1,-1,0,200000,wet);
        watch.observe(h,key,1,-1,0,200000,unknown);
        assert(h.todo.empty() && cases.at(key).serial==original.serial);
        watch.observe(h,key,1,-1,0,200000,dry);flush(h);assert(cases.empty());
        watch.observe(h,key,1,1,89,200000,dry);
        watch.observe(h,key,1,1,89,200000,wet);flush(h);
        auto saved=cases.at(key);
        assert(saved.money==900 && saved.user==89 && !strcmp(saved.name,"flooded"));
        auto back=make(file,0,42,"Chris",802);
        watch.resetIfNeeded(back);
        static int64_t clock;
        clock=saved.when+899;back.wallTime=[](){return clock;};
        watch.observe(back,key,NAN,-1,0,0,wet);assert(back.todo.empty());
        ++clock;
        watch.observe(back,key,1,-1,0,0,unknown);assert(back.todo.empty());
        watch.observe(back,key,NAN,-1,0,0,wet);
        watch.observe(back,key,0,-1,0,0,wet);assert(back.todo.size()==1);
        flush(back);
        assert(back.book->incidents.at(key).kind==Penalty && back.book->balance(89)==openingFunds-rescueFee);
        assert(back.book->balance(42)==openingFunds);
        watch.observe(back,key,NAN,0,42,0,wet);assert(back.todo.empty());
        watch.observe(back,key,1,-1,0,0,dry);flush(back);
        auto final=make(file,0,42,"Chris",803);
        assert(final.book->incidents.empty() && final.book->balance(89)==openingFunds-rescueFee);
        puts("PASS independent flooding, guest exit, recovery, mixed hazards, restart and single fee at expiry.");
    }

    {
        auto file=folder/"voluntary.save.DirtTownMoneyMatters";
        auto h=make(file,0,42,"Chris",700),c=make({},8,89,"Alex",701);
        h.rescueSupported=true;assert(h.edit(RescueRule,1));flush(h);hi(h,c,8,89);
        RescueWatch watch;watch.resetIfNeeded(h);
        string key="loader_8";
        auto tip=[&](){
            watch.observe(h,key,1,8,89,18000);
            Condition wet;wet.flooded=true;
            watch.observe(h,key,0,8,89,18000,wet);flush(h);
            watch.observe(h,key,1,-1,0,18000,wet);assert(h.todo.empty());
            hi(h,c,8,89);
            auto& item=c.book->incidents.at(key);
            assert(item.kind==Overturn && item.user==89 && c.book->incidents.size()==1);
            c.recovery={key,item.serial,c.epoch,0,0,true,false};
        };
        tip();
        assert(!c.confirmRecovery());c.recovery.checked=true;
        assert(c.confirmRecovery() && !c.confirmRecovery());
        Message m;c.current+=80;assert(c.forHost(m) && m.type==AcceptRecovery && m.valid(m.size()));
        Message bad=m;
        ++bad.nonce;h.fromGuest(8,89,bad);
        bad=m;++bad.epoch;h.fromGuest(8,89,bad);
        bad=m;bad.user=42;h.fromGuest(8,89,bad);
        bad=m;--bad.total;h.fromGuest(8,89,bad);
        bad=m;bad.quote=1;h.fromGuest(8,89,bad);
        assert(!h.acceptFee(42,key,m.total,"respawn") && h.todo.empty());
        assert(!h.acceptFee(89,key,m.total,"whatever"));
        h.fromGuest(8,89,m);h.fromGuest(8,89,m);
        assert(h.todo.size()==1);h.advance(give);h.fromGuest(8,89,m);
        assert(h.todo.empty());flush(h);hi(h,c,8,89);
        assert(c.incident() && c.incident()->kind==Penalty && !c.confirmRecovery());
        assert(c.book->balance(89)==openingFunds-rescueFee && h.book->balance(42)==openingFunds);
        auto reloaded=make(file,0,42,"Chris",715);
        assert(reloaded.book->incidents.at(key).kind==Penalty && reloaded.book->balance(89)==openingFunds-rescueFee);
        h.fromGuest(8,89,m);assert(h.todo.empty());
        watch.observe(h,key,1,-1,0,18000);flush(h);tip();
        h.fromGuest(8,89,m);assert(h.todo.empty());
        // A pending free recovery takes precedence over a late click.
        watch.observe(h,key,1,-1,0,18000);
        assert(!h.acceptFee(89,key,c.recovery.serial,"despawn"));flush(h);hi(h,c,8,89);
        assert(!c.incident() && c.book->balance(89)==openingFunds-rescueFee);
        tip();
        // Timeout and confirmation race. Only one transaction is accepted.
        auto& saved=h.book->incidents.at(key);saved.when=h.now()-910;
        watch.observe(h,key,0,-1,0,18000);assert(h.todo.size()==1);
        assert(!h.acceptFee(89,key,c.recovery.serial,"respawn"));
        saved.when=h.now();
        h.todo.clear();
        assert(h.acceptFee(89,key,c.recovery.serial,"respawn"));
        saved.when=h.now()-910;
        watch.observe(h,key,0,-1,0,18000);assert(h.todo.size()==1);flush(h);
        assert(h.book->balance(89)==openingFunds-2*rescueFee);
        assert(h.book->poolActivity.empty() && c.book->poolActivity.empty());
        std::cout<<"PASS: voluntary recovery in slot 8, identity, nonce, old timer, duplicate, timeout race, recovery and restart.\n";
    }
    auto a=folder/"a.save.DirtTownMoneyMatters",b=folder/"b.save.DirtTownMoneyMatters";
    {
        namespace val=valuation;
        auto p=folder/"test-pack";std::filesystem::create_directory(p);
        std::ofstream(p/"mod.toml")<<"[[item]]\nid = \"big_loader\"\nfile = \"loader_model.toml\"\n";
        std::ofstream(p/"loader_model.toml")<<"[dimensions]\nlength=14\nwidth=4\nheight=5\n"
            "[[body]]\nmass=22_000\n[[body]]\nmass=17500\n[wheels]\nmass=125\n[[axle]]\n[[axle]]\n";
        std::ofstream(p/"loader_model.jpg")<<"sample";
        val::Inputs inputs={{"big_loader",Category::Vehicles,p,{},true},{"bucket",Category::Attachments,p,{},true},
                            {"stock",Category::Vehicles,p,{},false},{"trailer",Category::Trailers,p,{},true}};
        auto files=art::files(Item{"big_loader","Loader",0,Category::Vehicles,false,true},p/"big_loader.jpg",{});
        assert(files.size()==1 && files.front()==art::utf8(p/"loader_model.jpg"));
        auto v=val::evaluate(inputs[0]);
        assert(v.spec.kg==40000 && v.spec.massRead && v.spec.sizeRead && v.spec.length==14);
        assert(v.price==25100000);
        auto heavy=v.spec;heavy.kg=300000;
        assert(val::calculate(heavy,Category::Vehicles)>v.price);
        assert(val::calculate(heavy,Category::Vehicles)<100000000);
        assert(val::calculate({1,1,1,1},Category::Vehicles)==9000000);
        assert(val::calculate({20000,10,4,3},Category::Vehicles)==15000000);
        assert(val::calculate({45000,10,6,5},Category::Vehicles)==27000000);
        assert(val::calculate({100000,14,10,5},Category::Vehicles)==65000000);
        assert(val::calculate({135000,18,10,5},Category::Vehicles)==80000000);
        assert(val::calculate({180000,20,10,5},Category::Vehicles)==100000000);
        assert(val::calculate({250000,25,10,6},Category::Vehicles)==110000000);
        assert(val::calculate({350000,35,10,10},Category::Vehicles)==maxPrice);
        assert(val::calculate({230000,18,7.5,7.8},Category::Vehicles)==102800000);
        assert(val::calculate({350000,34.6,10,10},Category::Vehicles)<maxPrice);
        assert(val::calculate({45000,14,4,5},Category::Vehicles)>v.price);
        assert(val::calculate({40000,14,5,5},Category::Vehicles)>v.price);
        assert(val::calculate({40000,14,4,6},Category::Vehicles)>v.price);
        assert(val::calculate({250000,35,10,10},Category::Vehicles)>110000000);
        assert(val::calculate({1200000,40,20,20},Category::Vehicles)==maxPrice);
        assert(val::calculate({5000000,100,40,30},Category::Vehicles)==maxPrice);
        assert(val::calculate({1200000,19.999,10,5},Category::Vehicles)<100000000);
        assert(val::calculate({179999,40,20,20},Category::Vehicles)<100000000);
        assert(val::calculate({250000,35,10,10},Category::Attachments)==0);
        for(double kg:{1000.,20000.,75000.,100000.,119999.,120000.,134999.,135000.,179999.,180000.,225000.,249999.,250000.,350000.,450000.,1200000.,2000000.}){
            Cash previous=0;
            for(int i=1;i<=17000;i++){
                auto price=val::calculate({kg,double(i),1,1},Category::Vehicles);
                assert(price>=9000000 && price<=maxPrice && price>=previous);
                assert((price>=100000000)==(kg>=180000 && i>=1000));
                if(kg>1)assert(val::calculate({kg-1,double(i),1,1},Category::Vehicles)<=price);
                previous=price;
            }
        }
        auto bigger=v.spec;bigger.length+=4;assert(val::calculate(bigger,Category::Vehicles)>v.price);
        auto estimated=val::evaluate(inputs[1]);
        assert(!estimated.spec.massRead && !estimated.spec.sizeRead && estimated.price==0 && val::evaluate(inputs[2]).price==0 && val::evaluate(inputs[3]).price==0);
        auto mesh=p/"mini.mesh";
        auto write=[&](uint32_t n){
            std::ofstream f(mesh,std::ios::binary);
            uint32_t head[]={0x4d474944,3,0,0,n,0};
            float points[14]={-2,-1,-7,0,0,0,0,2,4,7};
            f.write((char*)head,sizeof head);f.write((char*)points,sizeof points);
        };
        val::Physical spec{};
        write(4000);assert(!val::bounds(mesh,spec));
        write(2);assert(val::bounds(mesh,spec) && spec.length==14 && spec.height==5 && spec.width==4);
        auto file=folder/"pricing";
        Session test;
        test.items.emplace("bucket",Item{"bucket","Bucket",0,Category::Attachments});
        test.items.emplace("big_loader",Item{"big_loader","Loader",0,Category::Vehicles,false,true});
        test.begin(true,88,604,"Tim",0,file,inputs,{},MapOpen::CreateLegacy);flush(test);assert(test.edit(SystemMode,1));flush(test);
        assert(test.ready() && test.book->prices.at("big_loader")==v.price && test.book->prices.size()==1);
        assert(!test.restoreGame("big_loader"));
        assert(test.edit(Price,0,0,"big_loader") && test.edit(Price,12345,0,"bucket"));flush(test);
        Record buy;buy.user=88;buy.request=67;put(buy.key,"big_loader");
        assert(order(*test.book,test.items,buy)==Missing);
        inputs.push_back({"late_mod",Category::Vehicles,p,{},true});
        auto restarted=Job::launch(file,{},inputs);
        assert(restarted->good && restarted->loaded->prices.at("big_loader")==0 &&
               restarted->loaded->prices.at("bucket")==12345 && restarted->loaded->prices.at("late_mod")>=9000000);
        assert(restarted->loaded->journal.size()==test.book->journal.size()+1);
        // Re-open an older generated price, lock a price equal to its quote,
        // change the model, then switch back to automatic. Never guess by value.
        auto original=folder/"retune";
        Record autoRow;autoRow.kind=Price;put(autoRow.key,"big_loader");put(autoRow.name,"auto");
        autoRow.money=180000000; // 0.1.12 automatic price at the previous cap
        autoRow.seal(1);assert(Job::launch(original,autoRow)->good);
        auto reload=[&](Id token){
            Session t;t.items=test.items;t.begin(true,88,token,"Tim",0,original,inputs,{},MapOpen::CreateLegacy);flush(t);assert(t.ready());return t;
        };
        auto owner=reload(610);
        auto &item=owner.items.at("big_loader");
        assert(owner.book->price(item)==v.price && owner.book->generated.count(item.key));
        assert(owner.edit(Price,v.price,0,item.key));flush(owner);
        assert(!owner.book->generated.count(item.key));
        std::ofstream(p/"loader_model.toml")<<"[dimensions]\nlength=20\nwidth=8\nheight=8\n[[body]]\nmass=120000\n";
        auto fixed=reload(611);auto newPrice=fixed.automatic.at(item.key).price;
        assert(newPrice>v.price && fixed.book->price(item)==v.price);
        auto remote=make({},1,99,"Guest",612);remote.items=test.items;
        hi(fixed,remote,1,99);assert(remote.book->price(item)==v.price);
        assert(!remote.restoreAutomatic(item.key) && !fixed.restoreAutomatic("bucket"));
        assert(fixed.restoreAutomatic(item.key));flush(fixed);hi(fixed,remote,1,99);
        assert(remote.book->generated.count(item.key) && remote.book->price(item)==newPrice);
        auto again=reload(613);
        assert(again.book->price(item)==newPrice && again.book->generated.count(item.key));
        assert(again.edit(Price,0,0,item.key));flush(again);
        auto off=reload(614);assert(off.book->price(item)==0 && !off.book->generated.count(item.key));
        std::cout<<"PASS: size and weight pricing, old automatic prices, host overrides, automatic reset, guest sync and zero across reloads.\n";
    }
    {
        // A manual price from an older map can exceed today's limit.
        // Do not destroy that history, re-bill the buyer or cap the account.
        const auto file=folder/"old_high_price";
        Record high;high.kind=Price;put(high.name,"host");put(high.key,"loader");
        high.money=230000000;high.seal(1);assert(Job::launch(file,high)->good);
        auto before=make(file,0,88,"Tim",811);
        auto serial=uint32_t(before.book->journal.size());
        Record credit;credit.kind=Earn;credit.user=88;credit.money=600000000;credit.seal(++serial);
        assert(Job::launch(file,credit)->good);
        Record paid;paid.user=88;paid.kind=Buy;paid.request=81;paid.money=high.money;
        put(paid.key,"loader");put(paid.name,"Tim");paid.seal(++serial);assert(Job::launch(file,paid)->good);
        auto h=make(file,0,88,"Tim",812);
        auto g=make({},1,99,"Guest",813);hi(h,g,1,99);
        const auto& loader=h.items.at("loader");
        for(auto* b:{h.book.get(),g.book.get()}){
            assert(b->price(loader)==maxPrice && b->prices.at("loader")==high.money);
            assert(b->history.size()==1 && b->journal[b->history[0]].money==high.money);
            assert(b->owns(88,"loader") && b->balance(88)==openingFunds+credit.money-high.money);
            Item native{"trailer","Trailer",sourcePriceLimit,Category::Trailers};
            assert(native.base==sourcePriceLimit && b->price(native)==maxPrice);
        }
        assert(!h.edit(Price,maxPrice+1,0,"loader") && !h.edit(Price,-1,0,"loader") && h.todo.empty());
        credit.user=99;assert(h.enqueue(credit));flush(h);hi(h,g,1,99);
        g.buy("loader",high.money);hi(h,g,1,99);
        assert(g.notice==reason(Changed) && !h.book->owns(99,"loader"));
        g.buy("loader",maxPrice);hi(h,g,1,99);
        assert(g.book->balance(99)==openingFunds+credit.money-maxPrice && h.book->owns(99,"loader"));
        assert(h.edit(Price,maxPrice,0,"loader"));flush(h);hi(h,g,1,99);
        assert(g.book->price(loader)==maxPrice && g.book->history.size()==2);
        auto again=make(file,0,88,"Tim",814);
        assert(again.book->price(loader)==maxPrice && again.book->history.size()==2);
        std::cout<<"PASS: $1,200,000 cap, old manual and automatic prices, historical receipts, stale quotes, guest purchase and reload.\n";
    }
    {
        auto file=folder/"old_prices";
        // 0.1.5 auto-prices predate the first Join. A host action always comes later.
        Record r;r.kind=Price;put(r.key,"loader");r.money=80000000;r.seal(1);
        assert(Job::launch(file,r)->good);
        auto old=make(file,0,88,"Tim",112);
        auto &loader=old.items.at("loader");
        assert(old.book->price(loader)==loader.base && !old.book->hasPrice(loader));
        assert(old.edit(Price,80000000,0,"loader"));flush(old);
        assert(old.book->price(loader)==80000000);
        assert(old.edit(Price,0,0,"loader"));flush(old);
        assert(old.book->price(loader)==0);
        auto saved=make(file,0,88,"Tim",113);
        assert(saved.book->price(loader)==0);
        assert(saved.restoreGame("loader"));flush(saved);
        loader.base=925250;
        assert(saved.book->price(loader)==925250);
        auto g=make({},1,99,"Guest",257);hi(saved,g,1,99);
        assert(g.book->price(loader)==925250);
    }
    {
        auto file=folder/"names";
        auto server=make(file,0,42,"Host",45);
        const Id who=76561198000000328ull;
        auto guest=make({},1,who,"Player 0328",76);
        hi(server,guest,1,who);
        guest.buy("loader",110000);hi(server,guest,1,who);
        assert(server.startingFundsLocked(who) && guest.startingFundsLocked(who));
        auto& b=*server.book;
        assert(b.people.at(who).name=="Player 0328" && b.people.at(42).name=="Host");
        const auto receipt=b.history[0];const auto old=b.journal[receipt];
        ui::View view;view.index(server,"alex");assert(view.match.empty());
        server.identify(42,"Morgan");guest.name="Alex Chen";hi(server,guest,1,who);
        for(auto book:{server.book,guest.book}){
            assert(book->people.at(who).name=="Alex Chen" && book->people.at(42).name=="Morgan");
            assert(book->balance(who)==openingFunds-110000 && book->owns(who,"loader") && book->people.at(who).purchased);
            assert(!memcmp(&old,&book->journal.at(receipt),sizeof old) && string(book->buyerName(old))=="Alex Chen");
        }
        view.index(server,"alex");assert(view.match.size()==1);
        auto count=b.journal.size();hi(server,guest,1,who);assert(b.journal.size()==count);
        guest.name="Player 0328";hi(server,guest,1,who);
        assert(b.journal.size()==count && b.people.at(who).name=="Alex Chen");
        guest.name="Other";guest.lastTry=0;Message forged;assert(guest.forHost(forged));
        forged.user=42;server.fromGuest(1,who,forged);flush(server);assert(b.journal.size()==count);
        auto reload=make(file,0,42,"Host",47);
        assert(reload.book->people.at(42).name=="Morgan" && reload.book->people.at(who).name=="Alex Chen");
        auto other=make({},3,who,"Renamed",89);hi(reload,other,3,who);
        assert(other.book->people.at(who).name=="Renamed" && other.startingFundsLocked(who) && other.book->balance(who)==openingFunds-110000);
        reload.identify(73,"Player 0073");reload.identify(73,"Dana");assert(reload.todo.size()==1);
        flush(reload);assert(reload.book->people.at(73).name=="Dana");
        reload.identify(74,"Player 0074");reload.advance(give);assert(reload.io);
        reload.identify(74,"Kai");flush(reload);
        assert(reload.book->people.at(74).name=="Kai" && reload.book->balance(74)==openingFunds);
        std::cout<<"PASS: delayed names, old placeholders, filtered receipts, queued joins, locks, balance, guest refresh, slot change and replay.\n";
    }
    for(int count:{8,16}){
        auto server=make(folder/("acks"+std::to_string(count)),0,10,"Host",9744);
        std::array<Session,slots> guests;
        for(int i=1;i<count;i++){
            guests[i]=make({},i,300+i,"Guest "+std::to_string(i),1000+i);
            hi(server,guests[i],i,300+i);
        }
        assert(server.edit(Spawner,1));flush(server);
        for(int i=1;i<count;i++){
            auto& guest=guests[i];
            guest.current=server.current;guest.lastTry=0;Message hello;
            assert(guest.forHost(hello));server.fromGuest(i,300+i,hello);
            // Simulate a failed send followed by delivery and then a receipt.
            Message packet;
            assert(server.forGuest(i,packet));
            server.dispatched(i,packet,false);
            assert(!server.confirmed(i));
            Message retry;
            assert(server.forGuest(i,retry) && retry.cursor==packet.cursor);
            server.dispatched(i,retry,true);
            guest.fromHost(retry);
            for(;;){
                Message rest;if(!server.forGuest(i,rest))break;
                server.dispatched(i,rest,true);guest.fromHost(rest);
            }
            assert(guest.ready() && guest.blockSpawner() && !server.confirmed(i));
            assert(guest.appliedFrame(true));guest.lastTry=0;
            Message receipt;assert(guest.forHost(receipt));
            server.fromGuest(i,300+i,receipt);
            assert(server.confirmed(i));
        }
        for(int i=1;i<count;i++)assert(server.confirmed(i));
        std::cout<<"Simulated session: "<<count-1<<"/"<<count-1<<" guest slots reported blocked for revision "<<server.book->spawnerSerial<<" after send retries.\n";
        // Drop the entire first guest's price packet after successful submission.
        assert(server.edit(Price,10000,0,"loader"));flush(server);
        Message lost;assert(server.forGuest(1,lost));server.dispatched(1,lost,true);
        assert(guests[1].book->price(guests[1].items.at("loader"))!=10000);
        for(int i=1;i<count;++i){
            Session& client=guests[i];hi(server,client,i,300+i);
            assert(client.book->price(client.items.at("loader"))==10000);
            client.buy("loader",10000);hi(server,client,i,300+i);
            assert(client.book->owns(300+i,"loader"));
        }
        for(int i=1;i<count;++i){
            Session& client=guests[i];hi(server,client,i,300+i);
            assert(client.book->history.size()==size_t(count-1));
            for(int j=1;j<count;++j){
                auto& r=client.book->journal.at(client.book->history.at(j-1));
                assert(r.user==Id(300+j) && r.money==10000 && !strcmp(r.key,"loader"));
                assert(client.book->balance(300+j)==2030000 && client.book->owns(300+j,"loader"));
            }
            assert(!client.book->owns(10,"loader") && client.book->balance(10)==openingFunds);
        }
        assert(server.edit(Price,0,0,"loader"));flush(server);
        for(int i=1;i<count;++i){
            hi(server,guests[i],i,300+i);
            assert(!guests[i].book->price(guests[i].items.at("loader")));
        }
        std::cout<<"Simulated "<<count<<" players: price recovered after packet loss, "<<count-1<<" buyer IDs, balances and purchases verified on every guest, $0 removal synced.\n";
        assert(!server.edit(Spawner,0));
        server.wallTime=[](){return int64_t(std::time(nullptr))+ruleLockSeconds;};
        assert(server.edit(Spawner,0));flush(server);
        for(int i=1;i<count;i++)assert(!server.confirmed(i));
    }
    {
        auto map=[&](string key,Id nonce,Id host=777){
            Session s;
            s.items.emplace("loader",Item{"loader","Loader",110000,Category::Vehicles});
            s.profileSupported=true;
            s.begin(true,host,nonce,"Alice",0,folder/(key+".save.DirtTownMoneyMatters"),{},folder,MapOpen::CreateLegacy);
            flush(s);assert(s.ready() && s.book->mapHost==host);
            if(!s.armed()){assert(s.edit(SystemMode,1));flush(s);}
            return s;
        };
        auto setProgress=[](Session& s,unsigned done,unsigned total){
            Record r;r.kind=Objectives;r.money=Book::progress(done,total);s.liveObjectives=r.money;
            assert(s.enqueue(r));flush(s);assert(s.book->tasks()==int(total) && s.book->done()==int(done));
        };
        // Try a fresh destination for every flag/completion combination,
        // including no mission and a previously complete task reopened.
        for(int caseId=0;caseId<5;++caseId){
            string key="Check"+std::to_string(caseId);
            auto src=map(key,100+caseId);
            auto joe=make({},1,99,"Joe",678);hi(src,joe,1,99);
            assert(src.edit(Start,260000,777) && src.edit(Start,850000,99));flush(src);
            assert(!src.edit(Forward,1));
            if(caseId!=0){
                setProgress(src,0,3);
                assert(src.edit(Forward,1));flush(src);
                if(caseId==3){
                    setProgress(src,0,0);assert(!src.book->forward && !src.edit(Forward,1));
                    hi(src,joe,1,99);assert(!joe.book->forward && !joe.verifiedObjectives());
                }
            }
            if(caseId==0 || caseId==2 || caseId==4)setProgress(src,3,3);
            if(caseId==1 || caseId==2)setProgress(src,2,3);
            hi(src,joe,1,99);assert(joe.book->eligible()==(caseId==4));
            joe.buy("loader",110000);hi(src,joe,1,99);
            assert(src.book->owns(99,"loader"));
            auto dst=map(key+"Next",200+caseId);hi(dst,joe,1,99);
            assert(dst.book->balance(777)==(caseId==4?260000:openingFunds));
            assert(joe.book->balance(99)==(caseId==4?740000:openingFunds));
            assert(!dst.book->owns(777,"loader") && dst.book->owns(99,"loader")==bool(caseId==4));
            assert(joe.book->history.size()==size_t(caseId==4));
            assert(maySpawn(*joe.book,joe.items,99,"loader")==bool(caseId==4));
            std::cout<<"Map gate: forward="<<src.book->forward<<" objectives="<<src.book->done()<<"/"<<src.book->tasks()
                     <<" -> host $"<<dst.book->balance(777)/100<<", guest $"<<joe.book->balance(99)/100<<"\n";
        }
        auto first=map("Hill",11);
        assert(first.book->balance(777)==2040000 && !first.book->forward);
        assert(!first.edit(Start,2040001,777) && first.edit(Start,2040000,777));flush(first);
        Record excessive;excessive.kind=Start;excessive.user=777;excessive.money=2040001;
        assert(!first.enqueue(excessive) && !first.edit(Start,300000000,777));
        auto bob=make({},2,222,"Bob",444);hi(first,bob,2,222);
        auto zero=make({},3,333,"Bob",555);hi(first,zero,3,333);
        setProgress(first,0,12);
        assert(first.edit(Forward,1));first.liveObjectives=0;flush(first);
        assert(!first.book->forward && !first.edit(Forward,1));
        setProgress(first,1,12);
        assert(first.edit(Forward,1));flush(first);
        first.buy("loader",110000);flush(first);
        assert(first.edit(Price,openingFunds,0,"loader"));flush(first);
        hi(first,zero,3,333);zero.buy("loader",openingFunds);hi(first,zero,3,333);
        assert(zero.book->forward && zero.book->balance(333)==0);
        Record pay;pay.user=222;pay.kind=Earn;pay.money=5501;assert(first.enqueue(pay));flush(first);
        setProgress(first,12,12);
        auto reopened=map("Hill",12);
        assert(reopened.book->forward && reopened.book->balance(777)==1930000);
        assert(!reopened.activeForwarding() && !reopened.edit(Forward,1));
        reopened.liveObjectives=Book::progress(12,12);assert(reopened.activeForwarding());
        auto otherHost=map("Unrelated",13,666);
        assert(otherHost.book->balance(666)==openingFunds && otherHost.book->carried.empty());
        auto second=map("River",14);
        assert(second.book->carried.size()==3 && !second.book->sourceMap.empty());
        assert(!second.book->forward && second.book->history.size()==2 && second.book->owns(777,"loader"));
        assert(second.book->priorCount==2 && second.book->priorDeliveries==0 && second.book->people.size()==1);
        assert(!second.startingFundsLocked(777) && second.book->prices.empty());
        for(size_t i=0;i<2;i++){
            const Record& now=second.book->journal[second.book->history[i]];
            const Record& old=first.book->journal[first.book->history[i]];
            assert(now.kind==InheritedItem && now.user==old.user && now.money==old.money &&
                   !strcmp(now.key,old.key) && now.when==old.when);
        }
        assert(second.book->balance(777)==1930000);
        auto changed=make({},7,222,"Renamed",556);hi(second,changed,7,222);
        auto broke=make({},1,333,"Broke",557);hi(second,broke,1,333);
        auto rookie=make({},2,444,"Bob",558);hi(second,rookie,2,444);
        assert(rookie.book->balance(444)==openingFunds && rookie.book->balance(333)==0 && rookie.book->balance(222)==2045501);
        assert(broke.book->owns(333,"loader") && maySpawn(*broke.book,broke.items,333,"loader"));
        assert(!rookie.book->owns(444,"loader") && !changed.book->owns(222,"loader"));
        assert(!second.edit(Start,2040001,222) && second.book->balance(222)==2045501);
        assert(second.edit(Start,700001,222));flush(second);hi(second,changed,7,222);
        assert(changed.book->balance(222)==700001 && changed.book->balance(333)==0);
        second.buy("loader",110000);flush(second);
        assert(second.notice==reason(Already) && second.book->balance(777)==1930000);
        assert(second.edit(Start,500000,777));flush(second);
        assert(second.book->balance(777)==500000 && second.book->history.size()==2);
        auto rest=map("River",15);assert(rest.book->balance(777)==500000 && rest.book->history.size()==2);
        assert(rest.book->owns(333,"loader") && rest.book->owns(777,"loader"));
        auto third=map("Dock",16);assert(third.book->balance(777)==openingFunds && third.book->carried.empty());
        hi(third,changed,7,222);assert(changed.book->balance(222)==openingFunds);
        assert(!third.book->owns(777,"loader") && third.book->history.empty());
        // A complete purchase follows an authenticated Steam ID even if
        // the buyer misses a job. Never redeliver a consumable or transfer
        // a map-specific price, an unresolved request, or a starting funds lock.
        auto addStock=[](Session& s){
            s.items.emplace("pipe",Item{"pipe","Water pipe",9000,Category::Materials});
            s.items.emplace("bucket",Item{"bucket","Bucket",13000,Category::Attachments});
            s.items.emplace("lowboy",Item{"lowboy","Lowboy",20000,Category::Trailers});
        };
        auto finish=[&](Session& s){
            setProgress(s,1,1);assert(s.edit(Forward,1));flush(s);assert(s.book->eligible());
        };
        constexpr Id buyer=76561198010000328ull,owner=76561198010000444ull;
        const int priorGiven=deliveries;
        auto quarry=map("Quarry",60,owner);addStock(quarry);
        auto guest=make({},8,buyer,"Quinn",611);addStock(guest);
        hi(quarry,guest,8,buyer);
        for(auto key:{"loader","bucket","lowboy","pipe"}){
            guest.buy(key,quarry.items.at(key).base);hi(quarry,guest,8,buyer);
        }
        const int given=deliveries;assert(given==priorGiven+1);
        assert(quarry.startingFundsLocked(buyer));finish(quarry);
        assert(quarry.book->history.size()==4 && quarry.book->owns(buyer,"bucket"));
        auto paidBalance=quarry.book->balance(buyer);
        auto candidate=map("Mine",61,owner);addStock(candidate);
        assert(candidate.book->priorCount==4 && candidate.book->priorDeliveries==1);
        assert(candidate.book->people.size()==1 && !candidate.book->people.count(buyer));
        assert(candidate.book->balance(owner)==openingFunds && candidate.book->equipment.at(buyer).size()==3);
        // Recreate a crash with part of the opening snapshot on disk.
        auto target=folder/"Torn.save.DirtTownMoneyMatters";
        {
            std::ofstream f(target,std::ios::binary);
            f.write((char*)candidate.book->journal.data(),4*sizeof(Record)+59);
        }
        auto original=map("Quarry",62,owner);assert(original.book->eligible());
        auto recovered=map("Torn",63,owner);addStock(recovered);
        assert(recovered.book->priorCount==4 && recovered.book->history.size()==4);
        assert(recovered.book->journal.size()==candidate.book->journal.size());
        auto stranger=map("NotYourHost",64,owner+1);
        assert(stranger.book->history.empty() && !stranger.book->owns(owner+1,"loader"));
        finish(recovered); // guest absent for this entire job
        auto destination=map("Port",65,owner);addStock(destination);
        auto wrong=make({},8,buyer+1,"Quinn",66);hi(destination,wrong,8,buyer+1);
        assert(!wrong.book->owns(buyer+1,"loader") && wrong.book->balance(buyer+1)==openingFunds);
        auto again=make({},3,buyer,"New name",67);addStock(again);hi(destination,again,3,buyer);
        assert(again.book->balance(buyer)==paidBalance && !again.startingFundsLocked(buyer));
        assert(again.book->history.size()==4 && again.book->priorCount==4 && again.book->priorDeliveries==1);
        assert(again.book->people.at(buyer).owns.size()==3 && !again.book->owns(buyer,"pipe"));
        assert(!maySpawn(*again.book,again.items,buyer,"pipe") && deliveries==given);
        assert(again.book->held.empty() && again.book->receipts.empty());
        for(auto key:{"loader","bucket","lowboy"}){
            assert(maySpawn(*again.book,again.items,buyer,key));
            assert(!maySpawn(*wrong.book,destination.items,buyer+1,key));
        }
        assert(again.book->people.at(buyer).name=="New name");
        auto continued=map("Port",68,owner);
        assert(continued.book->balance(buyer)==paidBalance && continued.book->history.size()==4);
        assert(continued.book->owns(buyer,"lowboy") && !continued.startingFundsLocked(buyer));
        Record replay=continued.book->journal[continued.book->history[0]];
        replay.seal(uint32_t(continued.book->journal.size()+1));
        assert(!continued.book->accepts(replay));
        deliveries=priorGiven;
        std::cout<<"PASS: Steam ID purchases, eligibility, missed job, old name, slot reuse, duplicate prevention, interrupted import, receipt-only materials and late join.\n";
        std::cout<<"Forwarding: $20,400 default, host, guests, renamed and zero-balance players, slot changes, separate hosts, restarts and opt-out verified.\n";
    }
    {
        const std::map<string,Cash> fixed={{"dozer",1200000},{"large_loader",800000},{"hauler",1000000},{"excavator",2000000},{"tipper",500000}};
        auto configured=[&](int slot,Id who,Id nonce){
            auto s=make(slot?Path{}:folder/"fixed",slot,who,"Player",nonce);
            for(auto& [key,cost]:fixed){
                Item item{key,key,12345,key=="tipper"?Category::Attachments:Category::Vehicles,false,false};
                assert(item.preset()==cost && !item.autoPriced());
                s.items[key]=item;
                item.modded=true;assert(!item.preset());
                item.modded=false;item.originKnown=false;assert(!item.preset());
            }
            return s;
        };
        auto h=configured(0,123,411);
        auto a=configured(1,456,412);
        auto b=configured(2,789,413);
        hi(h,a,1,456);hi(h,b,2,789);
        for(auto& [id,cost]:fixed){
            assert(h.book->price(h.items.at(id))==cost && b.book->price(b.items.at(id))==cost);
            assert(!maySpawn(*h.book,h.items,123,id));
        }
        h.buy("excavator",2000000);flush(h);
        a.buy("dozer",1200000);hi(h,a,1,456);
        a.buy("large_loader",800000);hi(h,a,1,456);
        b.buy("hauler",1000000);hi(h,b,2,789);
        b.buy("tipper",500000);hi(h,b,2,789);
        assert(b.book->history.size()==5 && b.book->balance(123)==40000 && b.book->balance(456)==40000 && b.book->balance(789)==540000);
        assert(h.edit(Price,432100,0,"tipper") && h.edit(Price,0,0,"dozer"));flush(h);
        auto saved=configured(0,123,501);hi(saved,b,2,789);
        assert(b.book->price(b.items.at("tipper"))==432100 && b.book->price(b.items.at("dozer"))==0);
        assert(saved.restoreGame("tipper") && saved.restoreGame("dozer"));flush(saved);hi(saved,b,2,789);
        assert(b.book->price(b.items.at("tipper"))==500000 && b.book->price(b.items.at("dozer"))==1200000);
        std::cout<<"PASS: $20,400 per player. Excavator leaves $400. Dozer plus large wheel loader leaves $400. Hauler plus tipper leaves $5,400. Host prices retained and reset on request.\n";
    }
    Session h=make(a,0,88,"Tim",3321),c=make({},1,99,"Joe",123);
    assert(h.ready() && h.book->people.size()==1);
    assert(!h.blockSpawner() && c.unconfirmedGuest() && !c.blockSpawner());
    assert(!h.edit(Default,200000));assert(h.edit(Start,200000,88));flush(h);
    hi(h,c,1,99);
    assert(!c.blockSpawner() && !c.edit(Spawner,1));
    assert(!h.edit(Spawner,2) && !h.edit(Spawner,1,99) && !h.edit(Spawner,1,0,"loader"));
    assert(h.edit(Spawner,1) && h.blockSpawner() && !h.edit(Spawner,0));
    flush(h);hi(h,c,1,99);
    assert(h.blockSpawner() && c.blockSpawner() && !c.edit(Spawner,0));
    assert(!h.confirmed(1));hi(h,c,1,99);assert(!h.confirmed(1));
    assert(!c.appliedFrame(false));assert(c.appliedFrame(true));
    Message ack;c.lastTry=0;assert(c.forHost(ack) && ack.total==h.book->spawnerSerial);
    auto staleAck=ack;staleAck.nonce++;h.fromGuest(1,99,staleAck);assert(!h.confirmed(1));
    staleAck=ack;staleAck.epoch++;h.fromGuest(1,99,staleAck);assert(!h.confirmed(1));
    staleAck=ack;put(staleAck.key,"F10.allowed");h.fromGuest(1,99,staleAck);assert(!h.confirmed(1));
    h.fromGuest(1,99,ack);assert(h.confirmed(1));
    h.current+=8001;assert(!h.confirmed(1));
    assert(!h.edit(Spawner,0) && !h.edit(SystemMode,0));
    h.wallTime=[](){return int64_t(std::time(nullptr))+ruleLockSeconds;};
    assert(h.edit(Spawner,0) && h.blockSpawner());flush(h);hi(h,c,1,99);
    assert(!h.blockSpawner() && !c.blockSpawner() && !h.confirmed(1));
    h.fromGuest(1,99,ack);assert(!h.confirmed(1));
    assert(c.appliedFrame(false));hi(h,c,1,99);assert(h.confirmed(1));
    assert(h.edit(Spawner,1));flush(h);
    hi(h,c,1,99);
    assert(!c.edit(Default,300000));assert(h.book->balance(99)==openingFunds);
    assert(h.edit(Start,135000,99));flush(h);
    assert(h.edit(Price,30000,0,"loader"));flush(h);
    c.buy("loader",110000);
    hi(h,c,1,99);
    assert(c.book->history.empty() && c.notice==reason(Changed));
    c.buy("loader",30000);
    Message r;assert(c.forHost(r));r.user=88;
    h.fromGuest(1,99,r);h.fromGuest(1,99,r);flush(h);
    hi(h,c,1,99);
    assert(h.book->history.size()==1 && c.book->owns(99,"loader"));
    assert(c.book->balance(99)==105000 && h.book->balance(88)==200000);
    assert(!maySpawn(*h.book,h.items,88,"loader") && maySpawn(*h.book,h.items,99,"loader"));
    assert(maySpawn(*h.book,h.items,88,"starter") && !maySpawn(*h.book,h.items,99,"pipe"));
    c.buy("loader",30000);hi(h,c,1,99);assert(c.notice==reason(Already));
    h.buy("loader",30000);flush(h);assert(h.book->balance(88)==170000 && h.book->owns(88,"loader"));
    c.buy("pipe",9000);hi(h,c,1,99);
    assert(deliveries==1 && c.book->balance(99)==96000 && c.book->history.size()==3 && !c.book->owns(99,"pipe"));
    auto last=c.outgoing;h.fromGuest(1,99,last);flush(h);assert(deliveries==1);
    supplyOk=false;c.buy("pipe",9000);hi(h,c,1,99);
    assert(c.notice==reason(NoRoom) && deliveries==2 && h.book->balance(99)==96000 && h.book->history.size()==3);
    h.edit(Price,120000,0,"pipe");flush(h);hi(h,c,1,99);
    c.buy("pipe",120000);hi(h,c,1,99);assert(c.notice==reason(Funds) && deliveries==2);
    assert(!h.edit(Start,1000,99));flush(h);assert(h.book->balance(99)==96000);
    assert(!h.edit(Default,230000));assert(!h.edit(Start,230000,88));flush(h);assert(h.book->balance(99)==96000 && h.book->balance(88)==170000);
    Record income;income.kind=Earn;income.money=1001;income.user=99;
    h.enqueue(income);flush(h);assert(!h.edit(Start,140000,99));flush(h);
    assert(h.book->balance(99)==97001);
    auto h2=make(a,0,88,"Tim",3344);
    auto c2=make({},7,99,"Joe",996);
    hi(h2,c2,7,99);assert(c2.book->balance(99)==97001 && c2.book->owns(99,"loader"));
    assert(c2.book->history.size()==3);
    for(int i=1;i<7;i++){
        auto x=make({},i,200+i,"Same name",777+i);
        hi(h2,x,i,200+i);assert(!x.book->owns(200+i,"loader"));
    }
    assert(h2.book->people.size()==8);
    auto other=make(b,0,88,"Tim",7722);
    assert(!other.blockSpawner() && h2.blockSpawner() && c2.blockSpawner());
    assert(other.book->history.empty() && !other.book->owns(88,"loader") && other.book->balance(88)==openingFunds);
    h2.edit(Price,100,0,"pipe");flush(h2);
    h2.buy("pipe",100);h2.advance(give);
    assert(h2.io && h2.io->done.load() && h2.io->row.kind==Reserve);
    auto review=make(a,0,88,"Tim",8810);
    assert(review.book->held.count(88) && deliveries==2 && review.book->balance(88)==169900);
    review.resolve(88,false);flush(review);
    assert(deliveries==2 && review.book->held.empty() && review.book->balance(88)==170000);
    supplyOk=true;
    review.buy("pipe",100);flush(review);review.buy("pipe",100);flush(review);
    assert(deliveries==4 && review.book->history.size()==5);
    auto expected=std::filesystem::file_size(a);
    for(int n=1;n<240;n++){
        {std::ofstream f(a,std::ios::app|std::ios::binary);string partial(n,'x');f<<partial;}
        auto restarted=make(a,0,88,"Tim",6655);
        assert(restarted.ready() && restarted.book->history.size()==5 && restarted.book->balance(88)==169800);
        assert(std::filesystem::file_size(a)==expected);
    }
    {std::fstream f(a,std::ios::in|std::ios::out|std::ios::binary);f.seekp(15);f.put('x');}
    auto broken=make(a,0,88,"Tim",6644);
    assert(broken.failure && !broken.ready() && std::filesystem::file_size(a)==expected);
    auto bad=make(folder/"missing"/"unwritable",0,123,"Test",667);
    assert(bad.failure && !bad.ready());
    auto stale=make(b,0,88,"Tim",11);
    other.edit(Price,1234,0,"pipe");flush(other);
    stale.buy("loader",110000);flush(stale);
    assert(stale.failure && !stale.book->owns(88,"loader"));
    auto single=make(b,0,88,"Tim",997);
    for(int i=0;i<155;i++){single.buy("pipe",1234);flush(single);}
    auto late=make({},4,301,"Sam",991);hi(single,late,4,301);
    assert(late.book->history.size()==155 && late.book->balance(88)==openingFunds-155*1234);
    Message m;m.type=State;m.epoch=single.epoch;m.nonce=late.nonce;m.user=301;put(m.key,"MM.armed");
    assert(!m.valid(0));m.count=4;assert(!m.valid(sizeof m));
    m.count=1;m.total=1;m.rows[0]=late.book->journal[0];m.rows[0].money++;late.fromHost(m);assert(late.failure);
    std::filesystem::remove_all(folder);
    std::cout<<"PASS: spawner rule, auto-prices, model aliases, zero pricing, regional formatting, loader floor, cents, admin scope, buying, duplicate frames, supply refusals, separate saves, eight accounts, reconnect, 239 torn tails, corrupt records, competing writers, 155 deliveries, late join and invalid packets.\n";
}
