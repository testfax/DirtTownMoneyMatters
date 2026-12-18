// Part of Layout. The final view feeds the world's shader uniforms after
// camera mods have applied their pose and projection. Never hook the
// tracker itself or depend on the tracker, renderer or AutoDump load address.
Call finalView{};
static Call findFinalView(const Image& im){
    // The renderer reloads the camera into R8, passes a local matrix in
    // R9 and copies the time argument to the fifth Win64 argument slot.
    // Neither its stack frame size nor the level of zoom is a signature.
    constexpr Pattern arguments("4c8b8424........4889..4889..c5fa10..24........4c8d8c24........c5fa11..2420|e8........");
    U site=im.find(im.text,arguments);
    auto caller=im.function(site);
    if(!site || !caller.contains(site-arguments.mark,arguments.n))return {};
    U start=site-arguments.mark;
    auto a=im.u8(start+10),b=im.u8(start+13);
    if((a&0xc0)!=0xc0 || (b&0xc0)!=0xc0 || (a>>3)==(b>>3) ||
       !(((a&7)==2 && (b&7)==1) || ((a&7)==1 && (b&7)==2)))return {};
    U eye=im.u32(start+4),time=im.u32(start+19),matrix=im.u32(start+27);
    auto xmm=im.u8(start+17);
    if(!eye || eye>0x10000 || (eye&7) || time!=eye+8 || matrix<40 ||
       matrix+uint64_t(64)>eye || (matrix&3) || (xmm&0xc7)!=0x84 ||
       im.u8(start+34)!=xmm-0x40)return {};
    // Verify both producers independently in this same x64 function.
    // Account for an earlier hook on the projection builder by checking
    // its input/output arguments, never the address it calls.
    bool saved=false,built=false;
    for(U p=caller.begin;p+16<=start;++p){
        if(im.u8(p)==0x4c && im.u32(p)==0x248c894c && im.u32(p+4)==eye)saved=true;
        if(saved && im.u8(p)==0x48 && im.u32(p)==0x248c8d48 && im.u32(p+4)==matrix &&
           im.u32(p+8)==0x24948b48 && im.u32(p+12)==eye){built=true;break;}
    }
    if(!built)return {};
    // Independently recover the original callee from the two halves
    // of the matrix copied from R9 into the RDX uniform block. Don't use
    // a fixed distance from the prologue or the current branch target.
    U load=im.find(im.text,"c5fe6f4520c5fe6f4d00");
    auto body=im.function(load);
    if(!body || body.begin==caller.begin || !body.contains(load,10))return {};
    U inputs=im.find({body.begin,load},"4889cb4889d64c89cd4c89c7");
    U stores=im.find({load,body.end},"4889fac5f8106d00c5fe7f4620c5f8104520c5fe7f0e");
    if(!inputs || !stores || load-inputs>256 || stores-load>256)return {};
    auto destination=int64_t(site)+5+im.read<int32_t>(site+1);
    Call view{site,body.begin,destination<0 || destination>=im.size};
    return view.verified(im)?view:Call{};
}
