#pragma once
#include <algorithm>
#include <string_view>
#include "image.hpp"
#include <array>
namespace money {
using U=uint32_t;
struct Call {
    U at=0,to=0;
    bool shared=false,tail=false;
    // Every callback must belong to one caller and point to a verified
    // function entry. Only explicitly recognized loader chains may leave
    // the image, and HookCall still has to verify the original destination.
    bool verified(const Image& im)const{
        if(!at || !to || !im.function(at).contains(at,5) || im.function(to).begin!=to)return false;
        if(!shared)return im.branch(at,tail?0xe9:0xe8)==to;
        auto dest=int64_t(at)+5+im.read<int32_t>(at+1);
        return !tail && im.u8(at)==0xe8 && (dest<0 || dest>=im.size);
    }
};
struct Layout {
    Call board, offers, classify[2], previews[2], buy, init, check, pump[2], rx[2], lookup[9], list[2];
    Call spawnCalls[3]{};
    Call orderAction{},resetAction[2]{},respawnDialog{};
    struct AttachmentMenu {
        Call open[2]{},choose{},request{};
        U world=0;
        explicit operator bool()const{return request.to!=0;}
    } attachments;
    Call stationButton[2]{};
    U camera=0,project=0,carrier=0,tools=0;
#include "tag_discovery.hpp"
    U orderBusy=0,personalIndex=0,siteIndex=0;
    U engine=0,engineProbes=0,engineWarm=0,controlledIndex=0,controlledKind=0,vehicleKind=0;
    U treadSpeed=0,wheelContacts=0;
    U drivingInputs=0,inputStride=0,parkReleased=0;
    U machines=0,simulators=0,occupied=0,spawnState=0,spawnOwner=0,spawnSteam=0;
    struct PlayerFrames {
        U firstWalker=0,histories=0,stride=0,position=0;
        explicit operator bool()const{return firstWalker && histories && stride && position;}
    } playerFrames;
    struct SiteFleet {
        U sendBack=0,head=0,model=0,check=0,descriptors=0,taskMachine=0;
        U machineTasks=0,findTask=0;
        explicit operator bool()const{return sendBack!=0;}
    } fleet;
    // Offsets are recovered once from the position, facing and body-pose
    // readers. Never invoke a virtual function on an unverified machine.
    struct Basis { U table=0,up=0,position=0,spec=0,bodies=0,articulated=0,index=0,stride=0; bool rotating=false; };
    std::array<Basis,64> bases{};
    size_t baseCount=0;
    U button=0,measureButton=0;
    U writeOwned=0,readCredits=0,profileDir=0;
    Call moneySave[2]{},jobAmount{},jobHint{};
    U jobHintHeight=0;
    Call jobOverview{};
    int playerSlots=0;
    U steamUserVersion=0,steamFriendsVersion=0;
    U peerSlot=0,peerClosed=0,peerRecords=0,sendSlot=0,kickPlayer=0,jobIncome=0,salesIncome=0;
    U missionActive=0,taskDefs=0,taskStates=0;
    U definitionStride=0,stateStride=0,ledgerStride=0;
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
    // The excavator turns its upper body independently. Its alternate
    // direction reader uses three chassis rows, unlike the generic dispatch.
    // Match the basis against both independent facing and position readers.
    static U rotationRows(const Image& im,U fn){
        auto code=im.function(fn);
        return fn && code.begin==fn?im.find(code,"c5f85982|........c4e269b882........c4e271b882........c5f81100"):0;
    }
    static bool rotatedFrame(const Image& im,U fn,U pos,U face){
        if(!im.at(im.text,face,"c5f81082........4889c8c5f81101c3") ||
           !im.at(im.text,pos,"c5fe6f82........4889c8c5fe7f01"))return false;
        U forward=im.u32(face+4),row=rotationRows(im,fn);
        return row && im.u32(row)==forward-16 && im.u32(row+9)==forward-32 &&
               im.u32(row+18)==forward && im.u32(pos+4)==forward+32;
    }
    // Read the same optional carrier pointer as the native "carrier" line.
    // Require the inverse "carries" walk to compare this exact field in the
    // same tool roster, with the same machine name formatter.
    void findCarrier(const Image& im,Span stats){
        carrier=tools=0;
        auto label=im.stringRef(stats,"carrier %s mount %s\n");
        if(!label)return;
        auto mount=im.find({std::max(stats.begin,label-128),label},
            "410fb686|........ba........4c8da424........4d8b86........4c89e1");
        auto name=im.find({std::max(stats.begin,label-64),label},"488b2cc2488b9424........|e8........4c8b8424");
        auto inverse=im.find(stats,"4c8b45004939b0|........75..488b9424........488d8c24........e8........48c744242001000000");
        auto scan=im.find(stats,"498b8f|........498b97........4839d10f84........4889d04989c94829c84c8d40f8");
        auto list=im.find(stats,"498baf|........4d8ba7........c68424........0048898424........48898424");
        if(!mount || !name || !inverse || !scan || !list || scan>=list || list>=inverse ||
           !im.target(name) || im.target(inverse+22)!=im.target(name))return;
        U owner=im.u32(inverse),array=im.u32(scan);
        if(owner>=0x80 && owner<0x6000 && owner%8==0 && owner==im.u32(mount+20) &&
           owner==im.u32(mount)+8 && array>=0x80 && array<machines && array%8==0 &&
           im.u32(scan+7)==array+8 && im.u32(list)==array && im.u32(list+7)==array+8){
            carrier=owner;tools=array;
        }
    }
    // Both control paths tail-call the same menu builder. Follow only those
    // jumps, the radial selection and the corresponding host request. The
    // physical coupler and station orders have their own unrelated actions.
    AttachmentMenu findAttachments(const Image& im,Span loop,Span handler)const{
        AttachmentMenu m;
        auto builder=im.referencing("switch attachment: sit in a machine that takes attachments");
        if(!builder || !im.stringRef(builder,"no other attachment of yours fits this machine"))return {};
        // Independently read the captured world from the input guard, the
        // choice list and the notification path. Never assume its position.
        auto guard=im.find(builder,"4889cb80380075..488b49|..8b81........85c078");
        auto list=im.find(builder,"e8........488b73|..85c00f88");
        auto message=im.find(builder,"c64424..00488b5b|..48894424..48c7");
        if(!guard || !list || !message)return {};
        m.world=im.u8(guard);
        if(!m.world || m.world>120 || m.world%8 || m.world!=im.u8(list) || m.world!=im.u8(message))return {};

        // Start with the shared destination. Stack sizes, register saves,
        // padding and the order of the input handlers can all change.
        // Walk back over the nonvolatile pops and stack release of this
        // particular branch. Adjacent radial actions have similar arguments.
        auto arguments=[&](Span owner,U at,Pattern p){
            U end=at;
            while(end>owner.begin && im.u8(end-1)>=0x58 && im.u8(end-1)<=0x5f){
                --end;
                if(end>owner.begin && im.u8(end-1)==0x41)--end;
            }
            U release=im.at(owner,end-4,"4883c4..")?4:im.at(owner,end-7,"4881c4........")?7:0;
            return release && im.at(owner,end-release-p.n,p);
        };
        Span radial{};
        for(auto p=im.bytes+im.text.begin,stop=im.bytes+im.text.end-4;p<stop;++p){
            p=static_cast<const uint8_t*>(memchr(p,0xe9,size_t(stop-p)));
            if(!p)break;
            auto at=U(p-im.bytes);
            if(int64_t(at)+5+im.read<int32_t>(at+1)!=builder.begin)continue;
            auto owner=im.function(at);
            if(!owner.contains(at,5) || !im.callsTo(loop,owner.begin))return {};
            bool first=arguments(owner,at,"498b8b........400fb6d7");
            bool second=arguments(owner,at,"498b41..498b49..0fb610");
            if(first==second)return {};
            auto& entry=m.open[second?1:0];
            if(entry.at)return {};
            entry={at,builder.begin,false,true};
            if(second)radial=owner;
        }
        if(!m.open[0].at || !radial || im.callsTo(im.text,builder.begin))return {};
        auto select=im.referencing("none of yours fits this machine");
        if(!select || !im.stringRef(select,"sit in a machine that takes attachments"))return {};
        for(U at=radial.begin;at+5<=radial.end;++at){
            if(im.branch(at,0xe9)!=select.begin)continue;
            if(m.choose.at || !arguments(radial,at,"48c1e1054801ca498b49.."))return {};
            m.choose={at,select.begin,false,true};
        }
        // The network receiver must call the switch handler using the
        // same authenticated peer field that the roster and pump read.
        auto action=im.find(handler,"4139c0440f47c0488db424........418b56..4c89e94989f1|e8........e9");
        auto target=im.target(action);
        if(!m.choose.at || !target || im.u8(action-7)!=peerSlot ||
           !im.stringRef(im.function(target),"switch: player %d's %s refused at tick %d: %s"))return {};
        m.request={action,target};
        return m;
    }
    // Follow the game's own player -> walker -> accepted state history.
    // The host has this data even for a completely unmodified guest.
    PlayerFrames findPlayerFrames(const Image& im,Span handler)const{
        if(!machines || !simulators || !peerSlot)return {};
        auto walk=im.referencing("net: the walker stood on its start ring spot (%.2f, %.2f)");
        auto index=im.find(walk,"488b83|........4c8b83........486393........480393........4929c049c1f8034c39c2");
        auto place=im.find(walk,"486393|........4889d9480393........e8........807c24..00");
        if(!index || !place || im.u32(index)!=machines || im.u32(index+7)!=machines+8 ||
           im.u32(index+14)!=local || im.u32(place)!=local)return {};
        U base=im.u32(index+21);
        if(!base || (base%8) || base>=machines || machines-base>0x2000 || im.u32(place+10)!=base)return {};

        // The peer reset path uses the same walker base and empties that
        // machine's history. Cross-check it against the receive path below.
        auto peer=im.find(handler,"458b46|..498b85........488b78304839781074..4963d849039d........4c89e94889dac5f877e8");
        if(!peer || im.u8(peer)!=peerSlot || im.u32(peer+24)!=base)return {};
        auto reset=im.function(im.target(peer+37));
        auto clear=im.find(reset,"4c8b83|........488d14764d8d04d04d8b08498b5010c4c17a7f08");
        auto owner=im.find(handler,"498b85|........8b04903b8424........0f84");
        auto history=im.find(handler,"486bc218490385|........40c0ed034c8b4008488b084989c18b8424........4939c874..413980........73");
        auto push=im.find(handler,"488b4c24..488d9424........|e8........b90f000000c5f96eb424........");
        if(!clear || !owner || im.u32(owner)!=simulators || !history || !push ||
           push<=history || push-history>1024 || im.u32(history+21)!=im.u32(push+15))return {};
        U field=im.u32(history);
        if(field!=im.u32(clear) || field<=simulators || field>=steam || field%8)return {};

        // The comparison uses the tick at the start of the last entry.
        // Verify the negative displacement against both the copy size
        // and the vector's end-pointer increment in the insertion routine.
        auto append=im.function(im.target(push));
        auto compare=im.find(append,"8b023983|........0f83........48b9");
        auto step=im.find(append,"41b8|........4889fa4889d9e8........48814608........");
        if(!compare || !step)return {};
        U stride=im.u32(step);
        if(stride<16 || stride>0x4000 || stride%4 || stride!=im.u32(step+19) ||
           stride+im.u32(compare)!=0 || stride+im.u32(history+33)!=0)return {};
        // Recover the first body's position relative to the stored tick.
        // Independently check the same XYZ doubles in the native pose log.
        auto body=im.find({history,push},"488d8c24|........41b8........488d9424........4c894c24..898424........488dbc24");
        auto xyz=im.find(handler,"c5f9108424|........4088ac24........888424........0fb68424........c5f9118424........c5fb108424........");
        if(!body || !xyz || xyz<=push || xyz-push>256 ||
           im.u32(body+26)!=im.u32(push-4) || im.u32(body+14)!=im.u32(xyz) ||
           im.u32(xyz)!=im.u32(push+15)+8 || im.u32(xyz+41)!=im.u32(xyz)+16)return {};
        U position=im.u32(body)-im.u32(push-4);
        if(position<4 || position>64 || position%4 || position+24>stride || im.u32(body+6)<24)return {};
        return {base,field,stride,position};
    }
    // The Jobs hint and the free-play message are the two branches of
    // the same layout. Verify the matching draw and font-height calls,
    // including the style passed by each branch, before extending the hint.
    void findJobHint(const Image& im,Span card){
        U hint=im.stringRef(card,"tick a job to keep it on screen");
        U empty=im.stringRef(card,"no jobs on this site · free play");
        auto pair=[&](U label){
            if(!label || !im.at(card,label,"488d0d........e8........") ||
               !im.at(card,label+12,"4889c7e8........897424284989c04989f9ba........c744242000000000488b8c24........e8........b9........e8........") ||
               im.u32(label+31)!=im.u32(label+57))return Call{};
            return Call{label+51,im.target(label+51)};
        };
        auto draw=pair(hint),other=pair(empty);
        if(!draw.verified(im) || !other.verified(im) || draw.to!=other.to ||
           !im.target(hint+7) || im.target(hint+7)!=im.target(empty+7) ||
           !im.target(hint+15) || im.target(hint+15)!=im.target(empty+15))return;
        U height=im.target(draw.at+10);
        if(!height || height==draw.to || im.target(other.at+10)!=height ||
           !im.at(card,draw.at+15,"c5fa1015........488d8c24........c4e269a98424........") ||
           !im.find(im.function(draw.to),"4c89cf4c898424........e8........488b5424..4889f1c5fa108424........"))return;
        jobHint=draw;
        jobHintHeight=height;
    }
    // The pinned overview and Escape card use the same ImGui Begin.
    // Verify both calls and the pinned job reader, without assuming a
    // window size, a build address or a fixed set of ImGui flags.
    static Call findJobOverview(const Image& im,Span loop,Span card){
        auto begin=[&](Span body,U name){
            if(!name || !im.at(body,name-8,"41b8........31d2488d0d........e8........"))return Call{};
            return Call{name+7,im.target(name+7)};
        };
        auto reference=begin(card,im.stringRef(card,"esc card"));
        if(!reference.verified(im))return {};
        Call found{};
        Span rest=im.text;
        while(auto name=im.stringRef(rest,"mission")){
            rest.begin=name+7;
            auto body=im.function(name);
            auto draw=begin(body,name);
            if(draw.to!=reference.to || !draw.verified(im) || !im.stringRef(body,"untitled job") ||
               im.callsTo(loop,body.begin)!=1)continue;
            if(found.at)return {};
            found=draw;
        }
        return found;
    }
    // Bind only the currency token on unfinished tasks with a reward. The row
    // is shared by the Escape card and pinned jobs. Both measure and draw
    // the completed string, including any wrapped lines, in the same font.
    Call findJobAmount(const Image& im,Span card)const{
        if(!taskDefs || !definitionStride)return {};
        auto listCall=im.find(card,"4189e84889f24889d94183e001c5e25cdf|e8........b901000000e8");
        auto list=im.function(im.target(listCall));
        auto rowCall=im.find(list,"4889f94939c5480f43d548895424..488d5424..|e8........488b8b........488b93........");
        auto row=im.function(im.target(rowCall));
        if(!rowCall || !row || im.callsTo(list,row.begin)!=2 ||
           im.u32(rowCall+8)!=taskDefs+8 || im.u32(rowCall+15)!=taskDefs)return {};
        // Confirm the positive, unfinished reward branch and the native
        // formatter that joins the original description and money string.
        auto value=im.find(row,"c5fa108d|........c5f857c0c5f82fc80f86........84db0f84........");
        auto cash=im.find(row,"c5f25ac94889f148894424..|e8........48897424204c8b8c24........488d8c24........488d15........4c8b8424........e8");
        if(!value || !cash || im.u32(value)>=definitionStride || value+26+im.u32(value+22)!=cash-28 ||
           !im.at(row,cash-28,"488db424........488d8424........") ||
           !im.stringAt(im.rodata,cash+33+im.u32(cash+29),"{0}, {1}") ||
           !im.target(cash+41))return {};
        // The real payout path reads the same field from the same task
        // definition and uses the same double-to-currency constructor.
        auto pay=im.referencing("credits: %s paid %.2f at tick %d, %.2f in the account");
        auto defs=im.find(pay,"488bb1|........488b81........48b9................4829f048c1f8..480fafc14839c2");
        auto step=im.find(pay,"4869d2|........c5f057c94801d6c5fa1086........c5f82fc8");
        auto label=im.find(pay,"c5da5a8e........|e8........48b8................4c8b5424");
        auto formatter=im.target(cash);
        if(!defs || !step || !label || !formatter || im.u32(defs)!=taskDefs || im.u32(defs+7)!=taskDefs+8 ||
           im.u32(step)!=definitionStride || im.u32(step+15)!=im.u32(value) ||
           im.u32(label-4)!=im.u32(value) || im.target(label)!=formatter ||
           !im.stringRef(im.function(formatter),"%.0f"))return {};
        return {cash,formatter};
    }
    bool coreVerified(const Image& im)const{
        // Validate the whole required set before asking the loader for
        // the first hook. No two controls may claim overlapping bytes.
        const Call core[]={init,board,classify[0],classify[1],offers,buy,check,
            lookup[0],lookup[1],lookup[2],lookup[3],lookup[4],lookup[5],lookup[6],lookup[7],lookup[8],
            list[0],list[1],rx[0],rx[1],pump[0],pump[1],moneySave[0],moneySave[1]};
        for(auto& q:core){
            if(!q.verified(im))return false;
            for(auto& other:core){
                if(&q==&other)break;
                if(other.at<q.at+5 && q.at<other.at+5)return false;
            }
        }
        return true;
    }
#include "rental_discovery.hpp"
    bool resolve(const Image &im){
        *this={};
        steamUserVersion=im.steamVersion("SteamAPI_SteamUser_v");
        steamFriendsVersion=im.steamVersion("SteamAPI_SteamFriends_v");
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
        attachments=findAttachments(im,loop,handler);
        // A slot can be assigned before the map has finished transferring.
        // Match the native pending-records check to the field cleared when
        // the game logs completion. Never guess its offset on another build.
        peerRecords=0;
        auto pending=field(poll,"488b93|........4885d274..488b0b4c8d05");
        auto complete=find(poll,"8b53..488d0d|........4c29e0");
        auto cleared=find(poll,"e8........48c783|........00000000c683........00");
        if(complete && cleared>complete && cleared-complete<96 && im.u8(complete-4)==peerSlot &&
           pending>peerClosed && pending<0x1000 && !(pending%8) && im.u32(cleared)==pending &&
           im.stringAt(im.rodata,complete+4+im.u32(complete),"net: player %d has its records %.1f s after it joined"))
            peerRecords=pending;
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
            auto done=find(mission,"4883c2014805|........4983c0..4881c1........4c39f273..393075..4584d274..803900410f95c2");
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
                    // The completion loop advances a third array containing
                    // saved ticks. Its width must agree with the save decoder.
                    const U step=im.u8(done+7);
                    if(step>=20 && step<=124 && step%4==0 &&
                       find({done,signal},"453918400f9fc7"))ledgerStride=step;
                }
            }
        }
        auto card=im.referencing("tick a job to keep it on screen");
        if(im.stringRef(card,"esc card") && im.stringRef(card,"##job")){
            jobOverview=findJobOverview(im,loop,card);
            jobAmount=findJobAmount(im,card);
            if(jobAmount.at)findJobHint(im,card);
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
        playerFrames=findPlayerFrames(im,handler);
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
        // Identify the shared Spawn/Respawn control and the separate
        // site-copy control. The Despawn call independently verifies the ABI.
        auto spawnKey=im.stringRef(ui,"##spawn"),siteKey=im.stringRef(ui,"##site");
        auto dropKey=im.stringRef(ui,"##despawn");
        if(spawnKey && siteKey && dropKey && spawnKey<siteKey && siteKey<dropKey){
            auto spawnButton=call(ui,"488d0d........4889442438895c24304c897c2420c579d6742428|e8........84c074");
            auto siteButton=call(ui,"488d0d........48895424384889c2c7442440000000008974243048897c24284c89742420|e8........84c00f85");
            auto dropButton=call(ui,"488d0d........895424304889c2c744244000000000488974243848895c2420c5f9d67c2428|e8........84c00f84");
            auto branch=find(ui,"41807c2411000f84........488d0d........|e8........48897424504889c2");
            if(branch && im.target(branch)==translate && im.stringRef({branch-8,branch},"RESPAWN") &&
               im.stringRef({spawnButton.at,siteButton.at},"RESPAWN") &&
               im.stringRef({dropButton.at,dropButton.at+320},"SPAWN") &&
               spawnButton.at==spawnKey+27 && siteButton.at==siteKey+37 && dropButton.at==dropKey+38 &&
               spawnButton.to && siteButton.to==spawnButton.to && dropButton.to==spawnButton.to &&
               owns(spawnButton.to,"4157415641554154555756534881ec........c5f811742470") &&
               find(im.function(spawnButton.to),"488bac24........488bb424........440fb6b424")){
                stationButton[0]=spawnButton;stationButton[1]=siteButton;
            }
        }
        // Match the live eye vector to the yaw, pitch and field-of-view
        // reads in the camera diagnostic. Use Dirt Town's own nameplate
        // projection, including roll and its native screen aspect convention.
        auto eye=find(loop,"c4c179109c24|........c4417b108c24........c59259c0c4417b10ac24........");
        auto angles=find(loop,"c4417a10ac24|........488d8c24........c4417a108c24........c57811e9c57811ca");
        auto lens=find(loop,"c4c1425a8424|........c4e1f97e..c5fa1005........c4c17a598c24");
        auto names=call(loop,"c4c17e6f8424........488d9424........4989f84c89f1c5fe7f8424........c5f877|e8........");
        auto screen=call(im.function(names.to),"488d8424........4889442420c5f877|e8........84c074..c57a108424........c5782f05");
        auto projectFn=im.function(screen.to);
        if(eye && angles && lens && angles<lens && lens<eye && eye-angles<256 &&
           im.u32(eye)>machines && im.u32(eye)<0x1000000 && !(im.u32(eye)%8) &&
           im.u32(eye+10)==im.u32(eye)+16 && im.u32(eye+24)==im.u32(eye)+8 &&
           im.u32(angles)==im.u32(eye)+32 && im.u32(angles+18)==im.u32(eye)+36 &&
           im.u32(lens)==im.u32(eye)+40 && im.u32(lens+23)==im.u32(eye)+44 &&
           im.u32(names.at-30)==im.u32(eye)+96 &&
           owns(screen.to,"5756534881ec........c5f811b424........c5f811bc24") &&
           find(projectFn,"c5fa104120c5fa119424........c5fa119c24........c5f877e8........c5fa104624") &&
           find(projectFn,"c5fa104628c5fa114340c5fe6f07c5fe7f442420c5f877e8........84c074..488b9424........")){
            camera=im.u32(eye);project=screen.to;
            finalView=findFinalView(im);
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
        // Read the game's own machine diagnostic values. The two variadic
        // arguments after the format are speed (r8) and tread speed (r9).
        U speed=find(stats,"c5f810c8c5ca5a86|........c4c1f97ec1c5ca5a86........896c2470c5f910e8c5f25ac9488b8c24........");
        U speedFmt=find(stats,"4489642460c4c1f97ec0c4c1f96ed9c5f910d54489742458|488d15........44896c2448");
        auto formatAt=[&](U ins,std::string_view head){
            U addr=ins+7+im.u32(ins+3);
            return ins && im.rodata.contains(addr,head.size()) && !memcmp(im.bytes+addr,head.data(),head.size());
        };
        if(speed && speedFmt>speed && speedFmt-speed<96 && im.u32(speed)==im.u32(speed+13)+4 &&
           im.u32(speed)<0x3000 && formatAt(speedFmt,"speed %.3f\ntread_speed %.3f\nrpm "))
            treadSpeed=im.u32(speed);
        // A byte vector indexed by wheel, bounds-checked by the telemetry loop.
        U contacts=find(stats,"488b8e|........488b86........c4c14a5a96........c4c14a5a8e........c4c14a5a86........c4c1f97ed0c5e957d24829c84939c47309420fb60421");
        if(contacts && im.u32(contacts)>0x80 && im.u32(contacts)<0x3000 && im.u32(contacts)+8==im.u32(contacts+7)){
            Span nearby{contacts,std::min(stats.end,contacts+U(180))};
            U wheelFmt=im.find(nearby,"48899424........|488d15........");
            if(formatAt(wheelFmt,"wheel %zu contact %d len "))wheelContacts=im.u32(contacts);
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
        findCarrier(im,stats);
        baseCount=0;
        const auto methods=vehicleMethods(im);
        if(machines && methods)for(U v=im.rodata.begin+16;v+methods.pose+8<=im.rodata.end && baseCount<bases.size();v+=8){
            if(im.read<uint64_t>(v-8) || im.read<uint64_t>(v-16))continue;
            const U pos=im.ptr(v+methods.position),face=im.ptr(v+methods.facing),pose=im.ptr(v+methods.pose);
            if(!pose || !face)continue;
            Basis b{};b.table=v;
            bool chassis=false;
            for(U offset=methods.facing+8;offset<methods.pose;offset+=8){
                auto fn=im.ptr(v+offset);
                if(fn==methods.dispatch){chassis=true;break;}
                if(rotatedFrame(im,fn,pos,face)){chassis=b.rotating=true;break;}
            }
            if(!chassis && im.at(im.text,face,"c5f81082........4889c8c5f81101c3") &&
               im.at(im.text,pos,"c5fe6f82........4889c8c5fe7f01c5f877c3")){
                // Even when a new heading implementation cannot verify
                // tilt, two matching accessors still establish a tag point.
                const U forward=im.u32(face+4);
                if(forward>=0x200 && forward<=0x6000 && !(forward%16) &&
                   im.u32(pos+4)==forward+32 && im.text.contains(pose)){
                    b.position=im.u32(pos+4);
                    bases[baseCount++]=b;
                }
                continue;
            }
            if(!chassis && !im.at(im.text,pos,"56534883ec..c5f8117424..488b02488b80"))continue;
            if(chassis && im.at(im.text,face,"c5f81082........4889c8c5f81101c3")){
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
            }else if(chassis && im.at(im.text,face,"4c8b82........4889c831c94180b8........00740e496388........4869c9........488b92........c5f810440a..") &&
                     im.at(im.text,pos,"488b92........c5fe6f42..") && im.at(im.text,pose,"4883ec384c8b82........4889c8488b8a........")){
                b.spec=im.u32(face+3);b.bodies=im.u32(face+39);b.articulated=im.u32(face+15);
                b.index=im.u32(face+25);b.stride=im.u32(face+32);
                // Recover the orientation row relative to the native facing
                // and position readers, including padding before the basis.
                U forward=im.u8(face+48),position=im.u8(pos+11);
                if(b.spec && b.spec<0x6000 && b.spec==im.u32(pose+17) && b.bodies==im.u32(pose+7) &&
                   b.bodies==im.u32(pos+3) && b.bodies==b.spec+16 && b.index && b.index<b.articulated &&
                   b.articulated<0x4000 && b.stride>=0x80 && b.stride<=0x800 &&
                   forward>=32 && !(forward%16) && position==forward+32 && position<128 && position+32<=b.stride){
                    b.up=forward-16;b.position=position;
                }
            }
            if(b.up){
                if(!b.bodies && im.at(im.text,pos,"c5fe6f82........4889c8c5fe7f01") && im.u32(pos+4)==b.up+48)
                    b.position=b.up+48;
                // Some tool readers select a mount-dependent pivot. The raw
                // origin is used both by their default branch and the final
                // pivot addition. Never apply a vehicle offset to a tool.
                if(!b.position && !b.spec){
                    auto body=im.function(pos);
                    U origin=im.find(body,"c5fe6f82|........c5fe7f00c5f877c3");
                    U pivot=im.find(body,"c5f0598a|........c4e269b88a........c4e2719882........c5fc5ac0c5fd5882........c5fd1100");
                    if(body.begin==pos && origin && pivot && im.u32(pivot)==b.up &&
                       im.u32(pivot+9)==b.up-16 && im.u32(pivot+18)==b.up+16 &&
                       im.u32(pivot+30)==b.up+48 && im.u32(origin)==b.up+48)b.position=im.u32(origin);
                }
            }else{
                // Suspension/interpolation models read the current and previous
                // world positions. Use the current sample for tags only.
                auto code=im.function(pos);
                auto current=im.find(code,"c5fd108b|........c4e37904db09c4e26198c2c5fa1010c5f82f15");
                auto last=im.find(code,"c5fd109b|........c4e27918d2c5f55ccbc5fd5ac9c5e859d1c5fc5ad2c5e558ca");
                if(code.begin==pos && current && last && last>current && last-current<128 &&
                   im.u32(current)>=0x200 && im.u32(current)<0x6000 && !(im.u32(current)%16) &&
                   im.u32(last)>im.u32(current) && im.u32(last)-im.u32(current)<=512 &&
                   im.find(code,"c5fc5ac0c5f55cc84889f0c5fd110e"))b.position=im.u32(current);
            }
            if(b.up || b.position)bases[baseCount++]=b;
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
        if(fleet) findRentals(im);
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
