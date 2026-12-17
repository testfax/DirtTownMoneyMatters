#pragma once
#include "image.hpp"
#include <array>
namespace money {
using U=uint32_t;
struct Call { U at=0, to=0; bool shared=false; };
struct Layout {
    Call board, offers, classify[2], previews[2], buy, init, check, pump[2], rx[2], lookup[9], list[2];
    Call spawnCalls[3]{};
    Call orderAction{},resetAction[2]{},respawnDialog{};
    U orderBusy=0,personalIndex=0,siteIndex=0;
    U engine=0,engineProbes=0,engineWarm=0,controlledIndex=0,controlledKind=0,vehicleKind=0;
    U drivingInputs=0,inputStride=0,parkReleased=0;
    U machines=0,simulators=0,occupied=0,spawnState=0,spawnOwner=0,spawnSteam=0;
    struct SiteFleet {
        U sendBack=0,head=0,model=0,check=0,descriptors=0,taskMachine=0;
        U machineTasks=0,findTask=0;
        explicit operator bool()const{return sendBack!=0;}
    } fleet;
    // Offsets are recovered once from the position, facing and body-pose
    // readers. Never invoke a virtual function on an unverified machine.
    struct Basis { U table=0,up=0,position=0,spec=0,bodies=0,articulated=0,index=0,stride=0; };
    std::array<Basis,64> bases{};
    size_t baseCount=0;
    U button=0,measureButton=0;
    U writeOwned=0,readCredits=0,profileDir=0;
    Call moneySave[2]{};
    int playerSlots=0;
    U peerSlot=0,peerClosed=0,sendSlot=0,kickPlayer=0,jobIncome=0,salesIncome=0;
    U missionActive=0,taskDefs=0,taskStates=0;
    U definitionStride=0,stateStride=0;
    U registry=0,registryStride=0, allowed=0, picture=0, texture=0, decode=0, packImage=0, translate=0, saveName=0, destroy=0, deliver=0;
    U owners=0, credits=0, peerList=0, host=0, local=0, steam=0, netActive=0, netHost=0;
    int problem=0;
    const char* area="image";
    // The game's dispatchers load a method from the chassis vtable, then
    // compare it with two model-specific accessors. Identify each method
    // from the accessor bodies. Never use a guessed table index.
    struct VehicleMethods {
        U position=0,facing=0,pose=0,dispatch=0;
        explicit operator bool()const{return position && position<facing && facing<pose && dispatch;}
    };
    static VehicleMethods vehicleMethods(const Image& im){
        VehicleMethods out;
        constexpr Pattern probe("4883ec..4889c8488b0a4c8b81|........488d0d........4939c874..488d0d........4939c8");
        constexpr Pattern direction("c5f81082........4889c8c5f81101c3");
        for(U i=im.pdata.begin;i<im.pdata.end;i+=12){
            const Span body{im.u32(i),im.u32(i+4)};
            if(!im.at(body,body.begin,probe))continue;
            const U arg=body.begin+probe.mark,slot=im.u32(arg);
            if(!slot || slot%8 || slot>1024)continue;
            const U first=arg+11+im.u32(arg+7),second=arg+23+im.u32(arg+19);
            if(!im.text.contains(first) || !im.text.contains(second))continue;
            if(im.at(im.text,first,direction) && im.at(im.text,second,direction)){
                if(out.dispatch)return {};
                out.facing=slot;out.dispatch=body.begin;
            }else if(im.at(im.text,first,"c5fe6f82........4889c8c5fe7f01")){
                if(out.position && out.position!=slot)return {};
                out.position=slot;
            }else if(im.at(im.text,second,"c5fe6f82........c5fe7f01c5fe6f82........")){
                if(out.pose && out.pose!=slot)return {};
                out.pose=slot;
            }
        }
        return out;
    }
    bool resolve(const Image &im){
        *this={};
        area="shop and world entry";
#define REQUIRE(x) do { if(!(x)){problem=__LINE__;return false;} } while(0)
        auto find=[&](Span s,Pattern p){return im.find(s,p);};
        auto call=[&](Span s,Pattern p){auto v=find(s,p);return Call{v,im.target(v)};};
        auto owns=[&](U f,const Pattern& p){return f && im.at(im.function(f),f,p);};
        auto field=[&](Span s,Pattern p){return im.u32(find(s,p));};
        // Discover the session loop, then restrict all subsidiary searches to verified functions.
        board=call(im.text,"49c1e92048898424........450fb6c9|e8........83f8010f84........4c89e1");
        // A compiler may move the spill before the last argument.
        // Retain the argument conversion, result branch and following
        // world call. All board, purchase and catalog checks still apply.
        if(!board.at){
            auto branch=call(im.text,"450fb6c9|e8........83f8010f84........4c89e1e8........85c00f88");
            if(branch.at && im.target(branch.at+17))board=branch;
        }
        REQUIRE(owns(board.to,"4157415641554154555756534881ec........c5f811b424"));
        auto loop=im.function(board.at), ui=im.function(board.to);
        REQUIRE(loop && ui);
        buy=call(loop,"80bc24........000f84........4c89f24c89e1|e8........84c00f85........80bc24");
        REQUIRE(owns(buy.to,"4157415641554154555756534881ec........c5f811b424"));
        auto purchase=im.function(buy.to);
        init=call(loop,"488b9424........488b8c24........|e8........84c00f84........c5fd10");
        REQUIRE(owns(init.to,"4157415641554154555756534881ec........c5f811b424"));
        auto path=call(loop,"4c89e2488d8c24........|e8........4531c0488d9424........4c89e1e8........488d8c24........e8");
        saveName=path.to; destroy=im.target(path.at+32);
        REQUIRE((owns(saveName,"4883ec284c8b82........4889c84d85c0") || owns(saveName,"56534883ec38488bb2........4889cb4885f6")) && owns(destroy,"488b014883c1104839c874"));
        offers=call(ui,"c5f9efc0c5fa7f8424........|e8........488b18488b70084839f3");
        REQUIRE(owns(offers.to,"56534881ec........0fb605........4c8d05"));
        REQUIRE(find(ui,"4883c3484839de") && find(purchase,"4180791803400f94c74c8b3b4c8b6308"));
        // NativeOffer is shared by the board and purchase function. Both
        // must still load its 32-bit cost after the two native strings.
        REQUIRE(find(ui,"c5ba5a4d40") && find(purchase,"c5ca5a5540488b13"));
        auto registryRead=call(purchase,"4c8b6b084889c5488b0348894424..|e8........488b4424..4c8b7424..");
        registry=registryRead.to;
        REQUIRE(registry && im.u8(registryRead.at+9)==im.u8(registryRead.at+14)+8);
        REQUIRE(owns(registry,"4157415641554154555756534881ec........48898c24"));
        area="shop classification";
        // The board's classifier dereferences a missing row on some builds.
        // Verify both uses (grid and selected-item form) and their registry.
        classify[0]=call(ui,"4531ff488b5508488b4d00|e8........488bbc24........3887");
        classify[1]=call(ui,"498b542408498b0c24|e8........4189c6488d0d........4180fe02");
        auto fn=classify[0].to;
        REQUIRE(fn && fn==classify[1].to && owns(fn,"41554154555756534883ec384989cd"));
        REQUIRE(call(im.function(fn),"488d4c24204889d6|e8........488b442428").to==registry);
        // The registry returns a row count. Independently match its
        // byte-to-count conversion and the classifier's row iteration.
        // Only the key, label and type prefix is consumed by this mod.
        auto walk=find(im.function(fn),"4883c3|..4839dd74..498b3c1c4889f9");
        auto scaleRows=find(im.function(fn),"8d68ff31db4883c50148c1e5|..eb");
        auto countRows=find(im.function(registry),"4829d048c1f8|..488947084889f8");
        REQUIRE(walk && scaleRows && countRows && im.u8(scaleRows)==im.u8(countRows) &&
                im.u8(scaleRows)>=5 && im.u8(scaleRows)<=6 &&
                im.u8(walk)==(1u<<im.u8(scaleRows)) &&
                find(im.function(fn),"48035c242031c00fb6531880fa0174..80fa03"));
        registryStride=im.u8(walk);
        allowed=call(purchase,"4839c24c897c2458410f95c6|e8........4589f14189f8").to;
        REQUIRE(allowed && allowed==call(ui,"4c89a424........4c89ac24........|e8........84c074..4c8bbc24").to);
        // Use the same optional control as Buy. Require its label measurer,
        // argument layout and text-plus-padding sizing code as independent checks.
        auto control=call(ui,"31d24889c148c74424200000000041b801000000|e8........4885f675..84c00f85");
        if(owns(control.to,"4157415641554154555756534881ec........c5f811b424")){
            auto span=im.function(control.to);
            const U frame=im.u32(control.to+15);
            auto measure=call(span,"488b8424........48894424..|e8........48894424..4883bc24........00");
            // Stack storage for temporaries can change. The two incoming
            // arguments must still agree with the frame and saved registers.
            if(owns(measure.to,"534883ec..4889d389ca488d4c24..c5fa115424..") &&
               frame>=128 && frame<8192 && (frame&15)==8 &&
               field(span,"4889cb4189d744888424|........c4c1797edd")==frame+88 &&
               im.u32(measure.at+14)==frame+104 &&
               find(span,"c5fa590d........c4e24199e64c8d8c24........")){
                button=control.to;measureButton=measure.to;
            }
        }
        area="shop pictures";
        auto art=call(ui,"488b8c24........c5d014c0c5f9d6442420|e8........4d85ff0f84........498b4f08e8");
        previews[0]=art;
        previews[1]=call(ui,"c5f014cec5f9d64c2420|e8........c5fa108424........c744242800000000");
        if(previews[1].to!=art.to)previews[1]={};
        picture=art.to; translate=im.target(art.at+18);
        REQUIRE(owns(picture,"555756534881ec........4c898c24........4889cb4889d74c89c6") && translate);
        // Optional same-renderer fallback for loose artwork. A changed decoder
        // disables only the extra lookup, never the board or native pictures.
        auto pathFor=call(im.function(picture),"488d9424........488d4c2470|e8........488b8c24........488dac24");
        if(owns(pathFor.to,"4154555756534881ec........4989cc4889d7"))packImage=pathFor.to;
        auto load=call(im.function(picture),"4c8d05........4889f24889d948837c2478004c0f44c0|e8........488b104885d2");
        if(load.at && owns(load.to,"4157415641554154555756534883ec6848898c24")){
            U loader=load.at-16+im.read<int32_t>(load.at-20);
            if(owns(loader,"5756534881ec........4889d34889cf")){
                texture=load.to;decode=loader;
            }
        }
        area="account and payouts";
        owners=field(purchase,"488d8e|........c5fb10b6........4d89e04c89fae8");
        credits=field(purchase,"488d8e........c5fb10b6|........4d89e04c89fae8");
        REQUIRE(owners>0x4000 && owners<0x40000 && !(owners%8) && credits>=owners+96 && credits<owners+4096 && !(credits%8));
        REQUIRE(credits==field(ui,"c5fb1080|........c5fb11442420e8"));
        REQUIRE(credits==field(purchase,"c5fb1186|........e8........488b4308488b3b"));
        // The earnings summary loads two totals before adding both and
        // subtracting expenses and the verified account balance. Also
        // confirm the sale field against the material payout writer.
        auto income=find(loop,"c4c17b108424|........c4c17b109424........803d........00");
        auto balance=find(loop,"c5fb58c2c5fb5cc1c4c17b5c8424|........c4c179168424........c5f9118424");
        auto sale=find(im.text,"c5fb5883|........c5fb1183........c5fb1083........c4c17b584424..c5fb1183........c5fb1083");
        REQUIRE(income && balance && balance>income && balance-income<192 &&
                im.u32(balance)==credits && im.u32(balance+10)==credits);
        jobIncome=im.u32(income);salesIncome=im.u32(income+10);
        REQUIRE(jobIncome>credits && salesIncome>jobIncome && salesIncome-credits<=512 &&
                !(jobIncome%8) && !(salesIncome%8) && sale && im.u32(sale)==credits &&
                im.u32(sale+8)==credits && im.u32(sale+16)==salesIncome && im.u32(sale+31)==salesIncome);
        // Profile protection. Verify both independent save calls,
        // ownership and balance fields, the local directory and file suffix.
        auto saver=call(loop,"c4c17b108c24........498d8c24........|e8........488b8c24........e8........e9");
        auto endSave=call(loop,"c4c17b108c24........498d8c24........|e8........488b8c24........e8........488d8c24");
        auto reader=call(loop,"|e8........488d8c24........c5fb118424........c4c17b118424........e8");
        if(saver.to && saver.to==endSave.to && saver.at!=endSave.at && reader.to &&
           im.callsTo(im.text,saver.to)==2 &&
           im.u32(saver.at-12)==credits && im.u32(endSave.at-12)==credits &&
           im.u32(saver.at-4)==owners && im.u32(endSave.at-4)==owners && im.u32(reader.at+28)==credits &&
           owns(saver.to,"56534883ec..4889cac5f910d1488d4c24..e8") &&
           owns(reader.to,"534883ec..488d4c24..e8........488d4c24..e8") &&
           im.u8(reader.to+9)==im.u8(reader.to+19)){
            auto saveBody=im.function(saver.to),loadBody=im.function(im.target(reader.to+10));
            auto suffix=find(saveBody,"488b104c8b4008488d4c24..4c8d0d|........e8........4989f04889da");
            auto pathfn=call(saveBody,"488b5c24..|e8........488b104c8b4008488d4c24..");
            auto readpath=call(loadBody,"4889cb|e8........4c8d0d........488d8c24");
            if(suffix && pathfn.to && pathfn.to==readpath.to &&
               im.stringAt(im.rodata,suffix+4+im.u32(suffix),"/owned.toml")){
                writeOwned=saver.to;readCredits=reader.to;profileDir=pathfn.to;
                moneySave[0]=saver;moneySave[1]=endSave;
            }
        }
        area="equipment ownership";
        // UI inventory queries and in-world equipment selection. The actual profile set stays intact.
        lookup[0]=call(ui,"488b5500488d88........|e8........488bbc24........488d97");
        lookup[1]=call(ui,"4d8b442408488d88........|e8........488bbc24........488d97");
        lookup[2]=call(ui,"4c8b8424........488d88........|e8........488bb424........488d96");
        lookup[3]=call(im.text,"488b7c24604c8b442468488d8e........4889fa|e8........488d96........4839c2");
        lookup[4]=call(im.text,"488b104c8b40084889442428498d89........|e8........4c8b4c24404981c1");
        lookup[5]=call(im.text,"4881c6........488b104c8b40084889c7|e8........4839c60f85");
        lookup[6]=call(im.text,"c744246761746f72c644246b0048c74424580b000000|e8........498d96");
        lookup[7]=call(im.text,"488d8b........4c8d7424704c89ca4c894c2428|e8........488d93");
        lookup[8]=call(im.text,"4c8b8424........488d8e........|e8........488d96........4839c20f84");
        auto tree=call(purchase,"4d89e04c89fa|e8........488d4c24504c89642450488d96");
        REQUIRE(owns(tree.to,"41554154555756534883ec28488b71104889d74d89c54c8d6108"));
        // The loader may already have chained the equipment-list call. Derive its
        // original target from the board, never from another DLL's address.
        // HookCall checks the original target against the loader's own record.
        U boardTree=0;
        unsigned witnesses=0;
        for(int i=0;i<3;i++)if(lookup[i].to){
            REQUIRE(!boardTree || lookup[i].to==boardTree);
            boardTree=lookup[i].to;++witnesses;
        }
        REQUIRE(witnesses>=2 && owns(boardTree,"41554154555756534883ec28488b71104889d74d89c54c8d6108"));
        for(int i=0;i<9;i++){
            auto &q=lookup[i];
            REQUIRE(q.at>52 && im.text.contains(q.at,5) && im.u8(q.at)==0xe8);
            U expected=i<4?boardTree:tree.to;
            if(!q.to){
                const int64_t destination=int64_t(q.at)+5+im.read<int32_t>(q.at+1);
                REQUIRE(destination<0 || destination>=im.size);
                q.to=expected;
                q.shared=true;
            }
            REQUIRE(q.to==expected);
            if(i==3)REQUIRE(im.u32(q.at-7)==owners && im.u32(q.at+8)==owners+8);
            bool match=false;
            for(U j=q.at-52;j<q.at;j++) if(im.u32(j)==owners)match=true;
            REQUIRE(match);
        }
        list[0]=call(ui,"488d9424........|e8........488b9c24........4889f24489f141bf0100");
        list[1]=call(ui,"488d9424........|e8........488b9c24........89c24889f04489f1");
        REQUIRE(list[0].to && list[0].to==list[1].to);
        REQUIRE(field(im.function(list[0].to),"488d89|........4c8b43084881c6")==owners);
        area="delivery and local player";
        auto spawn=call(purchase,"488944247048c744247800000000|e8........83f8fe0f84").to;
        REQUIRE(spawn);
        auto station=im.function(spawn);
        spawnCalls[0]=call(station,"44894c24204d89d84989d94c89d1|e8........4883c4405bc3");
        deliver=spawnCalls[0].to;
        REQUIRE(deliver);
        auto send=im.function(deliver);
        check=call(send,"4989f089da4c89f1|e8........4989c14885c00f84");
        REQUIRE(owns(check.to,"4883ec384989cb4189d1498378080f"));
        local=field(station,"418b92|........4d89d84c89d14c895c2458");
        REQUIRE(local>owners && local<0x40000 && local==field(send,"3991|........75..488b81........488b7830"));
        netActive=field(station,"80b9|........0074..80b9........0075");
        netHost=field(station,"4180ba........0074..4180ba|........0074");
        REQUIRE(netActive>local && netActive<local+0x4000 && netHost>owners && netHost<local);
        area="multiplayer and roster";
        pump[0]=call(loop,"488b8c24........4c89e2|e8........e9........");
        pump[1]=call(im.text,"c5c057ff4c89c54c89cb4889cf4889d6|e8........e8........c5fb1005");
        REQUIRE(pump[0].to && pump[0].to==pump[1].to);
        auto poll=im.function(pump[0].to);
        peerList=field(poll,"c5c9eff6488b96|........48c78424........00000000c5fa7fb4");
        host=field(poll,"4889f1e8........80be|........000f85........c5c9eff6");
        REQUIRE(peerList>=0x400 && peerList<host && host<0x6000);
        rx[0]=call(poll,"4c89ac24........c5fa7f8424........|e8........4d85e474..4c89ea");
        rx[1]=call(poll,"4c8d8c24........4989d84c89f24889f1|e8........488b0b488d9424");
        // Another loader plugin may already have chained these two calls.
        auto handler=im.function(find(im.text,"4989bcc5........4889c2e8........498b8d........498b"));
        if(!handler) handler=im.function(find(im.text,"4939d674..448b4a..4585c978..4b3bbccd........4c0f44fa"));
        REQUIRE(handler && host==field(handler,"0fb690|........44888424........4180f8"));
        for(auto &r:rx){
            REQUIRE(r.at && im.u8(r.at)==0xe8 && (!r.to || r.to==handler.begin));
            if(!r.to){
                const int64_t dest=int64_t(r.at)+5+im.read<int32_t>(r.at+1);
                REQUIRE(dest<0 || dest>=im.size);
                r.shared=true;
            }
            r.to=handler.begin;
        }
        auto assignPeer=find(handler,"496346|..4c89e94989bcc5........4889c2e8");
        auto comparePeer=find(handler,"448b4a|..4585c978..4b3bbccd........4c0f44fa");
        auto readPeer=find(poll,"448b53|..4585d20f88........807b..000f85");
        auto closed=find(handler,"41807e|..000f85........41807e..000f84");
        REQUIRE(assignPeer && comparePeer && readPeer && closed);
        steam=im.u32(assignPeer+8);
        peerSlot=im.u8(assignPeer);peerClosed=im.u8(readPeer+12);
        REQUIRE(steam==im.u32(comparePeer+10) && steam>local && steam<netActive &&
                peerSlot>=8 && peerSlot<=112 && !(peerSlot%4) && peerSlot==im.u8(comparePeer) &&
                peerSlot==im.u8(readPeer) && peerClosed>=peerSlot+4 && peerClosed<128 &&
                peerClosed==im.u8(closed));
        // Bound the peer array by both the native index check and the
        // distance to the next table. Never infer player capacity from a mod name.
        auto bound=find(im.text,"8b033987........74..83f8|..77..89c6488d53484c8d3436498d043648c1e0044c8da407........4939d4");
        if(bound && im.u32(bound-8)==local){
            auto n=U(im.u8(bound))+1;
            if(n>=1 && n<=64 && im.u32(bound+25)==steam+n*8)playerSlots=int(n);
        }
        REQUIRE(playerSlots && steam+U(playerSlots)*8<=netActive);
        // Follow the host's native confirmation action. The fourth argument
        // selects a ban. Verify that FALSE goes directly to the kick path,
        // skipping the Steam ID lookup and persistent ban list entirely.
        auto kickAction=[&]() -> U {
            auto action=call(loop,"448b8424........488b8c24........4189d94c89e2c78424........ffffffff|e8........80bc24........0074..84c0");
            if(!action.to || im.u32(action.at-29)!=im.u32(action.at-8))return 0;
            auto fn=im.function(action.to);
            auto flag=find(fn,"0fb681|........83f0014989d34489c24889ce4589c2c1ea1f");
            auto list=find(fn,"4c8b86|........488b86........4c39c074");
            auto skip=find(fn,"4584c90f84|........4d8b84c3........4d85c00f84");
            U start=skip+4+im.u32(skip);
            if(!skip || !fn.contains(start) || start>=skip)return 0;
            Span branch{start,skip};
            auto kicked=find(branch,"4489d24c8d05|........488d0d........4c899c24");
            auto remove=find(branch,"c743|..ffffffff4889f14531c9448b8424");
            if(!flag || !list || !skip || !kicked || !remove ||
               im.u32(flag)!=host || im.u32(list)!=peerList+8 || im.u32(list+7)!=peerList ||
               im.u32(skip+8)!=steam || im.u8(remove)!=peerSlot ||
               start!=kicked-6 || kicked>=remove ||
               !im.stringAt(im.rodata,kicked+4+im.u32(kicked),"kicked") ||
               !im.stringAt(im.rodata,kicked+11+im.u32(kicked+7),"net: player %d %s"))return 0;
            return action.to;
        };
        kickPlayer=kickAction();
        area="job progress";
        // Match the game's own loop across all tasks and jobs. The tracker
        // visibility and the amount paid out are independent of completion.
        auto signal=find(im.text,"41c601014869c6........480383........4889f2448b8b........4c8b00488d0d|........e8");
        auto mission=im.function(signal);
        if(signal && mission && im.stringAt(im.rodata,signal+4+im.u32(signal),"mission: job %zu, %s, done at tick %d")){
            auto defs=find(mission,"0fb681|........4889cb888424........84c00f84........488b81........482b81........48be................");
            auto scale=find(mission,"48b8|................48c1fa..4889d7480faff8488b81........482b81");
            auto states=find(mission,"488b81|........482b81........48c1f8..480fafc648897c24..48898424........4839c70f85........80bb........00");
            auto scan=find(mission,"488b83|........4c8b7424..31d231ff448b9b........4c8b83........488b8b........4805........");
            auto done=find(mission,"4883c2014805|........4983c0144881c1........4c39f273..393075..4584d274..803900410f95c2");
            if(defs && scale && states && scan && done){
                auto active=im.u32(defs),list=im.u32(defs+32),state=im.u32(states+7);
                auto ds=im.u32(done),ss=im.u32(done+11);
                if(active && active+4==list && list+8==im.u32(defs+25) && list==im.u32(scan)
                   && state==im.u32(scan+30) && state+8==im.u32(states)
                   && state>netActive && state<0x40000 && list<netActive && im.u32(states+43)==netActive
                   && ds>=64 && ds<=4096 && ss>=32 && ss<=4096 && im.u32(scan+36)==ds-8
                   && defs<scale && scale+22==states && scan<done && done<signal
                   && vectorScale(ds,im.u8(scale+11),im.read<uint64_t>(scale))
                   && vectorScale(ss,im.u8(states+14),im.read<uint64_t>(defs+38))){
                    missionActive=active;taskDefs=list;taskStates=state;
                    definitionStride=ds;stateStride=ss;
                }
            }
        }
        area="network delivery";
        spawnCalls[1]=call(handler,"c7442420000000004531c94c89e9488db424........4989f0|e8........eb");
        spawnCalls[2]=call(handler,"c7442420010000004531c94c89e9488db424........4989f0|e8........e9");
        REQUIRE(spawnCalls[1].to==deliver && spawnCalls[2].to==deliver);
        auto assign=call(send,"4189d889fa4c89f1|e8........498d8e........89fa");
        auto owner=im.function(assign.to);
        U array=field(owner,"488b81|........4489c64c8b81........4889cb4889d74929c0");
        U seen=field(send,"498d8e|........490396........e8........80b8........00");
        auto simulation=find(im.text,"4c8b83|........8bbb........41393c900f9581........4883c008");
        auto states=find(im.text,"440fb64670488b8b|........488b1044880411488b8b........4c8b");
        auto set=find(owner,"4c8b9b|........4883c008458804134c8b9b........4d8914d34939c1");
        if(array && array==seen && array==im.u32(assign.at+8) && array<local && local-array<4096 &&
           simulation && im.u32(simulation+6)==local && im.u32(simulation)==local+4){
            machines=array;simulators=local+4;
            // The remote driver query checks both the simulator and the
            // occupied byte. Coupled equipment can share a simulator.
            U seat=find(im.text,"488b83........428b04903b83........0f84........488b93|........42803c1200baffffffff");
            U occupiedWrite=field(handler,"498b85|........4889da4c89e9c6041801458b4608e8");
            if(seat && im.u32(seat-23)==simulators && im.u32(seat-13)==local &&
                im.u32(seat)==occupiedWrite && occupiedWrite>simulators && occupiedWrite<steam)occupied=occupiedWrite;
            if(states && set && im.u32(states+14)==array && im.u32(states)+24==im.u32(set) &&
               im.u32(set)+24==im.u32(set+15) && im.u32(set)>simulators && im.u32(set)<steam){
                spawnState=im.u32(states);spawnOwner=im.u32(set);spawnSteam=im.u32(set+15);
            }
        }
        // Only the player-initiated station order and the two manual reset
        // calls. Never detain load repairs, game scripts or network playback.
        auto orderSite=call(loop,"e8........4c89f24c89e1|e8........80bc24........000f84........488b8c24........488d8424");
        auto cab=call(loop,"4885c074..49639424........4531c94531c0|e8........498d8c24........4531c94531c0");
        auto forwardStation=call(loop,"85db0f88........89da4531c94531c04c89e1|e8........e9");
        auto mine=call(ui,"4c8d8424........8b90........4889c1|e8........89c3488d8c24");
        auto site=call(ui,"4c8d8424........8b90........4889c1|e8........894308488b8424");
        if(owns(orderSite.to,"555756534883ec684889cb4889d680b9........000f85........4c8b4a08") &&
           owns(mine.to,"4157415641554154555756534881ec........c5f8117424704d8b60084d8b28") &&
           owns(site.to,"4157415641554154555756534883ec..c5f8117424504d8b60084d8b30") &&
           im.u32(mine.at-7)==local && im.u32(site.at-7)==local){
            auto dispatch=im.function(orderSite.to);
            U pending=im.u32(orderSite.to+16);
            if(pending>0x80 && pending<local &&
               field(dispatch,"0fb74644c683|........01668983........807e4400")==pending &&
               find(dispatch,"8b4640488d15........4889bb........8bab........8983") &&
               field(dispatch,"4c8b4a08488d89........48898b|........488b3a")==pending-0x48){
                orderAction=orderSite;personalIndex=mine.to;siteIndex=site.to;orderBusy=pending;
            }
        }
        // Find the game's own respawn hint and independent per-machine
        // telemetry. Disable only the affected signal on an unknown build.
        auto flood=find(im.text,"80ba........0075..80ba........007e..c5f857c0c5f82f82........72..488d15........");
        auto diag=find(im.text,"0fb686........c5fa5ac0c5ca5a8e........84c075..80be........007e..c5e857d2c5f82f96........410f93c1");
        auto stats=im.function(diag);
        if(machines && flood && diag && im.stringAt(im.rodata,flood+39+im.u32(flood+35),"Engine flooded. {0}")){
            U mode=im.u32(flood+2),count=im.u32(flood+11),warm=im.u32(flood+26);
            if(mode>0x100 && mode<0x4000 && mode==im.u32(diag+3) && count==im.u32(diag+25) &&
               warm==im.u32(diag+40) && mode<count && count<warm && warm-mode<=128 && !(warm%4)){
                engine=mode;engineProbes=count;engineWarm=warm;
            }
            auto a=find(im.function(flood),"4989ca83b9..........75..8b81........85c078..488b89........498b92........4829ca");
            auto b=find(stats,"4183bf..........0f85........41399f........0f94c0");
            if(a && b && im.u32(a+25)==machines && im.u32(a+32)==machines+8 && im.u32(a+5)==im.u32(b+3)
               && im.u32(a+14)==im.u32(b+17) && im.u32(a+14)>machines && im.u32(a+5)<local
               && im.u32(a+5)>im.u32(a+14) && im.u32(a+5)-im.u32(a+14)<=64 && !(im.u32(a+5)%4)
               && im.u8(a+9) && im.u8(a+9)<128 && im.u8(a+9)==im.u8(b+7)){
                controlledIndex=im.u32(a+14);controlledKind=im.u32(a+5);vehicleKind=im.u8(a+9);
            }
        }
        if(controlledIndex && cab.to && cab.to==forwardStation.to && im.u32(cab.at-10)==controlledIndex &&
           owns(cab.to,"4157415641554154555756534881ec........c5f811b424........c5f811bc24........488b81") &&
           im.u32(cab.to+40)==machines+8){
            resetAction[0]=cab;resetAction[1]=forwardStation;
            // The in-cab yes/no window is drawn before the reset calls.
            // Confirm the five arguments, all three dispatch branches, two
            // English localization keys and result conversion independently.
            auto dialog=call(loop,"4189f08b8c24........0fb6d2440fb68c24........c57b11..24204183e001|e8........83f8020f84........83f8030f84........83f8010f85");
            auto panel=im.function(dialog.to);
            auto caption=find(panel,"83fb030f84........|488d0d........e8........c4e1f96e");
            auto labels=find(panel,"488d0d........c5f877e8........|488d0d........4889442460e8");
            if(dialog.at && (im.u8(dialog.at-7)&0xc7)==0x44 && owns(dialog.to,"4157415641554154555756534881ec........c5f811b424") &&
               caption && labels && im.stringAt(im.rodata,caption+7+im.u32(caption+3),"RESPAWN?") &&
               im.stringAt(im.rodata,labels+7+im.u32(labels+3),"Respawn") &&
               find(panel,"31db83f8010f94c3e9") && find(panel,"83fb030f94c30fb6db83c302") &&
               dialog.at<forwardStation.at && forwardStation.at-dialog.at<128)
                respawnDialog=dialog;
        }
        U park=field(stats,"0fb686|........83f001440fb6e0488b06c5ca5a86........440fb6b6........c57910d8");
        if(park>0x100 && park<0x3000 && find(stats,"4489642460c4c1f97ec0c4c1f96ed9c5f910d54489742458488d15........44896c2448"))parkReleased=park;
        auto arrayIn=find(stats,"4d8baf........498b87........48ba................4c29e848c1f8..480fafc24839c30f82");
        auto values=find(stats,"4869c3........488d15........4901c5c4c14a5a4504c4c1f97ec1c4c14a5a4500");
        if(machines && arrayIn && values && arrayIn+44+im.u32(arrayIn+40)==values &&
           im.u32(arrayIn+3)>machines && im.u32(arrayIn+3)<local && im.u32(arrayIn+3)+8==im.u32(arrayIn+10) &&
           find(stats,"c4c14a5a4514c5f913442438488b8c24........c4c14a5a4510c5f913442430") &&
           find(stats,"c4c14a5a4534c5f913442478c4c14a5a4530c5f913442470")){
            auto label=values+14+im.u32(values+10);
            constexpr char prefix[]="input throttle %.3f steer %.3f lift %.3f tilt %.3f brake %.3f handbrake %.3f slew %.3f reach %.3f lean %.3f jack %.3f winch %.3f outlet %.3f track_left %.3f track_right %.3f";
            const U step=im.u32(values+3);
            if(step>=56 && step<=4096 && !(step%4) &&
               vectorScale(step,im.u8(arrayIn+30),im.read<uint64_t>(arrayIn+16)) &&
               im.rodata.contains(label,sizeof prefix) && !memcmp(im.bytes+label,prefix,sizeof(prefix)-1)){
                drivingInputs=im.u32(arrayIn+3);inputStride=step;
            }
        }
        baseCount=0;
        const auto methods=vehicleMethods(im);
        if(machines && methods)for(U v=im.rodata.begin+16;v+methods.pose+8<=im.rodata.end && baseCount<bases.size();v+=8){
            if(im.read<uint64_t>(v-8) || im.read<uint64_t>(v-16))continue;
            const U pos=im.ptr(v+methods.position),face=im.ptr(v+methods.facing),pose=im.ptr(v+methods.pose);
            if(!pose || !face)continue;
            bool chassis=false;
            for(U offset=methods.facing+8;offset<methods.pose;offset+=8)
                if(im.ptr(v+offset)==methods.dispatch){chassis=true;break;}
            if(!chassis)continue;
            Basis b{};b.table=v;
            if(im.at(im.text,face,"c5f81082........4889c8c5f81101c3")){
                U forward=im.u32(face+4);
                if(forward<0x200 || forward>0x6000 || forward%16)continue;
                // The 3x4 basis immediately precedes the double-precision position.
                if(im.at(im.text,pos,"c5fe6f82........4889c8c5fe7f01") && im.u32(pos+4)==forward+32)
                    b.up=forward-16;
                else if(im.at(im.text,pos,"c5fe6f82........4889c8c5fe7f01") && im.u32(pos+4)==forward+48 &&
                        im.at(im.text,pose,"c5fe6f82........c5fe7f01c5fe6f82........") &&
                        im.u32(pose+4)+16==forward && im.u32(pose+16)==forward+16)b.up=forward;
                else if(im.at(im.text,pose,"c5fe6f82........c5fe7f01c5fe6f82........") && im.u32(pose+4)+32==forward &&
                        im.u32(pose+16)==forward)b.up=forward-16;
            }else if(im.at(im.text,face,"4c8b82........4889c831c94180b8........00740e496388........4869c9........488b92........c5f810440a40") &&
                     im.at(im.text,pos,"488b92........c5fe6f4260") && im.at(im.text,pose,"4883ec384c8b82........4889c8488b8a........")){
                b.spec=im.u32(face+3);b.bodies=im.u32(face+39);b.articulated=im.u32(face+15);
                b.index=im.u32(face+25);b.stride=im.u32(face+32);
                if(b.spec && b.spec<0x6000 && b.spec==im.u32(pose+17) && b.bodies==im.u32(pose+7) &&
                   b.bodies==im.u32(pos+3) && b.bodies==b.spec+16 && b.index && b.index<b.articulated &&
                   b.articulated<0x4000 && b.stride>=0x80 && b.stride<=0x800)b.up=0x30;
            }
            if(b.up){
                if(b.bodies)b.position=0x60;
                else if(im.at(im.text,pos,"c5fe6f82........4889c8c5fe7f01") && im.u32(pos+4)==b.up+48)
                    b.position=b.up+48;
                bases[baseCount++]=b;
            }
        }
        // Site equipment uses the game's own host removal, never a write to
        // a machine slot. Cross-check the roster, the receiver's independent
        // head test and the group shared by the eligibility and removal paths.
        auto siteFleet=[&]()->SiteFleet{
            if(!machines || !spawnState || !simulators || !occupied || !taskStates)return {};
            auto label=find(im.text,"41807b..00488d05........4c0f45c048894c24..488b9424........488d0d|........e8");
            if(!label || !im.stringAt(im.rodata,label+4+im.u32(label),"remove: %s%s at tick %d, %zu machine(s) with it"))return {};
            auto remove=im.function(label);
            auto roster=find(remove,"488b81|........48899424........488b91........4889cb4829d048c1f80348398424");
            auto head=call(remove,"48833cc2000f84........4889c2|e8........84c00f84........488b9424........4889d9");
            auto model=call(remove,"4889d9c5c9eff6|e8........488b9424........4889d94989c0e8");
            auto group=call(remove,"4c8b8424........4889da488d8c24........|e8........4c8ba424");
            if(!roster || im.u32(roster)!=machines+8 || im.u32(roster+15)!=machines ||
               !head.to || !model.to || !group.to || !(roster<head.at && head.at<model.at && model.at<group.at))return {};
            auto receive=call(im.text,"4889fa4889d9884424..e8........4889fa4889d9|e8........440fb64c24..");
            if(receive.to!=remove.begin || call(im.function(receive.at),"4889fa4889d9|e8........4189c184c00f85").to!=head.to)return {};
            auto kind=im.function(model.to);
            auto list=find(kind,"488b81|........4c8b81........4929c049c1f8034889d34c39c2");
            auto specs=field(kind,"488b81|........488b04d84883c4205b5e5fc3");
            if(!list || im.u32(list)!=machines || im.u32(list+7)!=machines+8 || specs!=machines+24)return {};
            auto drive=find(im.text,"4889cb4889d6e8........84c075..8b93|........80bb........0075..488b83........3b14b074..488d05........");
            auto check=im.function(drive);
            if(!drive || im.u32(drive)!=local || im.u32(drive+6)!=netActive || im.u32(drive+16)!=simulators ||
               !im.stringAt(im.rodata,drive+32+im.u32(drive+28),"someone is driving it") ||
               call(check,"488d4c24..4989f04889da|e8........4c8b5424..").to!=group.to)return {};
            // Recover mission.task.machine from the rescue task lookup, which
            // compares the instance string and iterates the normal task array.
            auto job=find(im.text,"488d8b|........488d5424..48897424..e8........488b4c24..89c6");
            if(!job || im.u32(job)!=taskDefs)return {};
            auto defs=im.function(im.target(job+14));
            auto step=find(defs,"4883c6014881c3|........4839fe73..833b..75..4c8b43..4c3b4508");
            auto member=find(defs,"4c8b43..4c3b450875..4d85c074..488b5500488b4b|..e8........85c0");
            if(!step || im.u32(step)!=definitionStride || !member || !im.u8(member) ||
               im.u8(member)+8!=im.u8(member-19) || U(im.u8(member))+32>definitionStride)return {};
            // The parser and editor agree on the task kinds that use a
            // machine. Drop also accepts an optional, nonempty target.
            auto mask=find(im.text,"b80100000048d3e0a9|........0f85........83f9..0f85........498b46..4885c0");
            auto editor=field(im.text,"8b3c90b8|........480fa3f80f83........c5f1efc9");
            if(!mask || !editor || im.u32(mask)!=editor || im.u8(mask+12)>=32 ||
               im.u8(mask+22)!=im.u8(member)+8)return {};
            U kinds=editor|(1u<<im.u8(mask+12));
            // Find tasks naming a class require every instance. Read that
            // type from the parser's task name switch, not a fixed enum.
            auto names=call(im.function(mask),"4489f9|e8........48894424..4183ff..0f84").to;
            auto types=im.function(names);
            if(!owns(names,"83f9..0f87........488d15........89c94863048a4801d0ffe0"))return {};
            U table=names+16+im.u32(names+12),last=im.u8(names+2);
            if(last>=32 || !im.rodata.contains(table,4*(last+1)))return {};
            for(U i=0;i<=last;i++){
                U text=table+im.u32(table+4*i);
                if((kinds&(1u<<i)) && im.at(types,text,"488d05........c3") &&
                   im.stringAt(im.rodata,text+7+im.u32(text+3),"find"))
                    return {remove.begin,head.to,model.to,check.begin,specs,im.u8(member),kinds,i};
            }
            return {};
        };
        fleet=siteFleet();
        area="network transport";
        // Both native reliable sends use the same connection, lane and
        // vector length convention. Verify against the receive loop too.
        auto reply=find(handler,"498b0e4c8b8424........31d2448b8c24........488b014529c1ff50|..");
        auto packet=find(im.text,"488b0b4c8b4424..31d2448b4c24..488b014529c1ff50|..");
        auto status=find(poll,"488b0b488b01ff50|..89c584c0");
        auto receive=find(poll,"488b0b488d9424........488b01ff50|..84c0");
        REQUIRE(reply && packet && status && receive && im.function(packet) &&
                im.u32(reply-12)==im.u32(reply-22)+8 && im.u8(packet-9)==im.u8(packet-16)+8);
        sendSlot=im.u8(reply);
        REQUIRE(sendSlot && sendSlot<=104 && !(sendSlot%8) && sendSlot==im.u8(packet) &&
                sendSlot+8==im.u8(status) && sendSlot+16==im.u8(receive));
        area="ready";return true;
#undef REQUIRE
    }
};
}
