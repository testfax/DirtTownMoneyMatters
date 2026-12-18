#pragma once
#include "economy.hpp"
#include <array>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <cctype>

namespace money::valuation {
namespace fs=std::filesystem;
using File=fs::path;
using SV=std::string_view;
struct Physical {
    double kg=0,length=0,width=0,height=0;
    bool massRead=false,sizeRead=false;
};
struct Input {string id; Category group; File root,machines; bool modded=false;};
struct Quote {Physical spec;Cash price;};
using Quotes=std::map<string,Quote>;
using Inputs=vector<Input>;

// Estimates are gameplay tuning values for machines with no readable specs.
// A supplied weight and dimensions override their respective estimates.
inline Physical estimate(SV id){
    auto has=[&](SV part){return id.find(part)!=id.npos;};
    if(has("crusher")||has("screener"))return {31000,13,3,3.6};
    if(has("matdisp")||has("feeder"))return {18000,10,3,3.5};
    if(has("dirtbike"))return {130,2.1,.85,1.3};
    if(has("snowmobile"))return {300,3.2,1.2,1.2};
    if(has("bagger")||has("dragline")||has("strip_miner"))return {350000,42,15,26};
    if(has("r9350")||has("cat995"))return {230000,18,7.5,7.8};
    if(has("d11")||has("zx870"))return {90000,11,5,4.6};
    if(has("scraper"))return {48000,15,3.9,4.2};
    if(has("stacker"))return has("long")?Physical{42000,34,3,6}:Physical{24000,21,3,5};
    if(has("paver"))return {18500,7.1,3.3,3.5};
    if(has("dozer"))return {26000,6.7,3.8,3.4};
    if(has("hauler"))return {35000,11,3.8,3.9};
    if(has("truck")||has("hooklift"))return {14500,8.6,2.6,3.6};
    if(has("bandvagn"))return {5200,6.8,1.9,2.4};
    if(has("compactor")||has("roller"))return {12000,5.9,2.4,3.1};
    if(has("excavator"))return {27500,9.7,3.1,3.3};
    if(has("large_loader"))return {32000,9.6,3.4,3.8};
    if(has("loader"))return {16000,7.5,2.75,3.3};
    return {10000,6.2,2.6,2.9};
}
inline Cash calculate(const Physical& p,Category kind,Cash limit=maxPrice){
    if(kind!=Category::Vehicles)return 0;
    // The two scales are independent. Both must reach the million-dollar
    // band before the premium for exceptional equipment applies.
    struct Band {double volume, kg, thousands;};
    constexpr Band bands[]={
        {  40,   5000,   90},
        { 120,  20000,  150},
        { 300,  45000,  270},
        { 700, 100000,  650},
        { 900, 135000,  800},
        {1000, 180000, 1000},
        {1500, 250000, 1100},
        {3500, 350000, maxPrice/100000}
    };
    static_assert(bands[std::size(bands)-2].thousands<bands[std::size(bands)-1].thousands,
                  "Keep the top price bands increasing when the shop cap changes");
    auto scale=[&](double x,double Band::* dimension){
        if(!std::isfinite(x) || x<=bands[0].*dimension)return bands[0].thousands;
        for(size_t i=1;i<std::size(bands);++i){
            const auto& a=bands[i-1];const auto& b=bands[i];
            if(x<=b.*dimension){
                double fraction=(x-a.*dimension)/(b.*dimension-a.*dimension);
                return a.thousands+fraction*(b.thousands-a.thousands);
            }
        }
        return bands[std::size(bands)-1].thousands;
    };
    const double size=scale(p.length*p.width*p.height,&Band::volume);
    const double mass=scale(p.kg,&Band::kg);
    // A long boom or a dense, compact body cannot push a price into the
    // millions on its own. Do not let rounding cross that boundary either.
    double price=std::sqrt(std::min(size,1000.)*std::min(mass,1000.));
    if(size>=1000. && mass>=1000.)price+=std::sqrt((size-1000.)*(mass-1000.));
    else price=std::min(price,999.);
    // Keep the original size/mass curve and its $90k entry price. Stretch
    // the range above that point to the host limit before rounding once.
    constexpr Cash floorPrice=9000000;
    if(limit<=floorPrice || price>=bands[std::size(bands)-1].thousands)return limit;
    double fraction=(price*100000.-floorPrice)/double(maxPrice-floorPrice);
    double scaled=floorPrice+fraction*double(limit-floorPrice);
    return std::clamp<Cash>(std::llround(scaled/100000.)*100000,floorPrice,limit);
}
inline string trim(SV s){
    auto i=s.find_first_not_of(" \t\r\n");
    return i==s.npos?string{}:string(s.substr(i,s.find_last_not_of(" \t\r\n")-i+1));
}
inline string unquote(const string& s){
    if(s.size()>1 && (s[0]=='"' || s[0]==39) && s.back()==s[0])return s.substr(1,s.size()-2);
    return {};
}
// A small read-only scanner for the numeric and file fields used by the
// game. It does not run mod scripts or follow arbitrary manifest paths.
inline bool validName(SV s){
    return !s.empty() && s.size()<192 && s.find("..")==s.npos && s.find_first_of("/\\:\r\n")==s.npos &&
           s.find(char(0))==s.npos;
}
inline File namePath(SV s){return File(std::u8string(s.begin(),s.end()));}
template<class F>inline void scan(const File& path,F fn){
    std::error_code ec;
    if(!fs::is_regular_file(path,ec)||fs::file_size(path,ec)>2048*1024||ec)return;
    std::ifstream in(path);
    string line,section;
    while(std::getline(in,line)){
        auto pos=line.find('#');if(pos!=string::npos)line.erase(pos);
        line=trim(line);
        if(line.empty())continue;
        if(line.front()=='[' && line.back()==']'){
            section=line;fn(section,string{},string{});continue;
        }
        pos=line.find('=');
        if(pos!=string::npos)fn(section,trim(SV(line).substr(0,pos)),trim(SV(line).substr(pos+1)));
    }
}
inline File definition(const Input& input){
    if(!validName(input.id))return {};
    const auto& root=input.root;
    string id,file,match;
    auto finish=[&](){if(id==input.id && validName(file))match=file;id.clear();file.clear();};
    if(!root.empty()){
        scan(root/"mod.toml",[&](const string& section,const string& key,const string& value){
            if(key.empty()){finish();return;}
            if(section!="[[item]]")return;
            if(key=="id")id=unquote(value);
            if(key=="file")file=unquote(value);
        });
        finish();
        if(!match.empty() && namePath(match).extension()==".toml")return root/namePath(match);
        auto candidate=root/namePath(input.id+".toml");
        std::error_code ec;
        if(fs::is_regular_file(candidate,ec))return candidate;
    }
    if(input.machines.empty())return {};
    string base=input.id=="loader"?"medium_loader":input.id;
    auto candidate=input.machines/namePath(base+".toml");
    return candidate;
}
inline double val(string s){
    s.erase(std::remove(s.begin(),s.end(),'_'),s.end());
    double n=0;
    auto end=s.data()+s.size();
    auto r=std::from_chars(s.data(),end,n);
    return r.ec==std::errc{} && r.ptr==end && std::isfinite(n) && n>0 && n<1.e9?n:0;
}
inline bool dimensions(Physical& spec,double l,double w,double h){
    if(!(l>.01 && w>.01 && h>.01 && l<3000 && w<3000 && h<3000))return false;
    spec.length=l;spec.width=w;spec.height=h;spec.sizeRead=true;return true;
}
// DIGM v2-v4. Read only position triples in the vertex stream. Bound sizes,
// verify the index section fits, and stream vertices in fixed-size blocks.
inline bool bounds(const File& file,Physical& spec){
    std::ifstream stream(file,std::ios::binary|std::ios::ate);
    if(!stream)return false;
    auto bytes=stream.tellg();
    if(bytes<24 || bytes>512*1024*1024)return false;
    uint32_t header[6]{};
    stream.seekg(0);stream.read((char*)header,sizeof header);
    if(!stream || memcmp(header,"DIGM",4) || header[1]<2 || header[1]>4 ||
        !header[4] || header[4]>12000000)return false;
    uint64_t offset=24+uint64_t(header[2])*64+uint64_t(header[3])*20;
    if(offset+28ull*header[4]+4ull*header[5]>uint64_t(bytes))return false;
    stream.seekg(std::streamoff(offset));
    float lo[3]={1e7f,1e7f,1e7f},hi[3]={-1e7f,-1e7f,-1e7f};
    struct Point{float xyz[3];char rest[16];};
    static_assert(sizeof(Point)==28);
    Point block[1024];
    for(uint32_t left=header[4];left;){
        auto n=std::min(1024u,left);
        if(!stream.read((char*)block,sizeof(Point)*n))return false;
        for(unsigned j=0;j<n;j++)for(int i=0;i<3;i++){
            float x=block[j].xyz[i];
            if(!std::isfinite(x) || std::abs(x)>10000)return false;
            lo[i]=std::min(lo[i],x);hi[i]=std::max(hi[i],x);
        }
        left-=n;
    }
    return dimensions(spec,hi[2]-lo[2],hi[0]-lo[0],hi[1]-lo[1]);
}
inline Quote evaluate(const Input& in,Cash limit=maxPrice){
    Physical p=estimate(in.id);
    try{
        auto config=definition(in);
        if(!config.empty()){
            double body=0,total=0,parts=0,wheel=0,length=0,width=0,height=0;
            int axles=0;string mesh;
            scan(config,[&](const string& section,const string& k,const string& v){
                if(k.empty()){if(section=="[[axle]]")++axles;return;}
                if(section=="[model]" && k=="file"){mesh=unquote(v);return;}
                if(k=="mass" || k=="mass_kg" || k=="weight_kg" || k=="weight"){
                    if(section=="[[body]]")body+=val(v);
                    else if(section=="[wheels]")wheel=val(v);
                    else if(section.empty() || section=="[machine]" || section=="[vehicle]" ||
                           section=="[physics]" || section=="[body]" || section=="[attachment]")total=std::max(total,val(v));
                }
                if(k.ends_with("_mass") && k!="roll_mass" && k!="rider_mass" && k!="payload_mass")parts+=val(v);
                if(section.empty() || section=="[dimensions]" || section=="[machine]" || section=="[vehicle]" ||
                   section=="[attachment]" || section=="[model]"){
                    if(k=="length")length=val(v);
                    if(k=="width")width=val(v);
                    if(k=="height")height=val(v);
                }
            });
            double kg=body>0?body+wheel*(2*axles):total>0?total:parts;
            if(kg>0 && kg<1.e9){p.kg=kg;p.massRead=true;}
            if(!dimensions(p,length,width,height)){
                auto model=config;model.replace_extension(".mesh");
                if(validName(mesh) && namePath(mesh).extension()==".mesh")model=config.parent_path()/namePath(mesh);
                bounds(model,p);
            }
        }
    }catch(...){/* Keep any usable metadata and the category estimates. */}
    return {p,in.modded?calculate(p,in.group,limit):0};
}
}
