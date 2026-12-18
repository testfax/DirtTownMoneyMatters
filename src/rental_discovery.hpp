// Every hook belongs to a verified parent function. A failed rental probe
// disables dispatch without preventing the ordinary shop from opening.
struct RentalLayout {
    Call tab{},fill{},caption{},grid{},ticket{},rail{},footer{},paint{},duplicate{},name{};
    // Optional, verified independently so a changed attachment ABI cannot
    // disable timekeeping or the other companies' equipment.
    Call deliverySettings{};
    // Optional paint readers. A changed material ABI must not block a
    // contract, a delivery or the normal per-model paint selection.
    Call toolArea{},toolSurfaces[5]{};
    Call catalogRows[2]{},candidates[4]{};
    bool isolated()const{return catalogRows[0].to && candidates[0].to;}
    U palette=0,lineHeight=0;
    float ticketFraction=0;
    U inspectFit=0,equip=0,definitions=0,compatible=0;
    U armTable=0,armFor=0,tiltState=0,requestTilt=0;
    U requestGate=0,gateSupported=0,gateState=0;
    Span methods{};
    bool gate()const{return deliverySettings.to && requestGate && gateSupported && gateState && methods;}
    bool tools()const{return inspectFit && equip && definitions && compatible;}
    bool tilt()const{return tools() && armTable && armFor && tiltState && requestTilt;}
    U shop=0,category=0,selection=0,other=0;
    U assign=0,stand=0,clock=0,areas=0,groups=0;
    U left=0,right=0,groupKey=0,members=0;
    bool detaches=false;
    explicit operator bool()const{return isolated() && name.to && assign && tab.to && shop && category && selection && other && grid.to && ticket.to && rail.to && footer.to && fill.to && caption.to && paint.to && duplicate.to && stand && clock && areas && groups;}
} rental;
void findRentals(const Image& im){
    auto call=[&](Span f,Pattern p){
        U a=im.find(f,p);Call c{a,im.target(a)};return c.verified(im)?c:Call{};
    };
    // Follow both calls in the station's Equip command. The ordinary order
    // chooses a machine by owner. Rentals already know the exact two slots.
    auto action=im.referencing("equip: %s %s %s asked of the host at tick %d");
    auto inspect=call(action,"440fb6ce4d89f84889fa4889d9|e8........4989c24885c00f85........896c24..440fb6ce4d89f84889fa4889d9e8");
    auto attach=call(action,"896c24..440fb6ce4d89f84889fa4889d9|e8........4989c2e9");
    auto select=call(action,"4489c6448b81........4889cb4889d7|e8........4c8d15");
    auto body=im.function(attach.to);
    auto table=im.find(body,"4889cb488b89|........4889d64489cd488b83........488dbc24");
    if(attach.to && inspect.to && select.to && table && im.u32(table)==machines && im.u32(table+13)==machines+8 &&
       im.u32(select.at-10)==local && im.stringRef(body,"equip: %s %s %s at tick %d") &&
       im.stringRef(im.function(inspect.to),"it does not fit that machine") &&
       im.stringRef(im.function(inspect.to),"it is on another machine")){
        rental.inspectFit=inspect.to;rental.equip=attach.to;
        // Reuse the station's actual (tool, machine, definitions) predicate
        // to check which attachments the current loader accepts.
        auto search=im.function(select.to);
        auto defs=call(search,"488b7308488b3b4d8b7424084d8b3c24|e8........4989c0488d5424..488d4c24..");
        auto fit=call(search,"48897424..48897c24..4c897424..4c897c24..|e8........84c074..8b9424........4d89e0");
        auto defs2=call(search,"4c89f24889e9c5f877e8........488b7308488b3b4c8b60084c8b28|e8........488d5424..488d4c24..48897424..4989c0");
        auto fit2=call(search,"4989c048897c24..4489f64c896424..4c896c24..|e8........84c075");
        if(defs.to && defs.to==defs2.to && fit.to && fit.to==fit2.to &&
           im.find(im.function(fit.to),"48ba6c617267655f6275493955000f85........41bf01000000")){
            rental.definitions=defs.to;rental.compatible=fit.to;
        }
    }
    // The tiltrotator is an excavator setting. It is never a loose delivery.
    auto order=im.referencing("order: %s asked of the host at tick %d");
    auto toggle=call(order,"4584ff4963d64c89d10fb68424........4c8d7c24..440f44c0|e8........e9");
    auto arm=call(order,"4889c2498b8a........|e8........4c8b9424........4c8b5c24..4885c074..4889c1e8");
    auto state=call(im.function(toggle.to),"4889c54885c00f84........4889c1|e8........4885c00f95c04038f80f84");
    auto armAgain=call(im.function(toggle.to),"488b14f24885d20f84........488b89........|e8........4889c54885c00f84");
    if(toggle.to && arm.to && arm.to==armAgain.to && state.to && im.target(arm.at+26)==state.to &&
       im.u32(arm.at-4)==im.u32(armAgain.at-4) && im.u32(arm.at-4)<machines && im.stringRef(order,"tiltrotator")){
        rental.armTable=im.u32(arm.at-4);rental.armFor=arm.to;
        rental.tiltState=state.to;rental.requestTilt=toggle.to;
    }
    auto boardFn=im.function(board.to);
    auto tab=call(boardFn,"c5f97ec24809c2488d8424........4989c048898424........|e8........84c074..488b8424........c680........01");
    if(tab.at>160 && im.stringRef({tab.at-160,tab.at},"SHOP") && im.stringRef({tab.at-96,tab.at},"##tab"))
        rental.tab=tab;
    // Observe the SHOP face and baseline, which are inset from its hit box.
    if(rental.tab.to){
        Span strip{tab.at,std::min(boardFn.end,tab.at+U(768))};
        auto fill=call(strip,"48899424........c5fa11ac24........|e8........488b8c24........c5fa108424........84db0f85");
        auto caption=call(strip,"488b8c24........c4c17814c589442428c5fa7ec0c4c17858c3c4c1f97ec0|e8........488b8424........c5fa108424........");
        if(fill.to && caption.to && fill.at<caption.at && (!jobHint.to || caption.to==jobHint.to) &&
           im.find(im.function(caption.to),"4c89cf4c898424........e8........488b5424..4889f1c5fa108424........")){
            rental.fill=fill;rental.caption=caption;
        }
    }
    // RENTAL calls the same Delivery Settings popup as the personal order
    // path. Nothing is patched here. Accept the callback only if the option
    // handler, mutable tool/arm selection and private order result agree.
    auto settings=call(boardFn,"c5f877e8........488d8c24........4c8d8424........4889c2|e8........0fb68c24........e8........e8");
    auto palette=call(boardFn,"31c9e8........31d2488d8c24........898424........|e8........e8");
    auto height=call(boardFn,"e8........c5fa118424........b905000000|e8........c5fa118424........b903000000e8........488dbc24");
    auto popup=im.function(settings.to);
    auto option=call(popup,"c4e1f97ec2|e8........8b57284189c784c00f85");
    auto submit=call(popup,"4c896424388974243048895c2420c5f9d67c2428|e8........84c00f85");
    auto submitHit=call(im.function(submit.to),"4889eac64424..00|e8........89c784c00f84........4584f60f85");
    auto titleCall=call(popup,"498b4628488b4808|e8........488d8c24");
    if(settings.at>96 && palette.to && height.to && height.to==im.target(height.at-19) &&
       height.to==im.target(height.at+19) && (!jobHintHeight || height.to==jobHintHeight) &&
       im.find(im.function(palette.to),"89430cc5f8114424..e8........894310") && translate && titleCall.to==translate &&
       im.target(settings.at-24)==translate && im.stringRef({settings.at-96,settings.at},"DELIVERY SETTINGS") &&
       im.stringRef(boardFn,"delivery settings") && im.stringRef(boardFn,"dipper arm") &&
       im.stringRef(popup,"delivery settings") && im.stringRef(popup,"##abort") &&
       im.stringRef(popup,"##option") && im.stringRef(popup,"##order") && im.stringRef(popup,"SPAWN") &&
       option.to && option.to==rental.tab.to && submitHit.to==option.to &&
       im.find(popup,"488b18488b7808488b034889bc24........c57a1020") &&
       im.find(popup,"4b8d446d00448b4424..4889e948c1e0044801c7488b43184c8b4f088b5004") &&
       im.find(popup,"488b401848635424..48c1e205480310e8........e9") &&
       im.find(popup,"488b481084db0f85........837c24..010f944120") &&
       im.find(popup,"488b8424........488b4020488b384885ff0f84") &&
       im.find(popup,"4c8b6050488b5038488b4048c57a590d........80380075..0fb6721283f601") &&
       im.find(popup,"488b8424........488b5858488b7060488d7b30807b7800") &&
       im.find(popup,"8b46408943700fb74644c643780166894374")){
        rental.deliverySettings=settings;rental.palette=palette.to;rental.lineHeight=height.to;
    }
    // Only intercept the board's catalog child. Cross-check the destination
    // against the independently discovered Site Register BeginChild at bind.
    auto grid=call(boardFn,"488d0d........c5f2590d........c4415a5cdfc4c17a5cc4c5fa5fc1c5a014c0c5f8138424........|e8........488b05........488b00");
    if(grid.at>42 && im.stringRef({grid.at-42,grid.at},"magnets"))rental.grid=grid;
    // Verify the station's SHOP view and selected item against independent
    // writes in its main tabs, sub-tabs and offer selection path.
    auto main=call(boardFn,"c68424........00c5f97eea4809c2|e8........84c074..488bbc24........0fb603c687........00884704c687........00");
    auto sub=call(boardFn,"10c4e1f97ee2|e8........84c074..488bbc24........0fb68424........3887........74..8887........488b87........c6000048c787");
    auto choose=im.find(boardFn,"488b8424........4889ea488d88|........e8........e8........488b15........488b123982");
    U mode=im.find(boardFn,"488b8424........|c680........01c680........0031c9e8");
    if(tab.to && sub.to==tab.to && main.to==tab.to && mode==tab.at+17 && choose &&
       im.stringRef(boardFn,"##shoptab") && im.stringRef(boardFn,"MACHINES") && im.stringRef(boardFn,"ATTACHMENTS")){
        auto shop=im.u32(mode+2),other=im.u32(mode+9),category=im.u32(sub.at+27),selection=im.u32(choose);
        if(shop>=8 && shop<512 && im.u32(main.at+22)==shop && im.u32(main.at+32)==other &&
           category==shop+1 && im.u32(sub.at+35)==category && im.u32(sub.at+42)==selection &&
           selection>category && selection+32<=other && other<1024 && im.u32(sub.at+52)==selection+8){
            rental.shop=shop;rental.category=category;rental.other=other;rental.selection=selection;
        }
    }
    auto ticket=call(boardFn,"c4e379218424........10c5f8138424........|e8........c5fa108424........c7442430........488db424");
    auto rail=call(boardFn,"c461fa2cc841c1e1184109c1c5f877|e8........488d9c24........488dac24........");
    auto foot=call(boardFn,"ba05000000c4e30121ac24........10c5fa11742420c4c1f97ee8|e8........e9");
    if(ticket.to && rail.to && rail.to==rental.fill.to && foot.to && foot.to==rental.caption.to &&
       im.find(boardFn,"c5f8138424........e8........41b9000000284989f04c89ea")){
        rental.ticket=ticket;rental.rail=rail;rental.footer=foot;
        // The ticket is painted in two passes. Get the folded edge's
        // fraction from the board's width calculation for popup placement.
        auto fraction=im.find(boardFn,"c5ca5935|........4989c048898424........c5fa5cc6c4e379218424........10c5f8138424........e8");
        if(fraction && fraction+39==ticket.at){
            auto ref=int64_t(fraction)+4+im.read<int32_t>(fraction);
            if(ref>0 && ref<im.size && im.rodata.contains(U(ref),4)){
                auto edge=im.read<float>(U(ref));
                if(edge>0 && edge<.5f)rental.ticketFraction=1.f-edge;
            }
        }
    }
    if(!rental.ticketFraction)rental.deliverySettings={};
    // Match the stock hauler's two labels and the popup's selection write.
    // Read BOTH virtual method slots from the ordinary order, and verify
    // them against the native fitting request for the very same flag.
    auto gateRow=im.stringRef(boardFn,"tailgate");
    auto hauler=im.stringRef(boardFn,"hauler");
    auto optionGate=im.stringRef(popup,"tailgate");
    auto checkGate=im.find(order,"ff90|........84c04c8b5c24..4c8b9424........0f84........488b5424..488b024889d1ff90........388424........");
    auto arg=toggle.at?im.find({toggle.at+5,order.end},"e9........440fb68424|........4963d64c89d14c8d7c24..e8........e9"):0;
    Call request{arg?arg+15:0,arg?im.target(arg+15):0};
    auto fit=im.function(request.to);
    auto gateList=im.find(fit,"488b81|........4989d1488b91........4889cb4589c34829d048c1f8034939c1");
    auto supports=im.find(fit,"498b12488d0d........488b82|........4839c8");
    auto fitted=im.find(fit,"498b12488b92|........488d05........4839c2");
    if(rental.deliverySettings.to && hauler && gateRow && optionGate &&
       im.at(boardFn,hauler,"488d15........488d8c24........4889c3e8........84c00f85") &&
       hauler+31+im.u32(hauler+27)==gateRow &&
       im.stringRef({gateRow,gateRow+96},"Tailgate") && im.stringRef({gateRow,gateRow+96},"No tailgate") &&
       im.find({gateRow,gateRow+192},"0fb676..4c8b8424........89f04088b424........83f001440fb6f8") &&
       im.at(popup,optionGate,"488d15........488d8c24........e8........488d8c24........89c6e8........488b8424........4084f60f85") &&
       im.at(popup,optionGate+52+im.u32(optionGate+48),"8b5424..488b401085d20f944022e9") &&
       arg && checkGate && request.verified(im) && im.u32(arg)==im.u32(checkGate+45) &&
       gateList && im.u32(gateList)==machines+8 && im.u32(gateList+10)==machines &&
       supports && fitted && im.u32(supports)==im.u32(checkGate) && im.u32(fitted)==im.u32(checkGate+38) &&
       im.u32(supports)>0 && !(im.u32(supports)%8) && im.u32(fitted)==im.u32(supports)+8 &&
       im.u32(fitted)<2048 && im.stringRef(fit,"another player has that machine")){
        rental.gateSupported=im.u32(supports);rental.gateState=im.u32(fitted);
        rental.requestGate=request.to;rental.methods=im.text;
    }
    auto build=call(im.function(deliver),"4889f24c89f1|e8........89c785c00f88........80bc24........00");
    auto spawn=call(im.function(build.to),"c5f91003c5f9164310c5f95ac0c5f8134424..|e8........4c8b4c24..488b5c24..4939d9");
    auto instance=call(im.function(spawn.to),"488d8424........4c8d46084889da4889c148898424........|e8........e9");
    if(instance.to && im.find(im.function(instance.to),"48b864656c6976657265c68424........0048898424........b8645f0000"))
        rental.name=instance;
    auto owner=call(im.function(deliver),"4189d84c89fa4c89f1|e8........4883bc24........000f84");
    auto store=im.find(im.function(owner.to),"488b104c8b9b|........4883c008458804134c8b9b........4d8914d34939c1");
    if(store && im.u32(store)==spawnOwner && im.u32(store+15)==spawnSteam)rental.assign=owner.to;
    auto checkFn=im.function(check.to);
    auto same=call(checkFn,"488b4c24..8b5424..48894424..|e8........4c8b5c24..4c8b4424..84c04c8b5424..75");
    if(im.stringRef(checkFn,"every one is on the site already") &&
       im.stringRef(checkFn,"yours is on the site already"))rental.duplicate=same;
    // The two personal board passes can show a live machine even without
    // a native unlock. Leave the third (SHOP offer) pass intact.
    auto rowA=call(boardFn,"488d8c24........48899c24........48898424........|e8........89c384c00f84........807f1803");
    auto rowB=call(boardFn,"488d8c24........48899c24........48898424........|e8........89c384c074..807f1803");
    if(rowA.to && rowA.to==rowB.to && rowA.at<list[0].at && list[0].at<rowB.at && rowB.at<list[1].at){
        rental.catalogRows[0]=rowA;rental.catalogRows[1]=rowB;
    }
    // These searches all test the same (world, candidate index) predicate
    // before considering ownership or proximity. Skip a leased instance
    // *inside* the search, so a later personal copy can still win.
    auto duplicateFn=im.function(rental.duplicate.to);
    auto existing=call(duplicateFn,"8b9424........4989f84889f1|e8........85c079..4c8b8e");
    auto personal=call(im.function(personalIndex),"4889da4889f1c5f877|e8........c5fe6f1d........84c00f84........488bae");
    auto other=call(im.function(siteIndex),"4889da4c89e9c5f877|e8........c5fe6f1d........84c074..498b85");
    auto active=call(im.function(existing.to),"4889da4889e9c5f877|e8........c5fe6f1d........84c00f85........488bb5");
    auto limit=call(duplicateFn,"4889da4889f1c5f877|e8........c5fe6f1d........84c00f85........488bbe");
    auto head=im.find(im.function(personal.to),"5756534883ec..488b81|........4c8b81........4929c049c1f8034989c94989d24c39c2");
    if(head && im.u32(head)==machines && im.u32(head+7)==machines+8 &&
       personal.to==other.to && personal.to==active.to && personal.to==limit.to &&
       im.u32(personal.at+24)==machines && im.u32(other.at+20)==spawnState &&
       im.u32(active.at+24)==machines && im.u32(limit.at+24)==machines){
        rental.candidates[0]=personal;rental.candidates[1]=other;
        rental.candidates[2]=active;rental.candidates[3]=limit;
    }
    auto step=call(im.text,"4889fa4889d9884424..|e8........4889fa4889d9e8........440fb64c24..4489c8");
    if(step.to && im.target(step.at+11)==fleet.sendBack &&
       im.stringRef(im.function(step.to),"stand off: this player climbs out of %s, which leaves the world, at tick %d")){
        rental.stand=step.to;
        // Read the same group membership as the native stand-off operation.
        auto body=im.function(step.to);
        for(U a=body.begin;a+5<body.end && a<body.begin+160;++a){
            if(im.u8(a)!=0xe8)continue;
            U fn=im.target(a);
            auto root=im.find(im.function(fn),"488b87|........48895610488956084885c00f84........4c8d8f........");
            auto tree=im.find(im.function(fn),"488b48|..488b50..483958..73..4889d04885c075..4d39c174..493b58..72..498b58..498b68..4839dd");
            if(root && tree && im.u32(root)==im.u32(root+24)+8){
                U left=im.u8(tree),right=im.u8(tree+4),key=im.u8(tree+8),children=im.u8(tree+33);
                if(left && left%8==0 && right==left+8 && key==right+8 && im.u8(tree+27)==key &&
                   children>key && children%8==0 && children+8==im.u8(tree+37)){
                    rental.groups=im.u32(root);rental.left=left;rental.right=right;
                    rental.groupKey=key;rental.members=children;
                }
            }
        }
    }
    // The normal send-back operation releases a mounted tool when its
    // carrier is outside the return group. Verify both reads of that pointer.
    auto removal=im.function(fleet.sendBack);
    U parent=im.find(removal,"4c8b82|........4d85c00f84........4c8b8c24........488b8424........4939c10f84");
    auto release=call(removal,"4889d9c5f877|e8........c5fe6f1d........c5fe6f25........e9");
    if(parent && carrier && im.u32(parent)==carrier && release.to && release.at>parent &&
       im.at(im.text,release.to,"5756534883ec..488b9a........4889d74889da4889cee8") &&
       im.u32(release.to+10)==carrier && parent+38+im.u32(parent+34)==release.at-6)
        rental.detaches=true;
    U tick=im.find(im.function(deliver),"458bbe|........c5fb114424..c5fb116c24..e8........488b5008");
    U seconds=im.find(im.text,"c4c17a2a80|........c5fa5e05........c5fa114424204c8b4e18e8");
    if(tick && seconds && im.u32(tick)==im.u32(seconds)){
        U value=seconds+12+im.u32(seconds+8);
        if(value<im.size-4 && im.read<float>(value)==60.f)rental.clock=im.u32(tick);
    }
    auto colour=call(im.text,"c5f877|e8........4c89f24889f14989c4e8........498947304c8b86........488b86........");
    if(colour.to && im.target(colour.at+14)==fleet.model &&
       im.u32(im.find(im.function(colour.to),"488b96|........488b86........4829d04939c573..42803c2a02"))==spawnState)
        rental.paint=colour;
    // The render loop stores a (palette, item) pair on the current body.
    // Cross-check both stores with the copies in the two bucket passes.
    // The material reader skips the named-area lookup on unlabelled
    // geometry. Validate that branch and the three default RGB slots.
    auto draw=im.function(rental.paint.at);
    auto pair=im.find(draw,"498947..4c8b86........488b86........488b8c24........4d8967|..4929c0");
    auto primitive=im.entry("56534883ec..4889d0418b50..4889cb4c89c685d278..48c1e2054d89c8480390........e8");
    auto surface=im.function(primitive);
    auto area=call(surface,"48c1e2054d89c8480390........|e8........4885c074..4883c4..5b5ec3");
    auto defaults=im.find(surface,"0fb656..488d83|........84d274..488d83........80fa0174..4881c3........");
    auto lookup=im.function(area.to);
    if(pair && pair==rental.paint.at+48 && im.u8(pair)+sizeof(uint64_t)==im.u8(rental.paint.at+22) &&
       im.u32(rental.paint.at+26)==machines+8 && im.u32(rental.paint.at+33)==machines &&
       primitive && area.to && defaults && im.u32(defaults+11)==im.u32(defaults)+12 &&
       im.u32(defaults+23)==im.u32(defaults)+24 &&
       im.find(lookup,"498b004889cf4889d64885c00f84........498b50084885d20f84........4c8b6010") &&
       im.find(lookup,"4c8b6b504d85ed0f84........4c8d6348488b2e4c8b7608") &&
       im.find(lookup,"85c078..488d4340eb")){
        rental.toolArea=area;
        auto material=[&](Pattern pattern){
            Call q=call(im.text,pattern);
            return q.to==primitive?q:Call{};
        };
        auto main=material("c4c17a6f4424..c5fa7f4424..488b8c24........4c8d4c24..4889ea4c894424..|e8........4c8b4424..c5fc10");
        auto secondary=material("c4c17a6f4424..c5fa7f4424..488b8c24........4889fa4c8d4c24..4d89f8|e8........c5f857c0c5fc10");
        if(main.to && im.stringRef(im.function(main.at),"bucket") &&
           im.u8(main.at-28)==im.u8(pair) && im.u8(main.at-22)==im.u8(main.at-9)){
            rental.toolSurfaces[0]=main;
            if(secondary.to && im.u8(secondary.at-26)==im.u8(pair) &&
               im.u8(secondary.at-20)==im.u8(secondary.at-4))rental.toolSurfaces[1]=secondary;
        }
        // Data-driven models can use the same material reader without
        // passing through the stock digging/planing bucket functions.
        auto single=material("c5f877ff50..488b4e..488b164989f84c8d49..4889c1|e8........488b56..448b074989c1");
        auto first=material("c5f877ff50..488b8c24........488b9424........4d89e04c8d49..4889c1|e8........498b97........4989c1");
        auto second=material("c5f877ff50..4c8b4c24..488b9424........4989f04889c1|e8........498b97........4989c1");
        if(single.to && im.u8(single.at-4)==im.u8(pair))rental.toolSurfaces[2]=single;
        if(first.to && second.to && im.u8(first.at-4)==im.u8(pair) &&
           im.function(first.at).begin==im.function(second.at).begin){
            rental.toolSurfaces[3]=first;rental.toolSurfaces[4]=second;
        }
    }
    auto panel=im.referencing("PAINT JOB");
    auto areas=call(panel,"488d8c24........|e8........4889c648898424........488b400831c9482b064c8d8424........48c1f80469c0b76ddbb6");
    if(areas.to && im.stringRef(panel,"##area") && im.stringRef(im.function(areas.to),"ui/paint/"))rental.areas=areas.to;
}
