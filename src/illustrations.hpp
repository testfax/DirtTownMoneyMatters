#pragma once
#include "session.hpp"
#include "imgui.h"

// Drawn in the same pass as the station card, only when there is no picture.
// These are original equipment illustrations. No game asset is embedded.
namespace money::ui {
inline void noPicture(const Item& item,ImDrawList* d,ImVec2 a,ImVec2 b){
    using C=ImU32;
    using P=ImVec2;
    float u=std::min((b.x-a.x)/160,(b.y-a.y)/84);
    if(u<=0)return;
    float ox=(a.x+b.x)/2-80*u,oy=(a.y+b.y)/2-42*u;
    auto p=[&](float x,float y){return P{ox+x*u,oy+y*u};};
    auto block=[&](float x,float y,float w,float h,C col,float r=0){d->AddRectFilled(p(x,y),p(x+w,y+h),col,r*u);};
    auto bar=[&](float x,float y,float x2,float y2,C col,float width=1){d->AddLine(p(x,y),p(x2,y2),col,width*u);};
    auto disk=[&](float x,float y,float r,C col){d->AddCircleFilled(p(x,y),r*u,col,16);};
    auto quad=[&](int x,int y,int v,int w,int i,int j,int k,int l,C c){d->AddQuadFilled(p(x,y),p(v,w),p(i,j),p(k,l),c);};
    constexpr C black=IM_COL32(31,39,47,255),steel=IM_COL32(67,78,82,255),rim=IM_COL32(151,160,151,255),
        glass=IM_COL32(92,147,167,255),sun=IM_COL32(255,206,82,255),ochre=IM_COL32(239,161,36,255),
        shade=IM_COL32(179,95,27,255),rust=IM_COL32(194,106,60,255),white=IM_COL32(251,246,222,255);
    const auto& id=item.key;
    auto has=[&](const char* name){return id.find(name)!=string::npos;};
    C paint=has("liebherr")?white:has("cz_")?rust:has("stacker")?glass:ochre;
    d->PushClipRect(a,b,true);
    const C sky=IM_COL32(126,176,207,255),haze=IM_COL32(246,233,201,255);
    d->AddRectFilledMultiColor(a,b,sky,sky,haze,haze);
    quad(-10,17,27,15,51,18,16,19,IM_COL32(241,242,228,180));
    quad(96,28,158,24,171,25,120,29,IM_COL32(241,242,228,180));
    for(int j=0;j<2;j++){
        for(int i=-2;i<7;i++){
            float x=i*38-9*j;
            float h=43+j*10+((i+3)*13%17);
            d->AddTriangleFilled(p(x-37,65),p(x,h),p(x+44,65),j?IM_COL32(158,146,121,255):IM_COL32(171,183,171,255));
        }
    }
    d->AddRectFilled({a.x,p(0,62).y},b,IM_COL32(196,135,91,255));
    block(-35,62,222,2,IM_COL32(226,168,115,255));
    quad(9,72,65,66,152,71,108,75,IM_COL32(104,71,54,210));
    auto wheel=[&](int x,int r){
        int y=72-r;
        disk(x,y,r,black);disk(x,y,r*.73f,steel);disk(x,y,r*.53f,ochre);
        disk(x,y,r*.35f,shade);disk(x,y,r*.18f,sun);
    };
    auto tracks=[&](int l,int r){
        block(l,56,r-l,16,black,8);block(l+3,59,r-l-6,10,steel,5);
        for(int i=l+8;i<=r-8;i+=10){disk(i,64,4,black);disk(i,64,2,rim);}
        bar(l+7,58,r-7,58,rim);
    };
    auto cab=[&](int x,int y){
        block(x,y,22,22,black,2);block(x+2,y+2,12,13,glass);
        block(x+16,y+2,4,13,steel);bar(x+3,y+11,x+9,y+3,IM_COL32(166,204,212,255),2);
        block(x+2,y+16,18,4,paint);block(x-2,y-2,26,3,paint);
        block(x+16,y-6,3,4,rust);
    };
    auto motor=[&](int x,int y){
        block(x,y,31,16,paint,2);block(x,y,31,2,sun);block(x+14,y+4,14,10,steel);
        for(int i=0;i<4;i++)block(x+15,y+5+i*2,12,1,black);
        block(x+6,y-9,3,9,black);
    };
    auto blade=[&](){
        quad(13,39,24,41,31,67,10,70,black);
        quad(13,39,21,42,22,64,10,68,paint);
        quad(21,42,24,41,31,66,22,64,shade);
        bar(10,69,32,67,steel,3);
    };
    if(has("pipe")){
        for(auto z:{p(49,56),p(84,56),p(67,27)}){
            auto x=(z.x-ox)/u,y=(z.y-oy)/u;
            block(x,y-16,39,32,rim);disk(x+36,y,16,rim);disk(x,y,16,white);
            disk(x,y,12,steel);disk(x+2,y-1,9,black);bar(x+3,y-14,x+39,y-14,white,2);
        }
    }else if(item.group==Category::Attachments && has("fork")){
        block(91,18,9,46,black);block(35,61,64,4,black);
        block(106,14,8,42,steel);block(48,53,65,4,steel);block(90,20,25,8,paint);
    }else if(item.group==Category::Attachments && (has("breaker")||has("jib")||has("tiltrotator"))){
        bar(36,67,92,35,black,7);bar(61,53,111,23,steel,22);bar(59,52,103,25,paint,15);
        disk(106,23,10,black);disk(106,23,5,rim);
    }else if(item.group==Category::Attachments && !has("bucket") && (has("plow")||has("flipper"))){
        quad(41,28,112,18,123,57,34,69,shade);quad(41,28,112,18,109,49,42,59,paint);
        bar(34,69,123,57,steel,5);bar(41,28,112,18,sun,3);
    }else if(item.group==Category::Attachments || has("bucket")){
        quad(44,28,90,20,119,62,52,68,shade);quad(46,31,84,27,111,59,56,64,steel);
        quad(44,28,58,36,77,66,48,68,paint);bar(47,68,120,62,black,4);
        disk(65,23,9,black);disk(65,23,4,rim);disk(82,20,8,steel);disk(82,20,3,white);
        for(int i=0;i<5;i++)bar(54+i*14,68-i,62+i*14,72-i,steel,4);
    }else if(has("bagger")||has("miner")||has("stacker")||has("feeder")||has("crusher")||has("screener")){
        tracks(49,107);block(60,42,39,15,paint);cab(72,21);
        bar(32,20,132,54,black,10);bar(32,20,132,54,paint,6);
        bar(38,19,82,11,steel);bar(82,11,123,49,steel);bar(82,11,82,25,black,3);
        for(int i=0;i<10;i++)disk(36+10*i,21+3.4f*i,2,steel);
        if(has("bagger")||has("miner")){
            disk(31,24,20,steel);disk(31,24,15,rust);disk(31,24,11,black);disk(31,24,6,rim);
            for(int i=0;i<12;i++)disk(31+19*std::cos(i*.5236f),24+19*std::sin(i*.5236f),3,black);
        }else quad(96,27,144,27,133,49,110,44,paint);
    }else if(has("excavat")||has("r9350")||has("dragline")||has("zx870")){
        tracks(58,135);block(70,50,54,7,steel);block(65,43,76,10,paint,3);cab(78,24);motor(103,32);
        if(has("dragline")){
            bar(31,11,74,48,black,7);bar(31,11,74,48,sun,3);bar(31,12,31,56,black);
            bar(31,11,101,22,steel);bar(101,22,135,33,steel);
        }else{
            bar(77,47,48,11,black,11);bar(77,46,48,11,paint,8);bar(49,11,24,18,paint,8);
            bar(24,17,31,56,black,8);bar(24,17,31,56,paint,5);
            bar(70,48,44,17,steel,2);bar(24,15,45,9,black,2);disk(25,17,3,steel);
        }
        quad(20,53,34,52,44,68,22,65,black);bar(25,53,27,62,paint,3);
    }else if(has("dozer")||has("d11")){
        tracks(36,131);block(44,40,78,18,paint,3);motor(49,28);cab(84,20);
        bar(69,60,23,53,steel,6);bar(58,43,20,47,paint,5);blade();
        bar(118,43,140,53,paint,6);bar(140,53,134,69,black,4);
    }else if(has("roller")||has("compactor")){
        motor(97,36);cab(72,23);block(43,45,73,10,paint);wheel(109,16);
        disk(45,54,18,steel);disk(45,54,14,rim);disk(45,54,11,shade);disk(45,54,5,paint);
        bar(44,53,80,46,paint,7);
    }else if(has("paver")){
        tracks(54,116);block(46,42,73,15,paint);motor(61,34);block(88,27,17,16,steel);
        bar(82,19,82,46,black,2);bar(106,19,106,46,black,2);block(75,16,41,4,paint);
        quad(12,35,59,40,54,64,26,61,paint);quad(12,35,38,40,40,63,26,61,shade);
        block(115,53,22,9,steel);block(119,62,26,8,black);
    }else if(has("loader")||has("cat995")){
        block(46,42,83,14,paint);cab(78,21);motor(102,31);
        bar(78,45,32,59,steel,10);bar(78,45,32,59,paint,6);
        wheel(60,16);wheel(112,16);quad(10,68,28,40,38,47,40,68,black);bar(25,54,32,48,steel,3);
    }else if(has("scraper")){
        cab(24,22);block(13,41,45,14,paint);bar(50,38,72,58,steel,8);
        quad(56,40,122,36,111,65,72,65,paint);block(115,44,19,12,shade);
        bar(53,37,128,33,black,3);wheel(36,15);wheel(126,13);
    }else if(item.group==Category::Trailers || has("matdisp")){
        block(28,49,106,9,steel);bar(12,55,36,54,black,4);
        if(!has("flatrack")){block(32,22,97,27,paint,2);for(int x=34;x<130;x+=15)block(x,24,3,23,shade);}
        wheel(57,11);wheel(95,11);wheel(117,11);
    }else{
        block(25,44,105,12,steel);cab(34,24);block(18,37,20,15,paint);
        quad(49,18,139,18,123,46,64,46,paint);bar(49,18,139,18,shade,4);
        for(int i=0;i<5;i++)bar(64+14*i,24,71+14*i,43,shade,2);
        wheel(39,13);wheel(89,13);wheel(118,13);
    }
    d->PopClipRect();
}
}
