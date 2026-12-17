#pragma once
#include "ui.hpp"
#include <filesystem>
#include <string_view>

// Search only bounded, conventional image locations. Files are opened by the
// game, never by an external image decoder or another plugin.
namespace money::art {
inline bool safeKey(std::string_view key){
    if(key.empty() || key.size()>=128 || key.find("..")!=key.npos)return false;
    for(unsigned char c:key)if(c<32 || c==127 || strchr("/\\:*?\"<>|",c))return false;
    return true;
}
inline Path fromUtf8(std::string_view value){return Path(std::u8string(value.begin(),value.end()));}
inline string utf8(const Path& path){
    auto u=path.generic_u8string();
    return string(reinterpret_cast<const char*>(u.data()),u.size());
}
inline vector<string> files(const Item& item,const Path& native,const Path& game){
    namespace fs=std::filesystem;
    vector<string> result;
    const auto& id=item.key;
    if(!safeKey(id))return result;
    auto name=fromUtf8(id);
    auto check=[&](const Path& dir,const Path& stem){
        for(auto ext:{".jpg",".jpeg",".png"}){
            Path file=dir/stem;file+=ext;
            std::error_code ec;
            if(file==native || !fs::is_regular_file(file,ec))continue;
            auto n=fs::file_size(file,ec);
            if(!ec && n && n<=16*1024*1024){
                auto p=utf8(file);
                if(p.size()<4050 && std::find(result.begin(),result.end(),p)==result.end())result.push_back(std::move(p));
            }
        }
    };
    auto pack=[&](const Path& dir,bool generic){
        for(auto folder:{"","ui/machines","machines","ui","images","preview","previews","thumbnails","icons"})
            check(dir/folder,name);
        // Packs can register a different ID from the TOML and image stem.
        // Only accept an alias from this item's own pack manifest.
        if(item.modded){
            auto file=valuation::definition({id,item.group,dir,{}});
            if(!file.empty() && file.stem()!=name && safeKey(utf8(file.stem())))
                check(dir,file.stem());
        }
        if(generic)for(auto n:{"preview","thumbnail","cover","icon"})check(dir,n);
    };
    if(!native.empty() && native.has_parent_path()){
        auto dir=native.parent_path();
        pack(dir,true);
        if(dir.filename()=="machines" && dir.parent_path().filename()=="ui")
            pack(dir.parent_path().parent_path(),true);
    }
    if(!game.empty()){
        if(item.modded){
            auto folder=game/"mods"/name;
            pack(folder/"official",true);
            pack(folder,true);
            if(native.has_parent_path() && native.parent_path().filename()!=name){
                auto alt=native.parent_path().filename();
                if(safeKey(utf8(alt)) && alt!="machines"){
                    pack(game/"mods"/alt/"official",true);
                    pack(game/"mods"/alt,true);
                }
            }
        }else check(game/"data"/"ui"/"machines",name);
    }
    return result;
}
// A missing image in Dirt Town is a solid #d6d0c4 rectangle. An actual
// textured quad can be batched into an existing command. Test the emitted
// vertices instead of comparing command counts. Preserve unfamiliar fills.
inline bool drawn(ImDrawList* list,int start){
    for(int i=start;i<list->VtxBuffer.Size;i++){
        ImU32 color=list->VtxBuffer[i].col;
        if((color&IM_COL32_A_MASK) && (color&0xffffffu)!=0xc4d0d6u)return true;
    }
    return false;
}
struct Texture {uint64_t id;int width,height;};
inline bool paint(ImDrawList* list,Texture image,ImVec2 a,ImVec2 b,float radius,int flags){
    if(!image.id || image.width<=0 || image.height<=0 || a.x>=b.x || a.y>=b.y)return false;
    float ratio=(b.x-a.x)*image.height/((b.y-a.y)*image.width);
    const float x=ratio<1?(1-ratio)*.5f:0, y=ratio>1?(1-1/ratio)*.5f:0;
    list->AddImageRounded(ImTextureRef(image.id),a,b,{x,y},{1-x,1-y},IM_COL32_WHITE,radius,flags);
    return true;
}
struct State { bool tried=false;string path;int report=0; };
}
