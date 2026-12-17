#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "modloader.h"
#include "discovery.hpp"
#include "ui.hpp"
#include "rescue.hpp"
#include "artwork.hpp"
#include <mutex>
#include <cstdarg>
#include "imgui_internal.h"
#include "clipboard.hpp"
static_assert(sizeof(MLApi)==216 && offsetof(MLApi,Session)==200);
static_assert(sizeof(ImDrawIdx)==2 && sizeof(ImDrawVert)==20 && sizeof(ImWchar)==2);
static_assert(offsetof(ImGuiContext,CurrentWindowStack)==0x15f0 && offsetof(ImGuiContext,NextWindowData)==0x2058);
#include <type_traits>
namespace money {
constexpr char mod[]="DirtTownMoneyMatters";
constexpr char menuKey[]="host controls";
static const MLApi* api;
static Layout layout;
static std::atomic<bool> running=false;
static std::recursive_mutex guard;
using Ptr=uintptr_t;
#ifdef DMM_FIXTURE
extern uintptr_t fixtureCode(U);
template<class T>T code(U rva){return reinterpret_cast<T>(fixtureCode(rva));}
#else
template<class T>T code(U rva){return reinterpret_cast<T>(api->game+rva);}
#endif
template<class T> T read(Ptr p){
    static_assert(std::is_trivially_copyable_v<T>);
    T v{};
    __try {memcpy(&v,reinterpret_cast<const void*>(p),sizeof(T));}
    __except(EXCEPTION_EXECUTE_HANDLER){return T{};}
    return v;
}
static bool copy(void* out,const void* in,size_t n){
    __try {memcpy(out,in,n);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
struct Str {const char* data;size_t len;char extra[16];};
struct Vec {Ptr start,end,cap;};
// The board reads a range of 72-byte offers. The two Str fields are read-only
// views here. The game copies the chosen key when the player presses Buy.
struct NativeOffer {Str key,description;float cost;uint32_t pad;};
static_assert(sizeof(NativeOffer)==72 && offsetof(NativeOffer,cost)==64);
using OffersFn=const Vec*(*)();
static OffersFn oldOffers;
static thread_local Vec* boardOffers=nullptr;
using Classifier=uint8_t(*)(const char*,size_t);
static Classifier oldClass[2];
using Groups=std::map<string,uint8_t,std::less<>>;
static thread_local Groups* boardGroups=nullptr;
static const Vec noOffers{};
static bool normalShop();
static uint8_t nativeCategory(const char* id,size_t len);
template<int N>static uint8_t classify(const char* id,size_t len){
    if(!running)return oldClass[N](id,len);
    if(normalShop())return nativeCategory(id,len);
    // Use the category from the exact rows handed to the board. A stale
    // selection must not be sent to the native missing-row dereference.
    if(!boardGroups || !id || !len || len>=128)return 255;
    char key[128];
    if(!copy(key,id,len))return 255;
    auto it=boardGroups->find(std::string_view(key,len));
    return it!=boardGroups->end()?it->second:255;
}
struct SpanRows {Ptr rows;size_t n;};
struct SV {size_t n;const char* p;};
struct Registry {const char* key;const char* label;Ptr unknown;uint8_t type,pad[7];};
static_assert(sizeof(Registry)==32 && sizeof(Str)==32);
static string bounded(const char* p,size_t n){
    if(!p || !n || n>4095)return {};
    string s(n,'\0');
    if(!copy(s.data(),p,n) || s.find('\0')!=string::npos)return {};
    return s;
}
static string text(const char* p,size_t limit){
    if(!p)return {};
    string s;
    for(size_t i=0;i<limit;i++){char c=read<char>(Ptr(p)+i);if(!c)return s;s.push_back(c);}
    return {};
}
static string keyOf(Ptr p){auto v=read<Str>(p);return v.len<128?bounded(v.data,v.len):string{};}
static string friendly(string s){
    for(char& c:s)if((unsigned char)c<32 || c==127)c=' ';
    if(s.size()>63){size_t n=63;while(n && (s[n]&0xc0)==0x80)--n;s.resize(n);}
    if(s=="[unknown]" || s=="(unknown)" || s.find_first_not_of(' ')==string::npos)s.clear();
    return s;
}
static string fallback(Id id){
    char b[40];snprintf(b,sizeof b,"Player %04u",unsigned(id%10000));return b;
}
struct Steam {
    using Get=void*(*)();
    using User=Id(*)(void*);
    using Me=const char*(*)(void*);
    using Persona=const char*(*)(void*,Id);
    Id id=0;void* friends=nullptr;Persona person=nullptr;Me localPersona=nullptr;string mine;
    void load(){
        *this=Steam{};
        auto h=GetModuleHandleW(L"steam_api64.dll");
        if(!h)return;
        auto u=Get(GetProcAddress(h,"SteamAPI_SteamUser_v023"));
        // Both supported games import v017. Keep v018 as a fallback if
        // a different Steam redistributable omits or cannot bind v017.
        for(const char* symbol:{"SteamAPI_SteamFriends_v017","SteamAPI_SteamFriends_v018"}){
            auto getFriends=Get(GetProcAddress(h,symbol));
            if(getFriends && (friends=getFriends()))break;
        }
        auto get=User(GetProcAddress(h,"SteamAPI_ISteamUser_GetSteamID"));
        localPersona=Me(GetProcAddress(h,"SteamAPI_ISteamFriends_GetPersonaName"));
        person=Persona(GetProcAddress(h,"SteamAPI_ISteamFriends_GetFriendPersonaName"));
        if(u && get)if(auto user=u())id=get(user);
        if(friends && localPersona)mine=friendly(text(localPersona(friends),256));
    }
    void refresh(){
        if(!friends || !localPersona){load();return;}
        auto current=friendly(text(localPersona(friends),256));
        if(!current.empty())mine=std::move(current);
    }
    string name(Id who){
        string s=who==id?mine:(friends && person?friendly(text(person(friends,who),256)):string{});
        if(s.empty() || s=="[unknown]")return fallback(who);
        return s;
    }
};
static Steam steam;
using Board=int(*)(Ptr,Ptr,Ptr,unsigned);
using Buyer=bool(*)(Ptr,Ptr);
using Lookup=Ptr(*)(Ptr,const char*,size_t);
using Check=const char*(*)(Ptr,int,Ptr);
using StartFn=bool(*)(Ptr,Ptr,int,int);
using Rx=void(*)(Ptr,Ptr,Ptr,const Vec*);
using Pump=void(*)(Ptr,Ptr);
using Send=void(*)(Ptr,uint8_t,const void*,size_t);
using Deliver=int(*)(Ptr,int,Ptr,Ptr,int);
static Board oldBoard;
static Buyer oldBuy,oldList[2];
static Lookup oldLookup[9];
static Check oldCheck;
static StartFn oldStart;
static Rx oldRx[2];
static Pump oldPump[2];
using ResetVehicle=bool(*)(Ptr,Ptr,int,int);
using OrderVehicle=void(*)(Ptr,Ptr);
static ResetVehicle oldReset[2];
static OrderVehicle oldOrder;
using RespawnDialog=int(*)(int,int,int,int,double);
static RespawnDialog oldDialog;
// Only return a positive result to the native dialog poll that requested
// this exact vehicle. The game then runs its normal multiplayer reset path.
struct CabPrompt {
    string key;
    Id epoch=0,seen=0;
    int index=-1;
    uint32_t paid=0;
};
static bool recoveryActions=false;
struct StationCommand {
    Str model,part;
    uint8_t flags[6];
};
static_assert(offsetof(StationCommand,flags)==64 && sizeof(StationCommand)==72);
struct RecoveryCommand {
    int path=0,index=-1,a=0,b=0;
    string model,part;
    uint8_t flags[6]{};
    StationCommand station()const{
        StationCommand cmd{{model.c_str(),model.size(),{}},{part.c_str(),part.size(),{}},{}};
        memcpy(cmd.flags,flags,sizeof flags);
        return cmd;
    }
};
static bool rowsOf(const Vec&,size_t,size_t);
#include "site_fleet.hpp"
struct Runtime {
    SiteSweep siteFleet;
    bool multiplayerHost=false;
    RecoveryCommand command;
    CabPrompt cab;
    Id frameNumber=0;
    string waitingVehicle;
    Id waitingEpoch=0,waitUntil=0;
    Session g;
    RescueWatch watch;
    Id nextRescue=0;
    std::array<Ptr,slots> reporting{};
    std::array<Id,slots> reportAfter{};
    std::set<Ptr> watched;
    std::map<string,Id> missing;
    Id nextRoster=0,nextPersona=0,emptySince=0;
    std::array<Id,slots> retryName{};
    ui::View view;
    Ptr site=0,renderer=0;
    // Only the verified gameplay loop starts a session. The loader also
    // delivers simulation steps for the animated start screen.
    bool playing=false,initialized=false,mouse=false,nativeOffersLogged=false;
    size_t logged=0;
    uint32_t modeSeen=0;
    Id logEpoch=0,nextObjectives=0;
    // Local to this process and this world. Never send a player's normal
    // balance to the host, a guest or the contract journal.
    struct Wallet {
        double ordinary=0,displayed=0;
        bool captured=false,active=false,ending=false,hasBalance=false;
        // The game's ownership set belongs to the world, not the network
        // connection. Keep it out of owned.toml until the world is discarded.
        bool privateShop=false;
        void observe(const Session& g){
            // An empty Book starts enabled, even in an ordinary game.
            // Require a real contract or a confirmed host/ledger mode.
            if(g.contractNumber || g.mismatch() || (g.loaded && g.armed()) || (!g.host && g.advertisedMode==1))
                privateShop=true;
        }
        void capture(Ptr world){
            double amount=0;
            if(copy(&amount,(void*)(world+layout.credits),sizeof amount) && std::isfinite(amount)){
                ordinary=amount;captured=true;
            }
        }
        void show(Ptr world,double amount){
            auto address=(void*)(world+layout.credits);
            double current=0;
            if(copy(&current,address,sizeof current) && current!=amount)copy(address,&amount,sizeof amount);
        }
        void restore(Ptr world){
            if(active && captured)show(world,ordinary);
            active=hasBalance=false;
        }
    } wallet;
    Id atBoard=0,permit=0,readAt=0,refreshed=0;
    const char* waiting=nullptr;
    Cash nativeEarned=-1;
    int earnRemainder=5;
    std::array<Id,slots> roster{};
    std::array<Id,slots> rate{};
    std::map<string,Cash> shown;
    std::set<string> skipped;
    std::map<string,art::State> images;
};
static Runtime rt;
// Offers and classifiers are invoked from the board callback while it
// owns guard. Disabled mode uses only native prices and purchase rules,
// but must still protect the native board from unregistered offers.
static bool normalShop(){
    return rt.wallet.ending || rt.g.unconfirmedGuest() || (rt.initialized && !rt.g.armed() && !rt.g.mismatch());
}
static HINSTANCE pluginModule{};
static Path auditFile;
static void eventLog(const char* format,...) noexcept{
    try{
#ifdef _WIN32
        if(auditFile.empty() && pluginModule){
            wchar_t buf[4096]{};
            auto n=GetModuleFileNameW(pluginModule,buf,4096);
            if(n && n<4096)auditFile=Path(buf).parent_path()/"DirtTownMoneyMatters.log";
        }
#endif
        if(auditFile.empty())return;
        char msg[1400]{};
        va_list args;va_start(args,format);vsnprintf(msg,sizeof msg,format,args);va_end(args);
        for(char& c:msg)if(c=='\n' || c=='\r' || c=='\t')c=' ';
        static std::ofstream out;
        if(!out.is_open()){out.clear();out.open(auditFile,std::ios::app);}
        if(!out){
            static bool warned=false;
            if(!warned){warned=true;api->Log(mod,"Could not open DirtTownMoneyMatters.log in the plugin folder.");}
            return;
        }
        auto& g=rt.g;
        out<<ui::stamp(std::time(nullptr))<<"  "<<(g.host?"host":"guest")<<"  map="<<g.book->mapName
           <<"  "<<msg<<"\n"<<std::flush;
        if(!out.good())out.close();
    }catch(...){}
}
// The loader can retain its ImGui context when a map disappears.
// Close this mod's warning in a frame, never from the world reset callback.
static bool dismissWarning=false,dismissVersion=false;
static void reset(){
    dismissWarning=dismissWarning || rt.view.ruleWarning;
    dismissVersion=dismissVersion || rt.view.versionPopup;
    if(rt.mouse)api->FreeMouse(mod,0);
    if(rt.initialized)eventLog("SESSION_END revision=%zu",rt.g.book->journal.size());
    rt=Runtime{};
}
static bool pathOf(Ptr site,char* name){
    __try{
        Str tmp{};
        code<Str*(*)(Str*,Ptr)>(layout.saveName)(&tmp,site);
        bool valid=tmp.data && tmp.len && tmp.len<4050 && !memchr(tmp.data,0,tmp.len);
        if(valid){memcpy(name,tmp.data,tmp.len);name[tmp.len]=0;}
        code<void(*)(Str*)>(layout.destroy)(&tmp);
        return valid;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static Path sidecar(Ptr site){
    char name[4096]{};
    if(!pathOf(site,name))return {};
    wchar_t wide[4096]{};
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,name,-1,wide,4096))return {};
    Path p(wide);
    if(!p.has_filename() || p.filename()==L"." || p.filename()==L"..")return {};
    p+=L".DirtTownMoneyMatters";
    return p;
}
static bool registryNow(SpanRows* registry){
    __try{
        code<void(*)(SpanRows*)>(layout.registry)(registry);
        return registry->rows && registry->n && registry->n<=16384 && layout.registryStride>=sizeof(Registry) &&
               registry->rows<=UINTPTR_MAX-registry->n*layout.registryStride;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool nativeCatalog(Vec* offers,SpanRows* registry){
    __try{
        auto p=oldOffers();
        if(!p)return false;
        *offers=*p;
        return registryNow(registry);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
// Both verified classifier callsites dereference a missing registry row in
// the game (25c710534b58: +0x12e1f81). Keep the guard even when Enable is Off.
static uint8_t registryCategory(uint8_t type){return type==1?0:type==3?2:1;}
static uint8_t nativeCategory(const char* id,size_t len){
    try{
        if(!id || !len || len>=128)return 255;
        auto key=bounded(id,len);
        SpanRows reg{};
        if(key.empty() || !registryNow(&reg))return 255;
        for(size_t i=0;i<reg.n;i++){
            auto r=read<Registry>(reg.rows+i*layout.registryStride);
            if(text(r.key,128)==key)return registryCategory(r.type);
        }
    }catch(...){}
    return 255;
}
// A stock-mode snapshot contains only rows the native getter supplied,
// in the same order, with exactly the original prices and descriptions.
// Own the copied string bytes until the native board returns. Never change
// the underlying game catalog, game credits or Money Matters' ledger.
struct NativeShopFrame {
    vector<NativeOffer> rows;
    vector<std::pair<string,string>> strings;
    Vec visible{};
    bool prepared=false;
    const Vec* get(){
        if(prepared)return &visible;
        prepared=true;
        try{
            Vec offers{};SpanRows reg{};
            if(!nativeCatalog(&offers,&reg) || offers.end<offers.start || offers.end>offers.cap ||
               (!offers.start && offers.end) || (offers.end-offers.start)%sizeof(NativeOffer) ||
               offers.end-offers.start>sizeof(NativeOffer)*4096)return &noOffers;
            std::set<string> registered;
            for(size_t i=0;i<reg.n;i++){
                auto r=read<Registry>(reg.rows+i*layout.registryStride);
                auto k=text(r.key,128);
                if(!k.empty())registered.insert(std::move(k));
            }
            const size_t count=(offers.end-offers.start)/sizeof(NativeOffer);
            rows.reserve(count);strings.reserve(count);
            for(Ptr p=offers.start;p<offers.end;p+=sizeof(NativeOffer)){
                auto raw=read<NativeOffer>(p);
                if(!raw.key.len || raw.key.len>=128)continue;
                auto key=bounded(raw.key.data,raw.key.len);
                if(key.empty())continue;
                if(!registered.count(key)){
                    if(rt.skipped.insert(key).second)
                        api->Log(mod,"SHOP skipped '%s' (no matching station category). Waiting for registration.",key.c_str());
                    continue;
                }
                // Native strings can be non-owning or internal short strings.
                auto desc=bounded(raw.description.data,raw.description.len);
                strings.emplace_back(std::move(key),std::move(desc));
                auto& [k,d]=strings.back();
                rows.push_back({{k.c_str(),k.size(),{}},{d.c_str(),d.size(),{}},raw.cost,raw.pad});
            }
            if(!rows.empty()){
                auto end=Ptr(rows.data()+rows.size());
                visible={Ptr(rows.data()),end,end};
                if(!rt.nativeOffersLogged){
                    rt.nativeOffersLogged=true;
                    // Distinguish an absent native sale from a missing unlock.
                    string ids;
                    for(const auto& row:rows){
                        if(ids.size()+row.key.len>1200){eventLog("NATIVE_SHOP offers=%s",ids.c_str());ids.clear();}
                        if(!ids.empty())ids+=',';
                        ids.append(row.key.data,row.key.len);
                    }
                    eventLog("NATIVE_SHOP offers=%s",ids.c_str());
                }
            }
        }catch(...){visible={};}
        return &visible;
    }
};
static thread_local NativeShopFrame* nativeFrame=nullptr;
struct NativeShopScope {
    NativeShopFrame frame;
    NativeShopFrame* previous=nativeFrame;
    NativeShopScope(){nativeFrame=&frame;}
    ~NativeShopScope(){nativeFrame=previous;}
};
static bool offered(const SV* id){
    __try{return code<bool(*)(const SV*)>(layout.allowed)(id);}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static const char* translated(const char* key){
    __try{return key?code<const char*(*)(const char*)>(layout.translate)(key):nullptr;}
    __except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}
// Identify mod additions by id, independent of the order in which loaders
// append, rebuild or sort the live registry. This is optional metadata.
static std::set<string> stock;
static Span dataRange;
static void identifyStock(const Image& image){
    stock.clear();dataRange=image.rodata;
    U site=image.find(image.function(layout.registry),"41b8........488d15........4889c148894424..e8");
    if(!site)return;
    U bytes=image.u32(site+2);
    int64_t ptr=int64_t(site)+13+image.read<int32_t>(site+9);
    if(!bytes || !layout.registryStride || bytes%layout.registryStride || bytes>4096*layout.registryStride ||
       ptr<=0 || ptr>=image.size || !image.rodata.contains(U(ptr),bytes))return;
    std::set<string> names;
    for(U i=0;i<bytes;i+=layout.registryStride){
        U key=image.ptr(U(ptr)+i);
        if(!image.rodata.contains(key))return;
        auto k=text((const char*)image.bytes+key,std::min(128u,image.rodata.end-key));
        if(k.empty())return;
        names.insert(k);
    }
    stock.swap(names);
}
static bool modItem(const string& k,const Registry& row){
    if(!stock.empty())return stock.count(k)==0;
    // In the original rows, keys point into the image's constant data.
    Ptr offset=Ptr(row.key)-Ptr(api->game);
    return offset>UINT32_MAX || !dataRange.contains(U(offset));
}
static string displayName(const Registry& row,const string& key){
    string label=text(translated(row.label),512);
    if(label.empty())label=text(row.label,512);
    if(label.empty()){
        label=key;std::replace(label.begin(),label.end(),'_',' ');
        label[0]=char(std::toupper((unsigned char)label[0]));
    }
    return label;
}
// Keep game prices and descriptions where available. The station registry
// also includes the vehicles, tools and trailers absent from the price file.
struct BoardData {
    vector<NativeOffer> rows;
    Groups groups;
    std::map<string,string> notes;
    void add(const string& id,Category group,string desc){
        // Native strings may be short-string views into vectors that are
        // rebuilt by the station. Store independent, stable, terminated bytes.
        auto [it,newId]=groups.emplace(id,group==Category::Attachments?0:group==Category::Materials?2:1);
        if(!newId)return;
        const auto& key=it->first;
        const auto& note=notes.emplace(id,std::move(desc)).first->second;
        rows.push_back({{key.c_str(),key.size(),{}},{note.c_str(),note.size(),{}},0,0});
    }
};
static bool catalog(Catalog &out,BoardData* board=nullptr){
    Vec offers{};SpanRows reg{};
    if(!nativeCatalog(&offers,&reg) || offers.end<offers.start || offers.end>offers.cap || (!offers.start && offers.end) ||
       (offers.end-offers.start)%sizeof(NativeOffer) || offers.end-offers.start>sizeof(NativeOffer)*4096 ||
       !reg.rows || !reg.n || reg.n>16384)return false;
    Catalog result;
    std::map<string,Registry> dict;
    for(size_t i=0;i<reg.n;i++){
        auto r=read<Registry>(reg.rows+layout.registryStride*i);
        auto k=text(r.key,128);
        if(k.empty() || k=="forward_station")continue;
        dict.emplace(k,r);
    }
    if(board)board->rows.reserve(dict.size());
    for(Ptr p=offers.start;p<offers.end;p+=sizeof(NativeOffer)){
        auto raw=read<NativeOffer>(p);
        string k=bounded(raw.key.data,raw.key.len);
        if(k.empty() || k.size()>=128)continue;
        if(k=="forward_station" || result.count(k))continue;
        SV id{k.size(),k.c_str()};
        const auto it=dict.find(k);
        const bool registered=it!=dict.end() && it->second.type<=3;
        const bool active=registered && offered(&id);
        if(!registered && rt.skipped.insert(k).second)
            api->Log(mod,"SHOP skipped '%s' (no matching station category). Waiting for registration.",k.c_str());
        Registry r=it!=dict.end()?it->second:Registry{};
        Category group=it!=dict.end() && r.type<=3 ? Category(r.type):Category::Other;
        if(!std::isfinite(raw.cost) || raw.cost<0 || raw.cost>float(sourcePriceLimit)/100)return false;
        Item item{k,displayName(r,k),0,group,true,modItem(k,r),active,!stock.empty()};
        if(!item.autoPriced())item.base=llround(double(raw.cost)*100);
        result.emplace(k,std::move(item));
        if(board && active)board->add(k,group,bounded(raw.description.data,raw.description.len));
    }
    for(const auto& [k,r]:dict){
        if(result.count(k))continue;
        SV id{k.size(),k.c_str()};
        const bool active=offered(&id);
        Category group=r.type<=3?Category(r.type):Category::Other;
        result.emplace(k,Item{k,displayName(r,k),0,group,false,modItem(k,r),active && r.type<=3,!stock.empty()});
        if(board && active && r.type<=3){
            const char* note=r.type==3?"One delivery per purchase.":"Buy once to unlock this item on this map.";
            board->add(k,group,note);
        }
    }
    if(result.empty())return false;
    if(result.size()!=out.size()){
        std::array<unsigned,5> counts{};
        unsigned mods=0,available=0;
        for(const auto& [k,item]:result){
            ++counts[size_t(item.group)];mods+=item.modded;available+=item.available;
        }
        api->Log(mod,"Catalog: %u vehicles, %u attachments, %u trailers, %u materials, %u other. Includes %u mod items. %u available.",
                 counts[0],counts[1],counts[2],counts[3],counts[4],mods,available);
    }
    out.swap(result);rt.refreshed=GetTickCount64();return true;
}
using Picture=void(*)(Ptr,ImDrawList*,const char*,ImVec2,ImVec2,float,int);
static Picture previousArt[2];
static bool nativeDraw(Picture fn,Ptr renderer,ImDrawList* list,const char* key,ImVec2 a,ImVec2 b,float radius,int flags){
    __try{
        const int first=list->VtxBuffer.Size;
        fn(renderer,list,key,a,b,radius,flags);
        return art::drawn(list,first);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool packPath(const char* key,char* out){
    if(!layout.packImage)return false;
    __try{
        Str arg{key,strlen(key),{}},tmp{};
        code<Str*(*)(Str*,const Str*)>(layout.packImage)(&tmp,&arg);
        bool ok=tmp.data && tmp.len && tmp.len<4050 && !memchr(tmp.data,0,tmp.len);
        if(ok){memcpy(out,tmp.data,tmp.len);out[tmp.len]=0;}
        code<void(*)(Str*)>(layout.destroy)(&tmp);
        return ok;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static art::Texture loose(Ptr renderer,const char* path){
    if(!renderer || !layout.texture || !layout.decode)return {};
    __try{
        Str key{path,strlen(path),{}};
        using Load=const art::Texture*(*)(Ptr,const Str*,Ptr);
        auto img=code<Load>(layout.texture)(renderer,&key,Ptr(api->game)+layout.decode);
        if(img)return *img;
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    return {};
}
static Path gameFolder(){
#ifdef _WIN32
    wchar_t file[4096]{};
    auto size=GetModuleFileNameW(nullptr,file,4096);
    if(size && size<4096)return Path(file).parent_path();
#endif
    return {};
}
static void artwork(Picture fn,Ptr renderer,ImDrawList* list,const Item& item,ImVec2 a,ImVec2 b,float radius,int flags){
    if(!list || a.x>=b.x || a.y>=b.y)return;
    auto& state=rt.images[item.key];
    auto report=[&](int type,const char* source){
        if(state.report==type)return;
        state.report=type;
        if(item.modded || type!=1)api->Log(mod,"Artwork '%s' = %s",item.key.c_str(),source);
    };
    if(renderer && nativeDraw(fn,renderer,list,item.key.c_str(),a,b,radius,flags)){
        report(1,"game preview");return;
    }
    if(renderer && layout.texture){
        if(!state.tried){
            state.tried=true;
            char expected[4096]{};
            Path native;
            if(item.modded && packPath(item.key.c_str(),expected))native=art::fromUtf8(expected);
            for(const auto& file:art::files(item,native,gameFolder())){
                auto pic=loose(renderer,file.c_str());
                if(art::paint(list,pic,a,b,radius,flags)){
                    state.path=file;report(2,"pack image");return;
                }
            }
        }else if(!state.path.empty() && art::paint(list,loose(renderer,state.path.c_str()),a,b,radius,flags)){
            report(2,"pack image");return;
        }
    }
    report(3,renderer?"equipment illustration":"renderer pending");
    ui::noPicture(item,list,a,b);
}
// Both host editors use the station's exact item key, texture lookup
// and mod-pack fallback. The renderer belongs to the current UI pass.
static auto shopPictures(Ptr renderer){
    return [renderer](const Item& item,ImDrawList* list,ImVec2 a,ImVec2 b){
        if(!renderer){ui::noPicture(item,list,a,b);return;}
        artwork(code<Picture>(layout.picture),renderer,list,item,a,b,4.f,ImDrawFlags_RoundCornersTop);
    };
}
template<int N>static void preview(Ptr renderer,ImDrawList* list,const char* key,ImVec2 a,ImVec2 b,float radius,int flags){
    auto fn=previousArt[N];
    if(running && boardGroups && ImGui::GetCurrentContext() && key && renderer && list){
        try{
            auto it=rt.g.items.find(text(key,128));
            if(it!=rt.g.items.end()){
                artwork(fn,renderer,list,it->second,a,b,radius,flags);
                return;
            }
        }catch(...){}
    }
    fn(renderer,list,key,a,b,radius,flags);
}
static Id identity(Ptr site,int slot){
    return slot>=0 && slot<layout.playerSlots?read<Id>(site+layout.steam+8*slot):0;
}
static Id unique(){
    LARGE_INTEGER c;QueryPerformanceCounter(&c);FILETIME t;GetSystemTimeAsFileTime(&t);
    return (Id(c.QuadPart)^(Id(t.dwHighDateTime)<<32)^t.dwLowDateTime^(Id(GetCurrentProcessId())<<19))|1;
}
static bool waitingFor(const char* reason){
    if(rt.waiting!=reason)api->Log(mod,"%s",reason);
    rt.waiting=reason;
    return false;
}
// Only the host reads physical data. Copy paths while the game is on its
// own thread, then pass plain values to the existing save worker.
static valuation::Inputs pricingInputs(const Session& g){
    valuation::Inputs specs;
    auto game=gameFolder();
    for(auto& [id,item]:g.items){
        if(!item.available || !item.autoPriced() || g.automatic.count(id))continue;
        Path pack;
        if(item.modded){
            char file[4096]{};
            if(packPath(id.c_str(),file))pack=art::fromUtf8(file).parent_path();
            if(pack.empty() && !game.empty() && art::safeKey(id))pack=game/"mods"/art::fromUtf8(id);
        }
        specs.push_back({id,item.group,pack,{},item.modded});
    }
    return specs;
}
static void latePrices(Session& g){
    if(!g.host || g.ordinary || !g.ready() || g.io || !g.todo.empty())return;
    for(auto& [id,item]:g.items)if(item.available && item.autoPriced() && !g.automatic.count(id)){
        auto specs=pricingInputs(g);
        if(!specs.empty())g.io=Job::launch(g.path,{},std::move(specs),g.book->journal.size(),0,{},g.headerBytes,g.contractNumber);
        break;
    }
}
static Cash readObjectives(Ptr world,JobMachines* required=nullptr){
    if(!layout.definitionStride || !layout.stateStride || !layout.taskStates || !layout.taskDefs || !layout.missionActive || read<uint8_t>(world+layout.missionActive)!=1)return 0;
    auto definitions=read<Vec>(world+layout.taskDefs),states=read<Vec>(world+layout.taskStates);
    auto count=[](Vec v,U stride)->size_t{
        if(!v.start || v.end<=v.start || v.end>v.cap || (v.end-v.start)%stride)return 0;
        return (v.end-v.start)/stride;
    };
    auto total=count(definitions,layout.definitionStride);
    if(!total || total>16384 || total!=count(states,layout.stateStride))return 0;
    unsigned complete=0;
    for(size_t i=0;i<total;i++){
        uint8_t flag=0;
        if(!copy(&flag,(const void*)(states.start+i*layout.stateStride),1) || flag>1)return 0;
        if(required && !flag){
            const Ptr row=definitions.start+i*layout.definitionStride;
            U kind=0;
            if(!layout.fleet || !copy(&kind,(const void*)row,sizeof kind) || kind>=32)return 0;
            if(!(layout.fleet.machineTasks&(1u<<kind)))continue;
            Str machine{};
            if(!copy(&machine,(const void*)(row+layout.fleet.taskMachine),sizeof machine))return 0;
            if(machine.len){
                auto name=bounded(machine.data,machine.len);
                if(name.empty())return 0;
                if(kind==layout.fleet.findTask)required->every.insert(name);
                required->names.insert(std::move(name));
            }
        }
        complete+=flag;
    }
    return Book::progress(complete,unsigned(total));
}
// Snapshot only the original site machines. Later deliveries must never
// become cleanup targets, even if they reuse a former machine's slot.
static void filterSiteEquipment(Ptr world){
    auto& g=rt.g;
    auto& sweep=rt.siteFleet;
    if(!rt.multiplayerHost || !layout.fleet || !g.configurable() || !g.headerBytes || !g.book->stage || !g.ready() ||
       !g.accepting() || !rt.playing || rt.site!=world || g.local || g.book->mapHost!=g.self ||
       (sweep.captured && sweep.pending.empty()) || g.current<sweep.next)return;
    sweep.next=g.current+1000;
    if((layout.orderBusy && read<uint8_t>(world+layout.orderBusy)) || g.recovery.serial ||
       rt.cab.epoch || !rt.waitingVehicle.empty())return;
    JobMachines required;
    SiteRoster roster;
    if(!readObjectives(world,&required) || !roster.load(world))return;
    if(!sweep.captured){
        for(size_t i=0;i<roster.n;++i){
            auto machine=roster.placed(i);
            if(!machine)continue;
            auto type=siteClass(world,i);
            auto item=g.items.find(type);
            if(item==g.items.end() || !ordinaryEquipment(item->second) || !siteHead(world,i))continue;
            auto name=keyOf(machine+8);
            if(!name.empty())sweep.pending.push_back({i,machine,std::move(name),std::move(type),alwaysRemoveVehicle(item->second)});
        }
        sweep.captured=true;
        eventLog("SITE_EQUIPMENT contract=%u stage=%u candidates=%zu",g.contractNumber,g.book->stage,sweep.pending.size());
    }
    // A numbered objective needs that exact instance. A class-only
    // requirement needs one matching machine, except for Find jobs.
    std::set<string> reserved;
    for(const auto& e:sweep.pending)
        if(!e.alwaysRemove && roster.placed(e.slot)==e.machine && required.names.count(e.name))reserved.insert(e.model);
    const Ptr controlled=api->Controlled?api->Controlled(world):0;
    for(auto it=sweep.pending.begin();it!=sweep.pending.end();){
        const auto& e=*it;
        if(roster.placed(e.slot)!=e.machine || keyOf(e.machine+8)!=e.name ||
           siteClass(world,e.slot)!=e.model){
            it=sweep.pending.erase(it);continue;
        }
        const bool needed=!e.alwaysRemove && (required.names.count(e.name) ||
            required.every.count(e.model) || (required.names.count(e.model) && reserved.insert(e.model).second));
        if(needed || g.book->incidents.count(e.name) || controlled==e.machine ||
           read<uint8_t>(roster.seats.start+e.slot) || !canReturnSiteMachine(world,e.slot)){
            ++it;continue;
        }
        // Let the same host routine as the game's send-back action handle
        // physics, attachments, saved site state and peer notifications.
        if(!returnSiteMachine(world,e.slot) || !roster.load(world) ||
           (e.slot<roster.n && read<Ptr>(roster.machines.start+e.slot*sizeof(Ptr))==e.machine)){
            eventLog("SITE_EQUIPMENT halted at %s (%s)",e.name.c_str(),e.model.c_str());
            sweep.pending.clear();return;
        }
        eventLog("SITE_EQUIPMENT returned %s (%s)",e.name.c_str(),e.model.c_str());
        it=sweep.pending.erase(it);
    }
}
static void updateObjectives(Ptr world){
    auto& g=rt.g;
    if(!g.host || !g.ready() || !g.accepting() || g.current<rt.nextObjectives)return;
    rt.nextObjectives=g.current+200;
    auto progress=readObjectives(world);
    g.liveObjectives=progress;
    if(g.book->stage && !g.book->signedOff){
        uint8_t active=255;Vec defs{},states{};
        bool empty=layout.missionActive && layout.taskDefs && layout.taskStates &&
            copy(&active,(const void*)(world+layout.missionActive),1) && active<=1 &&
            copy(&defs,(const void*)(world+layout.taskDefs),sizeof defs) &&
            copy(&states,(const void*)(world+layout.taskStates),sizeof states) &&
            defs.start==defs.end && states.start==states.end &&
            defs.end<=defs.cap && states.end<=states.cap;
        if(!empty || g.book->tasks())rt.emptySince=0;
        else if(!rt.emptySince)rt.emptySince=g.current;
        bool confirmed=rt.emptySince && g.current-rt.emptySince>=8000;
        if(!g.pendingSetting(ContractStatus) && ((confirmed && !g.book->noGoals) ||
           (!empty && g.book->noGoals && !progress))){
            Record mark;mark.kind=ContractStatus;mark.money=confirmed?1:0;
            if(!g.enqueue(mark))g.fault();
        }
    }
    if(g.pendingSetting(Objectives) || g.book->objectives==progress)return;
    Record r;r.kind=Objectives;r.money=progress;
    if(!g.enqueue(r))g.fault();
}
static Str profileString(){
    __try{
        return read<Str>(code<Ptr(*)()>(layout.profileDir)());
    }__except(EXCEPTION_EXECUTE_HANDLER){return {};}
}
static Path localProfile(){
    if(!layout.profileDir)return {};
    auto root=profileString();
    auto s=bounded(root.data,root.len);
    if(s.empty())return {};
    auto dir=art::fromUtf8(s);
    return dir.is_absolute()?dir:Path{};
}
// These two calls write only owned.toml. The game serializes all classes
// driven or hitched in the current world together with credits. Substituting
// the old cash alone would still publish the contract's live ownership set.
// Leave the file intact for the next world to read, even across a crash.
// Map saves and contract ledger writes are separate and continue normally.
using SaveOwned=void(*)(Ptr,double);
static SaveOwned originalMoneySave[2]{};
static bool walletReady=false;
template<int Exit>static void moneySave(Ptr owners,double value){
    {
        std::lock_guard lock(guard);
        auto& w=rt.wallet;
        if(walletReady && rt.playing && (rt.site ? owners==rt.site+layout.owners : w.privateShop)){
            w.observe(rt.g);
            if constexpr(Exit){
                w.ending=true;
                if(w.active && w.captured && rt.site){
                    w.restore(rt.site);
                    eventLog("LOCAL_BALANCE_RESTORED slot=%d",rt.g.local);
                }
            }
            if(w.privateShop){
                eventLog("LOCAL_PROFILE_PRESERVED save=%s",Exit?"exit":"autosave");
                return;
            }
        }
    }
    originalMoneySave[Exit](owners,value);
}
static void syncWallet(Ptr world){
    auto& w=rt.wallet;auto& g=rt.g;
    if(!walletReady || w.ending || !world || !rt.playing || rt.site!=world || boardOffers)return;
    w.observe(g);
    // A late host reply can arrive after ordinary purchases or earnings.
    // Save the balance at takeover, before showing the contract balance.
    if(!w.captured || (!g.host && !w.active && g.armed()))w.capture(world);
    if(!w.captured)return;
    if(!g.loaded || g.failure){
        if(w.active && w.hasBalance)w.show(world,w.displayed);
        return;
    }
    if(!g.armed()){
        if(w.active)w.restore(world);
        else w.capture(world);
        return;
    }
    // Do not present a partial replay as an operator's current balance.
    // Preserve the last committed amount across brief sync delays.
    w.active=true;
    if(g.ready()){
        auto who=steam.id?steam.id:identity(world,g.local);
        if(!who && g.local==0)who=1;
        if(who==g.self){
            w.displayed=double(g.book->balance(g.self))/100.;
            w.hasBalance=true;
        }
    }
    if(w.hasBalance)w.show(world,w.displayed);
}
static const char* eventName(Kind k){
    switch(k){
    case FundingMultiplier:return "FUNDING_MULTIPLIER";
    case ContractStatus:return "CONTRACT_STATUS";
    case CompletedSave:return "COMPLETED_SAVE";
    case UnlockInfo:return "UNLOCK_INFO";
    case RemoveMap:return "REMOVE_MAP";
    case ContractMap:return "CONTRACT_MAP";
    case SystemMode:return "SYSTEM";
    case Spawned:return "FIRST_VEHICLE";case RescueRule:return "RESCUES";
    case Overturn:return "RESCUE_START";case Penalty:return "RESCUE_CHARGE";case Recovered:return "RESCUE_CLEARED";
    case InheritedItem:return "FORWARDED_ITEM";case PriorDelivery:return "PRIOR_DELIVERY";
    case Join:return "JOIN";case Default:return "DEFAULT";case Start:return "START";
    case Price:return "PRICE";case Earn:return "EARN";case Buy:return "PURCHASE";
    case Reserve:return "RESERVE";case Delivered:return "PURCHASE_DELIVERED";case Cancel:return "REFUND";
    case Spawner:return "F10";case Objectives:return "OBJECTIVES";case Forward:return "FORWARD";case Carry:return "CARRY";case MapInfo:return "MAP";
    }
    return "UNKNOWN";
}
static void accountUpdates(Ptr world){
    auto& g=rt.g;auto& b=*g.book;
    if(!rt.initialized || rt.site!=world)return;
    syncWallet(world);
    if(!g.loaded || g.failure)return;
    if(rt.logEpoch!=g.epoch || rt.modeSeen!=b.modeRevision){
        rt.modeSeen=b.modeRevision;
        rt.nativeEarned=-1;rt.earnRemainder=5;rt.nextObjectives=0;rt.emptySince=0;
        rt.shown.clear();rt.atBoard=0;rt.view.history=false;
        rt.watch={};rt.missing.clear();rt.watched.clear();rt.reporting={};rt.reportAfter={};
        rt.cab={};rt.waitingVehicle.clear();rt.command={};
        eventLog("SYSTEM_APPLIED revision=%u armed=%d",b.modeRevision,int(g.armed()));
    }
    if(rt.logEpoch!=g.epoch){
        rt.logEpoch=g.epoch;rt.logged=0;
        eventLog("SESSION slot=%d player=%llu records=%zu",g.local,(unsigned long long)g.self,b.journal.size());
        if(g.host && !b.people.empty())rt.logged=b.journal.size();
        // Initial replay is history. Do not re-log old purchases as new ones.
        if(!g.host)rt.logged=g.total;
        if(g.host && !b.sourceMap.empty()){
            eventLog("FORWARDED_FROM source=%s accounts=%zu equipment=%zu delivery_receipts=%zu",
                b.sourceMap.c_str(),b.carried.size(),b.priorCount-b.priorDeliveries,b.priorDeliveries);
        }
    }
    while(rt.logged<b.journal.size()){
        auto& r=b.journal[rt.logged++];
        auto source=g.host?"":" replicated";
        auto person=b.people.find(r.user);
        if(r.kind==Join && !strcmp(r.key,"opening") && b.carried.count(r.user) && person!=b.people.end())
            eventLog("FORWARDED_ACCOUNT steam=%llu funds=%.2f equipment=%zu%s",
                (unsigned long long)r.user,r.money/100.,person->second.owns.size(),source);
        if(r.kind==Join && !strcmp(r.key,"name"))
            eventLog("PLAYER_NAME revision=%u steam=%llu name=%s%s",r.serial,(unsigned long long)r.user,r.name,source);
        else if(r.kind==Objectives)
            eventLog("OBJECTIVES revision=%u done=%u total=%u eligible=%d%s%s",r.serial,unsigned(r.money>>16),unsigned(r.money&65535),int(b.stage?b.contractForward && b.complete():b.eligible()),
                     r.money?"":b.stage?" unverified":" unverified forwarding_disabled",source);
        else if(r.kind==Price)
            eventLog("PRICE revision=%u item=%s amount=%.2f source=%s%s",r.serial,r.key,r.money/100.,
                !strcmp(r.name,"game")?"game":(!strcmp(r.name,"auto")?"auto":"manual"),source);
        else if(r.kind==Overturn)
            eventLog("RESCUE_START revision=%u steam=%llu vehicle=%s cause=%s seconds=%lld deadline=%lld%s",r.serial,
                (unsigned long long)r.user,r.key,!strncmp(r.name,"stuck ",6)?"stuck":r.name[0]?r.name:"tipped",
                (long long)r.money,(long long)(r.when+r.money),source);
        else if(r.kind==Penalty)
            eventLog("RESCUE_CHARGE revision=%u steam=%llu vehicle=%s reason=%s amount=%.2f balance=%.2f%s",
                r.serial,(unsigned long long)r.user,r.key,r.request?r.name:"timeout",r.money/100.,b.balance(r.user)/100.,source);
        else if(r.kind==RescueRule || r.kind==Spawner)
            eventLog("%s revision=%u enabled=%d unlock_utc_seconds=%lld%s",eventName(r.kind),r.serial,int(r.money),
                (long long)(r.money && r.name[0]?r.when+ruleLockSeconds:0),source);
        else if(r.kind==FundingMultiplier)
            eventLog("FUNDING_MULTIPLIER revision=%u multiplier=%.2f%s",r.serial,r.money/10.,source);
        else if(r.kind==Forward || r.kind==SystemMode)
            eventLog("%s revision=%u enabled=%d%s",eventName(r.kind),r.serial,int(r.money),source);
        else if(r.kind==MapInfo)
            eventLog("MAP revision=%u host=%llu previous=%s%s",r.serial,(unsigned long long)r.user,r.name,source);
        else
            eventLog("%s revision=%u steam=%llu name=%s item=%s amount=%.2f balance=%.2f%s",
                     eventName(r.kind),r.serial,(unsigned long long)r.user,
                     person!=b.people.end()?person->second.name.c_str():r.name,r.kind==Join?"":r.key,
                     r.money/100.,b.balance(r.user)/100.,source);
    }
    // Forwarding stays inside Money Matters ledgers. Never export the
    // active balance to the local player's ordinary Dirt Town profile.
}
static bool bindUI(MLImGui&);
#include "register.hpp"
static bool start(Ptr graphics,Ptr renderer,int w,int h){
    bool result=oldStart(graphics,renderer,w,h);
    if(running && result)try{
        std::lock_guard lock(guard);
        reset();rt.renderer=renderer;rt.playing=true;
        // The contract launch is known before the first tick, even if
        // registration or opening the ledger takes several frames.
        rt.wallet.privateShop=menu::pending;
    }catch(...){running=false;}
    return result;
}
static bool ensure(Ptr world,bool* verifiedHost=nullptr){
    if(verifiedHost)*verifiedHost=false;
    rt.multiplayerHost=false;
    if(!running || !rt.playing || !world)return false;
    if(rt.wallet.ending)return false;
    // The menu can start warming up its own site before its first draw.
    // Only a new gameplay entry can replace an already bound world.
    if(rt.site && world!=rt.site)return false;
    auto now=GetTickCount64();
    int local=0;
    bool net=api->Session(&local)!=0;
    int slot=read<int>(world+layout.local);
    bool native=read<uint8_t>(world+layout.netActive)!=0;
    if(!net && !native){local=0;}
    else{
        if(slot<0 || slot>=layout.playerSlots || (net && local!=slot))return false;
        local=slot;
        if(native && (bool(read<uint8_t>(world+layout.netHost))!=(local==0)))return false;
    }
    if(verifiedHost)*verifiedHost=local==0;
    if(rt.site && local!=rt.g.local){
        rt.wallet.observe(rt.g);
        bool privateShop=rt.wallet.privateShop;
        rt.wallet.restore(world);
        auto render=rt.renderer;reset();rt.renderer=render;rt.playing=true;
        // A disconnected guest can become slot zero just before exit.
        rt.wallet.privateShop=privateShop;
    }
    rt.site=world;auto& g=rt.g;g.current=now;g.local=local;
    // Slot zero is also the solo player. Both the loader and Dirt Town must
    // report an active network session, including on delayed removal checks.
    rt.multiplayerHost=net && native && local==0;
    if(walletReady && !rt.wallet.captured)rt.wallet.capture(world);
    if(!rt.initialized){
        if(rt.readAt && now-rt.readAt<750)return false;
        rt.readAt=now;
        if(!catalog(g.items))return waitingFor("Waiting for the shop catalog and item registry.");
        steam.load();
        Id me=steam.id?steam.id:identity(world,local);
        if(!me && !local && (native || net))return waitingFor("Waiting for the host Steam ID.");
        if(!me && local==0)me=1;
        Path path;
        if(local==0){
            path=sidecar(world);
            if(path.empty())return waitingFor("Waiting for the map save path. Save the map if it is new.");
        }
        string name=steam.mine.empty()?(local?fallback(me):string("Host")):steam.mine;
        auto profile=localProfile();
        if(local)menu::pending=false;
        else menu::attach(world,me,profile,path,g);
        g.rescueSupported=recoveryActions && api->Controlled && layout.baseCount && layout.machines && layout.simulators && layout.occupied;
        g.profileSupported=walletReady && !profile.empty() && layout.writeOwned && layout.readCredits;
        g.begin(local==0,me,unique(),name,local,path,local==0?pricingInputs(g):valuation::Inputs{},profile);
        rt.initialized=true;rt.waiting=nullptr;
        if(g.contractNumber && walletReady && rt.wallet.captured)rt.wallet.active=true;
        rt.nextPersona=now+(placeholder(g.name)?2000:30000);
        eventLog("MAP_OPEN version=%s slot=%d player=%llu slots=%d profile_supported=%d",
                 g.version.text().c_str(),local,(unsigned long long)me,layout.playerSlots,int(g.profileSupported));
        api->Log(mod,"Map session ready. %s, slot %d, %u shop entries.",g.host?"host":"guest",local,unsigned(g.items.size()));
        if(g.unconfirmedGuest())api->Log(mod,"Guest slot %d: using the native shop unless the host confirms Money Matters.",local);
    }else if(now>=rt.nextPersona){
        // Occasional main-thread refresh only. Guest updates travel on the
        // normal shop heartbeat and are retried if the host missed one.
        steam.refresh();
        if(!steam.mine.empty() && (!steam.id || !g.self || steam.id==g.self) && steam.mine!=g.name){
            g.name=steam.mine;
            if(!g.host && !g.sent)g.lastTry=0;
        }
        if(g.host)g.identify(g.self,g.name);
        rt.nextPersona=now+(placeholder(g.name)?2000:30000);
    }
    return true;
}
static bool permitted(Ptr world){
    return running && rt.initialized && rt.site==world && rt.g.ready();
}
// Every patched ownership lookup consumes its return only as an end-iterator comparison.
template<int N>static Ptr lookup(Ptr tree,const char* ptr,size_t n){
    if(!running)return oldLookup[N](tree,ptr,n);
    // Preserve the prior loader callback exactly once. Only the result for
    // offers on this map is decided by the buyer's ledger.
    const bool shared=layout.lookup[N].shared;
    const Ptr prior=shared?oldLookup[N](tree,ptr,n):0;
    try{
        std::lock_guard lock(guard);
        if(!normalShop() && rt.site && tree==rt.site+layout.owners && n && n<128){
            auto k=bounded(ptr,n);
            auto it=rt.g.items.find(k);
            if(it!=rt.g.items.end() && !(permitted(rt.site) && rt.g.book->useGameAccess(it->second,rt.g.self)))
                return permitted(rt.site) && rt.g.book->owns(rt.g.self,k)?tree:tree+8;
        }
    }catch(...){return tree+8;}
    return shared?prior:oldLookup[N](tree,ptr,n);
}
template<int N>static bool listed(Ptr world,Ptr key){
    if(running)try{
        std::lock_guard lock(guard);
        auto k=keyOf(key);
        auto it=rt.g.items.find(k);
        if(!normalShop() && rt.site==world && it!=rt.g.items.end() && !(permitted(world) && rt.g.book->useGameAccess(it->second,rt.g.self)))
            return permitted(world) && rt.g.book->owns(rt.g.self,k);
    }catch(...){return false;}
    return oldList[N](world,key);
}
static const char* check(Ptr world,int slot,Ptr key){
    if(running)try{
        std::lock_guard lock(guard);
        if(!normalShop() && world==rt.site && rt.g.host){
            auto k=keyOf(key);
            if(rt.g.items.count(k)){
                Id buyer=slot?identity(world,slot):rt.g.self;
                if(!permitted(world) || !buyer || !maySpawn(*rt.g.book,rt.g.items,buyer,k,rt.permit))
                    return "Only the buyer can spawn this equipment";
            }
        }
    }catch(...){return "The map shop is unavailable";}
    return oldCheck(world,slot,key);
}
static int nativeDeliver(Ptr world,int slot,const Str* key){
    __try{return code<Deliver>(layout.deliver)(world,slot,Ptr(key),0,0);}
    __except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
static bool deliver(int slot,const Record& r){
    if(!permitted(rt.site) || !rt.g.host || (slot && identity(rt.site,slot)!=r.user))return false;
    Str arg{r.key,strlen(r.key),{}};
    rt.permit=r.request;
    int n=nativeDeliver(rt.site,slot,&arg);
    rt.permit=0;
    return n>=0;
}
struct Prices {
    // Only the board's getter sees these rows. The underlying game catalog,
    // its allocator and other consumers keep the original prices and range.
    BoardData data;
    Vec visible{};
    Groups* previousGroups=boardGroups;
    Vec* previous=boardOffers;
    double* account=nullptr;double before=0;
    void restore(){
        boardOffers=previous;boardGroups=previousGroups;
        if(account){copy(account,&before,sizeof before);account=nullptr;}
    }
    ~Prices(){restore();}
    bool set(Ptr world){
        auto& g=rt.g;auto& b=*g.book;
        if(!g.armed() || !catalog(g.items,&data) || data.rows.empty())return false;
        auto& rows=data.rows;
        rt.shown.clear();
        size_t count=0;
        for(auto &row:rows){
            auto key=bounded(row.key.data,row.key.len);
            auto it=g.items.find(key);
            if(it==g.items.end())return false;
            Cash cost=b.price(it->second);
            // A missing host quote or a deliberate zero never reaches SHOP.
            // Keep prior unlocks and F2 configuration independent of sale status.
            if(cost<=0 || !g.ready()){data.groups.erase(key);continue;}
            rt.shown.emplace(key,cost);
            row.cost=float(cost/100.0);
            rows[count++]=row;
        }
        rows.resize(count);
        if(rows.empty())return false;
        // The Forward Station filters these private rows by category in order.
        // Keep the catalog order on ties. Two different cent prices can round
        // to the same float on expensive machines, so compare the quotes too.
        std::stable_sort(rows.begin(),rows.end(),[](const NativeOffer& a,const NativeOffer& b){
            if(a.cost!=b.cost)return a.cost<b.cost;
            return rt.shown.at(a.key.data)<rt.shown.at(b.key.data);
        });
        auto p=world+layout.credits;
        if(!copy(&before,(const void*)p,sizeof before) || !std::isfinite(before))return false;
        account=(double*)p;
        double balance=g.ready()?double(b.balance(g.self))/100.0:-1;
        if(balance>=0)balance=std::max(balance,double(float(balance)));
        if(!copy(account,&balance,sizeof balance))return false;
        auto end=Ptr(rows.data()+rows.size());
        visible={Ptr(rows.data()),end,end};
        boardGroups=&data.groups;boardOffers=&visible;
        return true;
    }
};
// The native board can refresh the registry between entering the trailer
// and fetching the grid. Recheck at the getter, before even the first native
// (inlined) selection lookup. Compact only private, trivially copyable rows.
static const Vec* shopOffers(){
    if(!running)return oldOffers();
    if(normalShop())return nativeFrame?nativeFrame->get():&noOffers;
    if(!boardOffers || !boardGroups)return &noOffers;
    try{
        SpanRows now{};
        if(!registryNow(&now)){rt.shown.clear();return &noOffers;}
        Groups current;
        for(size_t i=0;i<now.n;i++){
            auto r=read<Registry>(now.rows+layout.registryStride*i);
            if(r.type<=3)current.emplace(text(r.key,128),r.type);
        }
        auto rows=reinterpret_cast<NativeOffer*>(boardOffers->start);
        size_t n=(boardOffers->end-boardOffers->start)/sizeof(NativeOffer),kept=0;
        for(size_t i=0;i<n;i++){
            auto &r=rows[i];string key(r.key.data,r.key.len);
            auto found=current.find(key);
            auto it=rt.g.items.find(key);
            if(found==current.end() || it==rt.g.items.end() || Category(found->second)!=it->second.group){
                if(it!=rt.g.items.end())it->second.available=false;
                rt.shown.erase(key);boardGroups->erase(key);
                if(rt.skipped.insert(key).second)api->Log(mod,"SHOP skipped '%s' after station list changed.",key.c_str());
                continue;
            }
            if(kept!=i)rows[kept]=r;
            ++kept;
        }
        boardOffers->end=boardOffers->start+kept*sizeof(NativeOffer);
        return kept?boardOffers:&noOffers;
    }catch(...){rt.shown.clear();return &noOffers;}
}
static int board(Ptr renderer,Ptr world,Ptr menu,unsigned mode){
    if(!running)return oldBoard(renderer,world,menu,mode);
    std::lock_guard lock(guard);
    Prices prices;
    bool prepared=false;
    try{
        if(ensure(world))prepared=prices.set(world);
    }catch(...){rt.g.failure=true;}
    if(normalShop()){
        rt.atBoard=0;rt.shown.clear();
        NativeShopScope native;
        return oldBoard(renderer,world,menu,mode);
    }
    rt.atBoard=GetTickCount64();rt.renderer=renderer;
    if(!prepared){prices.restore();boardOffers=nullptr;boardGroups=nullptr;rt.shown.clear();}
    return oldBoard(renderer,world,menu,mode);
}
static bool buy(Ptr world,Ptr raw){
    if(!running)return oldBuy(world,raw);
    std::lock_guard lock(guard);
    if(normalShop())return oldBuy(world,raw);
    try{
        auto k=keyOf(raw);
        if(!permitted(world) || !rt.shown.count(k) || !rt.g.items.count(k)){
            api->Toast("Money Matters is waiting for the map shop.");return false;
        }
        rt.g.buy(k,rt.shown.at(k));
        api->Log(mod,"Purchase requested for %s in slot %d.",k.c_str(),rt.g.local);
    }catch(...){api->Toast("Money Matters could not submit the purchase.");}
    // The stock success path would flush the global player profile.
    return false;
}
static bool sendFrame(Ptr conn,const Message& m){
    __try{
        auto v=read<Ptr>(conn);
        if(!v || !layout.sendSlot)return false;
        auto fn=read<Send>(v+layout.sendSlot);
        if(!fn)return false;
        fn(conn,0,&m,m.size());return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool receive(Ptr net,Ptr world,Ptr peer,const Vec* packet){
    Vec v=read<Vec>(Ptr(packet));
    if(!v.start || v.end<v.start || v.end-v.start<8 || read<Id>(v.start)!=read<Id>(Ptr(prefix)))return false;
    size_t n=v.end-v.start;
    if(n>sizeof(Message) || n<offsetof(Message,rows))return true;
    Message m;
    if(!copy(&m,(const void*)v.start,n) || !m.valid(n))return true;
    std::lock_guard lock(guard);
    if(!rt.initialized || rt.site!=world || !net || !peer)return true;
    auto &g=rt.g;g.current=GetTickCount64();
    int slot=read<int>(peer+layout.peerSlot);
    if(slot<0 || slot>=layout.playerSlots || slot==g.local || bool(read<uint8_t>(net+layout.host))!=g.host)return true;
    if(g.host){
        Id id=identity(world,slot);
        if(!id || !slot || id==g.self || read<uint8_t>(peer+layout.peerClosed) || g.current-rt.rate[slot]<35)return true;
        auto connection=read<Ptr>(peer);
        if(!connection)return true;
        auto& remote=g.peers[slot];
        if(remote.source && (remote.source!=peer || remote.connection!=connection || remote.id!=id)){
            if(m.type!=Hello)return true;
            remote={};
        }
        rt.rate[slot]=g.current;g.online[slot]=id;
        bool known=g.confirmed(slot);
        auto before=g.peers[slot].received;
        auto knownMode=g.peers[slot].modeAck;
        g.fromGuest(slot,id,m);
        if(m.type==Hello && remote.id==id && remote.nonce==m.nonce && remote.version==m.version){
            if(!remote.source)eventLog("VERSION_HELLO slot=%d steam=%llu host=%s guest=%s",
                slot,(unsigned long long)id,g.version.text().c_str(),m.version.text().c_str());
            remote.source=peer;remote.connection=connection;
        }
        if(g.incompatible(remote))g.online[slot]=0;
        if(m.type==TipReport && g.reports[slot].at==g.current && g.reports[slot].driver==id &&
           g.reports[slot].key==m.key)
            eventLog("RESCUE_REPORT_RX slot=%d steam=%llu vehicle=%s",slot,(unsigned long long)id,m.key);
        if(m.type==AcceptRecovery && g.peers[slot].id==id && g.peers[slot].nonce==m.nonce)
            eventLog("RECOVERY_REQUEST_RX slot=%d steam=%llu vehicle=%s incident=%u action=%s",slot,(unsigned long long)id,m.key,m.total,m.name);
        if(g.modeConfirmed(slot) && knownMode!=g.peers[slot].modeAck)
            eventLog("SYSTEM_ACK slot=%d steam=%llu revision=%u armed=%d",slot,(unsigned long long)id,
                     g.peers[slot].modeAck,int(g.armed()));
        if(g.peers[slot].received>before)
            eventLog("SYNC_ACK slot=%d steam=%llu applied_through=%u",slot,(unsigned long long)id,g.peers[slot].received);
        if(!known && g.confirmed(slot))eventLog("F10 ACK guest slot %d revision %u %s",slot,g.book->spawnerSerial,
                                               g.book->disableSpawner?"blocked":"allowed");
        if(!known && g.confirmed(slot))
            api->Log(mod,"F10 ACK guest slot %d revision %u %s",slot,g.book->spawnerSerial,
                     g.book->disableSpawner?"blocked":"allowed");
    }else if(slot==0){
        const int priorMode=g.advertisedMode;
        bool pending=g.mismatch();
        g.fromHost(m);
        if(!pending && g.mismatch())eventLog("VERSION_MISMATCH host=%s guest=%s",
            g.hostVersion.text().c_str(),g.version.text().c_str());
        if(priorMode!=g.advertisedMode && g.advertisedMode>=0)
            api->Log(mod,"Guest slot %d: host confirmed %s.",g.local,g.armed()?"Money Matters":"normal play");
        syncWallet(world);
    }
    return true;
}
template<int N>static void rx(Ptr net,Ptr world,Ptr peer,const Vec* packet){
    if(running)try{if(receive(net,world,peer,packet))return;}catch(...){return;}
    oldRx[N](net,world,peer,packet);
}
// Never call the game while its receive loop is walking the peer vector.
// This is the game's Kick action. A true fourth argument would be a ban.
static bool nativeKick(Ptr net,Ptr world,int slot){
    __try{
        using Kick=bool(*)(Ptr,Ptr,int,bool);
        return code<Kick>(layout.kickPlayer)(net,world,slot,false);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void removeAcknowledged(Ptr net,Ptr world,int slot){
    auto& g=rt.g;
    if(slot<=0 || slot>=layout.playerSlots || !rt.multiplayerHost || rt.wallet.ending ||
       rt.site!=world || !rt.playing || !g.host || g.local!=0 || !read<uint8_t>(net+layout.host) ||
       !read<uint8_t>(world+layout.netActive) || !read<uint8_t>(world+layout.netHost) ||
       read<int>(world+layout.local)!=0)return;
    auto& p=g.peers[slot];
    int local=-1;
    if(!g.incompatible(p) || !p.noticeSent || !p.acknowledged || p.kickAttempted ||
       !p.source || !p.connection || !p.challenge || !p.nonce || !api->Session(&local) || local!=0 ||
       p.id==g.self || p.id!=identity(world,slot) || p.id!=rt.roster[slot])return;
    // The native action selects by slot alone. Require a unique live peer
    // with the original connection immediately before entering that routine.
    auto a=read<Ptr>(net+layout.peerList),b=read<Ptr>(net+layout.peerList+8);
    if(!a || b<=a || (b-a)%8 || b-a>512)return;
    bool found=false;
    for(Ptr off=a;off<b;off+=8){
        Ptr peer=read<Ptr>(off);
        if(!peer)return;
        if(read<int>(peer+layout.peerSlot)!=slot)continue;
        if(found || peer!=p.source || read<Ptr>(peer)!=p.connection || read<uint8_t>(peer+layout.peerClosed))return;
        found=true;
    }
    if(!found)return;
    p.kickAttempted=true;
    const auto id=p.id;
    bool kicked=layout.kickPlayer && nativeKick(net,world,slot);
    eventLog("VERSION_OK slot=%d steam=%llu kick=%s",slot,(unsigned long long)id,kicked?"sent":"unavailable");
    if(!kicked){
        auto text=string("Money Matters version mismatch. Please kick the guest in slot ")+std::to_string(slot)+" manually.";
        api->Toast(text.c_str());
    }
}
static void transmit(Ptr net,Ptr world){
    std::lock_guard lock(guard);
    if(!net || !rt.initialized || rt.site!=world)return;
    auto &g=rt.g;g.current=GetTickCount64();
    if(bool(read<uint8_t>(net+layout.host))!=g.host)return;
    Ptr a=read<Ptr>(net+layout.peerList),b=read<Ptr>(net+layout.peerList+8);
    if(b<a || (b-a)%8 || b-a>512 || (!a && b))return;
    std::array<Id,slots> active{};active[g.local]=g.self;
    int removeSlot=0;
    for(Ptr off=a;off<b;off+=8){
        Ptr peer=read<Ptr>(off);if(!peer)continue;
        int i=read<int>(peer+layout.peerSlot);
        if(i<0 || i>=layout.playerSlots || i==g.local || read<uint8_t>(peer+layout.peerClosed))continue;
        Ptr conn=read<Ptr>(peer);if(!conn)continue;
        Message m;
        if(g.host){
            Id id=identity(world,i);
            if(!id || id==g.self || active[i])continue;
            active[i]=id;g.online[i]=id;
            if(rt.roster[i]!=id){
                eventLog("CONNECTED slot=%d steam=%llu",i,(unsigned long long)id);
                if(g.peers[i].id!=id)g.peers[i]={};
                rt.retryName[i]=0;
            }
            auto& remote=g.peers[i];
            if(remote.source && (remote.source!=peer || remote.connection!=conn || remote.id!=id))remote={};
            if(g.incompatible(remote) && remote.acknowledged && !remote.kickAttempted && !removeSlot)
                removeSlot=i;
            // Only query the host's Steam cache for unresolved connections.
            // A guest's own current display name takes precedence.
            if(remote.id==id && remote.version==g.version && g.current>=rt.retryName[i]){
                auto account=g.book->people.find(id);
                if((account==g.book->people.end() || placeholder(account->second.name)) && !g.pendingEvent(Join,id))
                    g.identify(id,steam.name(id));
                rt.retryName[i]=g.current+5000;
            }
            if(g.forGuest(i,m)){
                bool ok=sendFrame(conn,m);
                g.dispatched(i,m,ok);
                for(unsigned j=0;j<m.count;j++)if(m.rows[j].kind==SystemMode)
                    eventLog("SYSTEM_TX slot=%d steam=%llu revision=%u armed=%d %s",i,(unsigned long long)id,
                             m.rows[j].serial,int(m.rows[j].money),ok?"submitted":"send_failed");
                if(m.count)eventLog("SYNC_TX slot=%d steam=%llu first=%u last=%u %s",i,(unsigned long long)id,
                                    m.cursor+1,m.cursor+m.count,ok?"submitted":"send_failed");
                for(unsigned j=0;j<m.count;j++)if(m.rows[j].kind==Spawner)
                    eventLog("F10 TX guest slot %d revision %u %s (%s)",i,m.rows[j].serial,
                             m.rows[j].money?"block":"allow",ok?"submitted":"send failed");
                for(unsigned j=0;j<m.count;j++)if(m.rows[j].kind==Spawner)
                    api->Log(mod,"F10 TX guest slot %d revision %u %s (%s)",i,m.rows[j].serial,
                             m.rows[j].money?"block":"allow",ok?"submitted":"send failed");
            }
        }else if(!i && g.forHost(m)){
            bool ok=sendFrame(conn,m);
            if(m.type==AcceptRecovery)eventLog("RECOVERY_REQUEST_TX vehicle=%s incident=%u action=%s %s",m.key,m.total,m.name,ok?"submitted":"send_failed");
            if(m.type==TipReport)eventLog("RESCUE_REPORT_TX vehicle=%s %s",m.key,ok?"submitted":"send_failed");
        }
    }
    if(g.host){
        for(int i=1;i<slots;i++){
            if(rt.roster[i] && rt.roster[i]!=active[i])eventLog("DISCONNECTED slot=%d steam=%llu",i,(unsigned long long)rt.roster[i]);
            if(!active[i])g.peers[i]={};
        }
        g.online=rt.roster=active;
        for(int i=1;i<layout.playerSlots;i++)if(g.incompatible(g.peers[i]))g.online[i]=0;
        if(removeSlot)removeAcknowledged(net,world,removeSlot);
    }
}
template<int N>static void pump(Ptr net,Ptr world){
    oldPump[N](net,world);
    if(running)try{transmit(net,world);}catch(...){}
}
static bool rowsOf(const Vec& v,size_t stride,size_t n){
    return stride && v.start && v.end>=v.start && v.cap>=v.end && (v.end-v.start)%stride==0 &&
        (v.end-v.start)/stride>=n && (v.end-v.start)/stride<=65536;
}
struct Axis {float x,y,z,padding;};
static bool chassisUp(Ptr machine,double& y,GroundPoint* location=nullptr){
    const Ptr table=read<Ptr>(machine);
    if(table<=Ptr(api->game) || table-Ptr(api->game)>UINT32_MAX)return false;
    for(size_t k=0;k<layout.baseCount;k++){
        const auto& b=layout.bases[k];
        if(b.table!=table-Ptr(api->game))continue;
        Ptr body=machine;
        if(b.bodies){
            const Ptr spec=read<Ptr>(machine+b.spec);
            const auto bodies=read<Vec>(machine+b.bodies);
            if(!spec)return false;
            auto articulated=read<uint8_t>(spec+b.articulated);
            if(articulated>1)return false;
            int root=articulated?read<int>(spec+b.index):0;
            if(root<0 || root>4096 || !rowsOf(bodies,b.stride,size_t(root)+1))return false;
            body=bodies.start+size_t(root)*b.stride;
        }
        const Axis up=read<Axis>(body+b.up);
        const float norm=up.x*up.x+up.y*up.y+up.z*up.z;
        if(!std::isfinite(norm) || norm<.98f || norm>1.02f)return false;
        if(location && b.position){
            struct Position {double x,y,z;};
            Position p{};
            if(copy(&p,(const void*)(body+b.position),sizeof p) && std::isfinite(p.x) &&
               std::isfinite(p.z) && std::abs(p.x)<1e7 && std::abs(p.z)<1e7)*location={p.x,p.z,true};
        }
        y=up.y/std::sqrt(norm);return true;
    }
    return false;
}
// Mirror the engine-flooded test in both the game's respawn hint and
// its machine telemetry. The engine being switched off is insufficient.
static void conditionOf(Ptr m,const Vec& inputs,size_t index,bool driven,Condition& state){
    state.engineKnown=false;
    if(layout.engine){
        uint8_t mode;int8_t probes;float warm;
        if(copy(&mode,(const void*)(m+layout.engine),sizeof mode) &&
           copy(&probes,(const void*)(m+layout.engineProbes),sizeof probes) &&
           copy(&warm,(const void*)(m+layout.engineWarm),sizeof warm) && std::isfinite(warm)){
            state.engineKnown=true;state.flooded=!mode && probes>0 && warm<=0;
        }
    }
    if(!driven || !state.point.valid || !layout.drivingInputs || !layout.parkReleased ||
       read<uint8_t>(m+layout.parkReleased)!=1 || !rowsOf(inputs,layout.inputStride,index+1))return;
    // The game's resolved per-vehicle axes work across key bindings,
    // pedals and tracked machines. A pivot turn has opposite track signs.
    float axis[14]{};
    if(!copy(axis,(const void*)(inputs.start+layout.inputStride*index),sizeof axis))return;
    for(int k:{0,4,5,12,13})if(!std::isfinite(axis[k]) || std::abs(axis[k])>1.01f)return;
    if(std::abs(axis[4])>.1f || std::abs(axis[5])>.1f)return;
    bool tracks=std::abs(axis[12])>.1f || std::abs(axis[13])>.1f;
    state.driving=tracks?axis[12]*axis[13]>0 && std::abs(axis[12]+axis[13])>=1.f:std::abs(axis[0])>=.5f;
}
// The game names individual machines with a numeric suffix. Prefer an
// exact catalog ID, then remove just that instance suffix.
static const Item* vehicleType(const Session& g,const string& instance){
    auto found=g.items.find(instance);
    if(found==g.items.end()){
        auto n=instance.rfind('_');
        if(n!=string::npos && n+1<instance.size() && instance.find_first_not_of("0123456789",n+1)==string::npos)
            found=g.items.find(instance.substr(0,n));
    }
    return found!=g.items.end() && found->second.group==Category::Vehicles?&found->second:nullptr;
}
static bool controllingVehicle(Ptr world){
    return layout.controlledIndex && layout.controlledKind && layout.vehicleKind &&
        read<U>(world+layout.controlledKind)==layout.vehicleKind;
}
static void monitorVehicles(Ptr world){
    auto& g=rt.g;
    if(!g.accepting() || !g.ready() || !layout.machines)return;
    auto& watch=rt.watch;
    if(!g.rescueSupported || !g.rescueActive() || g.current<rt.nextRescue)return;
    rt.nextRescue=g.current+250;
    if(watch.revision!=g.book->rescueRevision || watch.epoch!=g.epoch){
        rt.missing.clear();rt.watched.clear();rt.nextRoster=0;rt.reporting={};rt.reportAfter={};
    }
    watch.resetIfNeeded(g);
    auto list=read<Vec>(world+layout.machines);
    if(!rowsOf(list,sizeof(Ptr),1))return;
    size_t n=(list.end-list.start)/sizeof(Ptr);
    const auto sims=read<Vec>(world+layout.simulators);
    const auto seated=layout.occupied?read<Vec>(world+layout.occupied):Vec{};
    const bool remote=g.host && rowsOf(sims,sizeof(int),n) && rowsOf(seated,1,n);
    const auto inputs=layout.drivingInputs?read<Vec>(world+layout.drivingInputs):Vec{};
    const Ptr current=api->Controlled?api->Controlled(world):0;
    const int driven=controllingVehicle(world)?read<int>(world+layout.controlledIndex):-1;
    const bool indexed=driven>=0 && size_t(driven)<n;
    // Only resolve names for a seated vehicle or an existing timer. A
    // one-second sweep rematches incidents after a save reload or reindex.
    bool sweep=g.host && !g.book->incidents.empty() && g.current>=rt.nextRoster;
    if(sweep)rt.nextRoster=g.current+1000;
    std::set<Ptr> watched;
    for(size_t i=0;i<n;i++){
        Ptr m=read<Ptr>(list.start+sizeof(Ptr)*i);
        if(!m)continue;
        const int simulator=remote?read<int>(sims.start+4*i):-1;
        bool local=indexed?i==size_t(driven):m==current;
        int seat=local?g.local:(simulator>0 && simulator<layout.playerSlots && read<uint8_t>(seated.start+i)==1?simulator:-1);
        if(seat<0 && !sweep && !rt.watched.count(m))continue;
        auto instance=keyOf(m+8);
        if(instance.empty())continue;
        auto type=vehicleType(g,instance);
        // A map can assign an instance name unrelated to any shop ID.
        // Confirm an actual seat before tracking such a vehicle. A walker
        // also appears in Controlled(), so that pointer alone is insufficient.
        if(!type && !(local && indexed) && !(seat>0 && seat!=g.local) &&
           !watch.vehicles.count(instance) && !g.book->incidents.count(instance))continue;
        if(seat<0 && !g.book->incidents.count(instance)){
            auto seen=watch.vehicles.find(instance);
            if(seen==watch.vehicles.end() || g.current-seen->second.drivenAt>2500)continue;
        }
        watched.insert(m);
        rt.missing.erase(instance);
        Id driver=seat<0?0:seat==g.local?g.self:identity(world,seat);
        if(seat>=0 && (!driver || g.online[seat]!=driver))continue;
        Condition state;double y=0;
        bool pose=chassisUp(m,y,&state.point);
        if(pose)conditionOf(m,inputs,i,driver!=0,state);
        double kg=0;
        if(g.host){
            const auto& model=type?type->key:instance;
            auto q=g.automatic.find(model);
            kg=q!=g.automatic.end()?q->second.spec.kg:valuation::estimate(model).kg;
        }
        if(seat>=0 && rt.reporting[seat]!=m && g.current>=rt.reportAfter[seat]){
            rt.reporting[seat]=m;rt.reportAfter[seat]=g.current+2000;
            eventLog("RESCUE_WATCH slot=%d steam=%llu vehicle=%s pose=%s up=%.3f engine=%s position=%s kg=%.0f",
                seat,(unsigned long long)driver,instance.c_str(),pose?"ok":"unknown",y,
                !state.engineKnown?"unknown":state.flooded?"flooded":"ok",state.point.valid?"ok":"unknown",kg);
        }
        if(!pose)continue;
        watch.observe(g,instance,y,seat,driver,kg,state);
    }
    rt.watched.swap(watched);watch.sweep(g);
    if(!g.rescueActive() || g.book->incidents.empty())rt.missing.clear();
    if(sweep)for(auto& [key,tip]:g.book->incidents){
        if(auto p=watch.vehicles.find(key);p!=watch.vehicles.end() && p->second.observed==g.current)continue;
        // A removed vehicle no longer has a chassis to inspect. Never
        // bill on a missing reading. Wait through temporary reloads.
        auto [it,fresh]=rt.missing.try_emplace(key,g.current);
        if(!fresh && g.current-it->second>=10000 && !g.pendingEvent(Recovered,tip.user,key)){
            Record r;r.kind=Recovered;r.user=tip.user;put(r.key,key);
            if(g.enqueue(r))rt.missing.erase(it);
        }
    }
}

// Defer the game's own action until a committed charge returns from the
// host. Keep copies of the station strings, never pointers into the UI.
static int stationIndex(Ptr world,const StationCommand& cmd){
    using Find=int(*)(Ptr,int,const Str*);
    __try{
        return code<Find>(cmd.flags[4]?layout.siteIndex:layout.personalIndex)(world,rt.g.local,&cmd.model);
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
static string vehicleKey(Ptr world,int index){
    auto v=read<Vec>(world+layout.machines);
    if(index<0 || !rowsOf(v,sizeof(Ptr),size_t(index)+1))return {};
    Ptr machine=read<Ptr>(v.start+sizeof(Ptr)*size_t(index));
    return machine?keyOf(machine+8):string{};
}
static bool holdRecovery(Ptr world,RecoveryCommand cmd){
    auto& g=rt.g;
    if(g.recovery.serial || !rt.waitingVehicle.empty())return true;
    string key=vehicleKey(world,cmd.index);
    if(key.empty())return false;
    g.current=GetTickCount64();
    // Cover a reset attempted between samples or while the first event
    // is being written. Unrelated vehicles are always left alone.
    if(g.ready()){rt.nextRescue=0;monitorVehicles(world);}
    auto it=g.book->incidents.find(key);
    if(it==g.book->incidents.end()){
        const auto& hint=g.reports[g.local];
        bool saving=false;
        for(Id id:g.online)if(id && g.pendingEvent(Overturn,id,key)){saving=true;break;}
        if(!saving && (g.host || hint.key!=key || g.current-hint.at>2500))return false;
        rt.waitingVehicle=key;rt.waitingEpoch=g.epoch;rt.waitUntil=g.current+3500;
        rt.command=std::move(cmd);
        api->Toast("Checking the rescue timer with the host.");
        return true;
    }
    if(it->second.kind!=Overturn)return false;
    if(!g.ready() || g.pendingSetting(RescueRule)){
        api->Toast("Waiting for the host to verify recovery.");return true;
    }
    bool despawn=cmd.path==2 && !cmd.flags[0];
    rt.command=std::move(cmd);
    g.recovery={key,it->second.serial,g.epoch,0,0,despawn,false};
    eventLog("RECOVERY_PROMPT incident=%u vehicle=%s action=%s",it->second.serial,key.c_str(),g.recovery.verb());
    return true;
}
static void orderVehicle(Ptr world,Ptr input){
    if(running && input)try{
        std::lock_guard lock(guard);
        if(rt.site==world && rt.g.rescueActive() && !read<uint8_t>(world+layout.orderBusy)){
            auto cmd=read<StationCommand>(input);
            RecoveryCommand deferred;
            deferred.path=2;deferred.index=stationIndex(world,cmd);
            if(deferred.index>=0){
                deferred.model=keyOf(input);deferred.part=keyOf(input+sizeof(Str));
                if(deferred.model.size()!=cmd.model.len || deferred.part.size()!=cmd.part.len){
                    api->Toast("Could not verify the selected vehicle.");return;
                }
                memcpy(deferred.flags,cmd.flags,sizeof cmd.flags);
                if(holdRecovery(world,std::move(deferred)))return;
            }
        }
    }catch(...){api->Toast("Could not verify the vehicle recovery.");return;}
    oldOrder(world,input);
}
template<int N>static bool resetVehicle(Ptr world,Ptr index,int a,int b){
    if(running && index<=0x7fffffff)try{
        std::lock_guard lock(guard);
        if(rt.site==world && rt.g.rescueActive()){
            RecoveryCommand cmd;cmd.path=N;cmd.index=int(index);cmd.a=a;cmd.b=b;
            if(holdRecovery(world,std::move(cmd)))return false;
        }
    }catch(...){api->Toast("Could not verify the vehicle recovery.");return false;}
    return oldReset[N](world,index,a,b);
}
static bool sameTarget(Ptr world,const RecoveryCommand& c,const string& key){
    if(key.empty() || vehicleKey(world,c.index)!=key)return false;
    if(c.path==2)return !read<uint8_t>(world+layout.orderBusy) && stationIndex(world,c.station())==c.index;
    if(c.path==1)return true;
    return controllingVehicle(world) && read<int>(world+layout.controlledIndex)==c.index;
}
static void abandonCab(){
    rt.cab={};rt.g.recovery={};rt.waitingVehicle.clear();
}
// Return codes from the native menu loop: 0 stays open, 1 confirms,
// 2 cancels. Game-over mode (3) and on-foot actions keep the stock UI.
static int vehicleDialog(int mode,int forward,int blocked,int shortcut,double fee){
    if(running)try{
        std::lock_guard lock(guard);
        auto world=rt.site;auto& g=rt.g;auto& cab=rt.cab;
        bool inCab=world && rt.initialized && mode!=3 && controllingVehicle(world);
        int index=inCab?read<int>(world+layout.controlledIndex):-1;
        if(!cab.key.empty()){
            if(!inCab || index!=cab.index || g.epoch!=cab.epoch ||
               vehicleKey(world,index)!=cab.key || !g.rescueActive() || g.failure){
                abandonCab();
                if(mode!=3)return 2;
            }else{
                cab.seen=rt.frameNumber;
                if(g.recovery.serial || !rt.waitingVehicle.empty())return 0;
                auto tip=g.book->incidents.find(cab.key);
                bool release=cab.paid && g.ready() && tip!=g.book->incidents.end() &&
                    tip->second.serial==cab.paid && tip->second.kind==Penalty && tip->second.user==g.self;
                eventLog("RESPAWN_DIALOG vehicle=%s result=%s",cab.key.c_str(),release?"confirmed":"canceled");
                cab={};return release?1:2;
            }
        }
        if(index>=0 && g.rescueActive()){
            if(g.recovery.serial || !rt.waitingVehicle.empty())return 2;
            RecoveryCommand cmd;cmd.index=index;
            if(holdRecovery(world,std::move(cmd))){
                if(!g.recovery.serial && rt.waitingVehicle.empty())return 2;
                cab.key=g.recovery.serial?g.recovery.key:rt.waitingVehicle;
                cab.index=index;cab.epoch=g.epoch;cab.seen=rt.frameNumber;
                eventLog("RESPAWN_DIALOG vehicle=%s result=replaced mode=%d",cab.key.c_str(),mode);
                return 0;
            }
        }
    }catch(...){abandonCab();api->Toast("Could not verify vehicle recovery.");return 2;}
    return oldDialog(mode,forward,blocked,shortcut,fee);
}
static void resumeRecovery(Ptr world){
    auto& g=rt.g;auto& dialog=g.recovery;
    if(!rt.waitingVehicle.empty()){
        if(g.failure || g.epoch!=rt.waitingEpoch || !g.rescueActive() || g.current>=rt.waitUntil ||
           vehicleKey(world,rt.command.index)!=rt.waitingVehicle){
            rt.waitingVehicle.clear();
            api->Toast("Recovery canceled. No matching rescue timer.");
        }else if(g.book->incidents.count(rt.waitingVehicle)){
            auto key=std::move(rt.waitingVehicle);rt.waitingVehicle.clear();
            if(!sameTarget(world,rt.command,key) || !holdRecovery(world,rt.command))
                api->Toast("Rescue status changed. Try again.");
        }
    }
    if(!dialog.serial)return;
    auto tip=g.incident();
    if(!tip || g.failure || (dialog.submitted && g.current-dialog.submitted>=8000) ||
       (tip->kind==Overturn && g.pendingEvent(Recovered,tip->user,dialog.key)) ||
       !sameTarget(world,rt.command,dialog.key)){
        if(dialog.submitted)api->Toast("Recovery stopped. Check your balance before retrying.");
        else api->Toast("Recovery canceled. Vehicle or rescue status changed.");
        dialog={};return;
    }
    if(tip->kind!=Penalty || !g.ready())return;
    bool resume=dialog.submitted && tip->user==g.self;
    eventLog("RECOVERY_SETTLED incident=%u vehicle=%s action=%s resume=%d",dialog.serial,dialog.key.c_str(),dialog.verb(),int(resume));
    if(resume && !rt.cab.key.empty()){
        rt.cab.paid=dialog.serial;dialog={};return;
    }
    dialog={};
    if(!resume){api->Toast("Rescue timer ended. The driver was charged once.");return;}
    auto c=std::move(rt.command);
    if(c.path==2){
        auto input=c.station();
        oldOrder(world,Ptr(&input));
    }else if(!oldReset[c.path](world,Ptr(c.index),c.a,c.b)){
        api->Toast("The game declined the reset. Retry without another recovery fee.");
    }
}
static void process(Ptr world){
    if(!ensure(world))return;
    auto &g=rt.g;
    filterSiteEquipment(world);
    monitorVehicles(world);
    if(!g.host){accountUpdates(world);return;}
    // Two cumulative counters track the local share of job and material payments.
    double jobs=0,sales=0;
    if(copy(&jobs,(const void*)(world+layout.jobIncome),sizeof jobs) &&
       copy(&sales,(const void*)(world+layout.salesIncome),sizeof sales) &&
       std::isfinite(jobs+sales) && jobs>=0 && sales>=0 && jobs+sales<1e11){
        Cash total=llround((jobs+sales)*100);
        if(g.accepting() && rt.nativeEarned>=0 && total>rt.nativeEarned && g.loaded && !g.failure){
            // Only the host scales fresh native income. Journal entries
            // are final cents, including for guest replay and reconnection.
            const Cash tenths=(total-rt.nativeEarned)*g.book->fundingTenths+rt.earnRemainder;
            rt.earnRemainder=int(tenths%10);
            for(Id id:g.online)if(id && g.book->people.count(id)){
                Record r;r.kind=Earn;r.user=id;r.money=tenths/10;
                if(!g.enqueue(r)){g.fault();break;}
            }
        }
        if(!g.accepting() || total<rt.nativeEarned)rt.earnRemainder=5;
        rt.nativeEarned=g.accepting()?total:-1;
    }
    bool failed=g.failure;
    updateObjectives(world);
    g.advance(deliver);
    accountUpdates(world);latePrices(g);
    if(!failed && g.failure)eventLog("LEDGER_ERROR purchases_paused");
    if(!failed && g.failure)api->Log(mod,"Ledger I/O or integrity error. Purchases stopped. Check the sidecar next to the host save.");
}
static void tick(Ptr world){
    if(!running)return;
    try{std::lock_guard lock(guard);process(world);}catch(...){rt.g.fault();}
}
static bool bindUI(MLImGui& ctx);
static void mouseForMenu(bool on){
    if(rt.mouse==on)return;
    api->FreeMouse(mod,on);rt.mouse=on;
    if(on)return;
    // A text field may still own input when the menu closes by hotkey.
    // Only drop focus for our own host controls, never another mod or SHOP.
    rt.view.focus.clear();
    MLImGui ctx{};
    if(!bindUI(ctx))return;
    auto& gui=*ImGui::GetCurrentContext();
    for(auto title:{"DirtTownMoneyMatters##dmm","Money Matters##loading","Shop Rules##dtmm"}){
        auto w=ImGui::FindWindowByName(title);
        if(!w)continue;
        if(gui.ActiveIdWindow && gui.ActiveIdWindow->RootWindow==w)ImGui::ClearActiveID();
        if(gui.NavWindow && gui.NavWindow->RootWindow==w)ImGui::FocusWindow(nullptr);
        if(w->Active)ImGui::SetWindowHiddenAndSkipItemsForCurrentFrame(w);
    }
}
// Mod Loader 4.0.1 runs ML_FRAME immediately before it calls Sheet(). Its
// window is the only entry to all F10 order actions. Claim just that window
// for this frame. The loader keeps a separate mouse hold while its panel
// is open. If it tried to draw last frame, invoke its existing close control.
// No system input events, loader writes or edits to another mod's settings.
static void blockSpawnerSheet(float scale){
    constexpr auto fl=ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoSavedSettings|
        ImGuiWindowFlags_NoDocking|ImGuiWindowFlags_NoFocusOnAppearing|
        ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoInputs;
    auto disp=ImGui::GetIO().DisplaySize;
    float k=std::clamp(scale,.5f,3.f);
    // Keep the usual position if the panel was previously open.
    ImGui::SetNextWindowPos({std::max(0.f,disp.x-540*k),70*k},ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({std::min(500*k,std::max(1.f,disp.x-20)),std::min(640*k,disp.y*.86f)});
    ImGui::Begin("##dtspawner",nullptr,fl);
    auto w=ImGui::GetCurrentWindow();
    auto active=ImGui::GetCurrentContext()->ActiveIdWindow;
    if(active && active->RootWindow==w)ImGui::ClearActiveID();
    ImGui::SetWindowHiddenAndSkipItemsForCurrentFrame(w);
    auto& gui=*ImGui::GetCurrentContext();
    auto close=w->GetID("##close");
    if(gui.NavActivateId==close && gui.NavActivateDownId==close && !gui.ActiveId){
        // Allow the loader to process its close button for this one hidden,
        // non-interactive pass. Its order list is a child of the hidden panel.
        w->SkipItems=false;
    }else if(w->BeginCountPreviousFrame>1 && !gui.ActiveId && !gui.NavNextActivateId){
        ImGui::ActivateItemByID(close);
        gui.NavNextActivateFlags=ImGuiActivateFlags_FromShortcut;
    }
    ImGui::End();
}
static bool bindUI(MLImGui& ctx){
    if(!api->ImGui(&ctx) || !ctx.context || !ctx.alloc || !ctx.free ||
       !ctx.font_regular || !ctx.font_bold || !std::isfinite(ctx.scale) || ctx.scale<=0)return false;
    ImGui::SetAllocatorFunctions(ctx.alloc,ctx.free,ctx.user);
    ImGui::SetCurrentContext((ImGuiContext*)ctx.context);
    return true;
}
static void spawnerFrame(Session& g,bool ready,float scale){
    bool block=!ready || g.blockSpawner();
    if(block)blockSpawnerSheet(scale);
    if(ready && g.appliedFrame(block)){
        eventLog("F10 RX guest slot %d revision %u %s applied",g.local,g.appliedRule,block?"blocked":"allowed");
        api->Log(mod,"F10 RX guest slot %d revision %u %s applied",g.local,g.appliedRule,block?"blocked":"allowed");
    }
}
static void frame(Ptr world){
    try{
        std::lock_guard lock(guard);
        if(dismissVersion){
            MLImGui ctx{};
            if(bindUI(ctx)){
                rt.view.versionSheet(rt.g,ImGui::GetIO().DisplaySize,false);
                dismissVersion=false;
            }
        }
        if(running && !rt.playing)return;
        bool pressed=api->KeyPressed(mod,menuKey)!=0;
        if(!running){
            rt.view.rules=rt.view.admin=false;mouseForMenu(false);
            if(pressed){
                api->Log(mod,"Host menu requested while shop integration is unavailable.");
                api->Toast("Money Matters could not start. Check Mods/modloader.log.");
            }
            return;
        }
        bool host=false;
        bool ready=ensure(world,&host);
        if(dismissWarning || (!ready && rt.view.ruleWarning)){
            rt.view.ruleWarning=false;
            MLImGui ctx{};
            dismissWarning=!bindUI(ctx);
            if(!dismissWarning)rt.view.ruleSheet(rt.g,ImGui::GetIO().DisplaySize);
        }
        if(!ready && !(host && rt.waiting)){
            rt.view.rules=rt.view.admin=false;mouseForMenu(false);
            MLImGui ctx{};
            if(world && rt.site==world && !normalShop() && bindUI(ctx))blockSpawnerSheet(ctx.scale);
            if(pressed){
                api->Log(mod,"Menu waiting for a valid map and player session.");
                api->Toast("Money Matters is waiting for the map and player session.");
            }
            return;
        }
        auto &g=rt.g;
        // Forget a dismissed game dialog even when Escape or a menu
        // transition stopped the native poll before it took a result.
        ++rt.frameNumber;
        if(!rt.cab.key.empty() && rt.frameNumber-rt.cab.seen>2)abandonCab();
        if(pressed && !g.recovery.serial && !g.mismatch()){
            if(host){
                rt.view.rules=false;rt.view.admin=!rt.view.admin;rt.view.focus.clear();
                api->Log(mod,"Host menu %s.",rt.view.admin?(ready?"requested":"waiting for map data"):"closed");
                if(rt.view.admin && ready)catalog(g.items);
            }else{
                rt.view.admin=false;rt.view.rules=!rt.view.rules;
                api->Log(mod,"Guest shop rules %s.",rt.view.rules?"opened":"closed");
            }
        }
        if(!host)rt.view.admin=false;
        bool station=ready && g.armed() && rt.atBoard && g.current-rt.atBoard<130;
        // A script or another plugin can register equipment after map start.
        // Keep the host current even if only a guest opens the trailer.
        if(ready && !station && g.current-rt.refreshed>=1500){
            rt.refreshed=g.current;catalog(g.items);
        }
        if(ready && g.host)updateObjectives(world);
        if(ready && g.host && (!g.loaded || g.io || !g.todo.empty()))g.advance(deliver);
        if(ready)accountUpdates(world);
        if(!g.armed())station=false;
        if(ready && g.host)latePrices(g);
        if(ready && (g.recovery.serial || !rt.waitingVehicle.empty())){
            if(g.host && g.recovery.serial && g.current>=rt.nextRescue)monitorVehicles(world);
            resumeRecovery(world);
        }
        bool prompt=g.versionPrompt();
        bool draw=prompt || g.recovery.serial || rt.view.recoveryPopup || rt.view.ruleWarning || rt.view.admin || rt.view.rules || station || (ready && (rt.view.history || !g.book->incidents.empty()));
        if(draw || !ready || g.blockSpawner()){
            MLImGui ctx{};
            if(!bindUI(ctx)){
                mouseForMenu(false);
                if(pressed && rt.view.admin){
                    api->Log(mod,"Waiting for the loader's ImGui context.");
                    api->Toast("Money Matters is waiting for the game interface.");
                }
                return;
            }
            if(!draw){
                spawnerFrame(g,ready,ctx.scale);
                mouseForMenu(false);
                return;
            }
            if(layout.button && layout.measureButton){
                rt.view.nativeButton=code<ui::View::GameButton>(layout.button);
                rt.view.measureButton=code<ui::View::MeasureButton>(layout.measureButton);
            }
            rt.view.black=(ImFont*)ctx.font_black;
            rt.view.mono=(ImFont*)ctx.font_mono_bold;
            if(!ready)rt.view.loading(rt.waiting,ctx.scale,(ImFont*)ctx.font_regular,(ImFont*)ctx.font_bold);
            else rt.view.frame(g,station,ctx.scale,(ImFont*)ctx.font_regular,(ImFont*)ctx.font_bold,
                shopPictures(rt.renderer));
            spawnerFrame(g,ready,ctx.scale);
            if(rt.view.admin && !rt.mouse)api->Log(mod,"Showing %s.",ready?"host controls":"map loading panel");
        }else spawnerFrame(g,ready,1.f);
        mouseForMenu(rt.view.admin || rt.view.rules || g.recovery.serial || rt.view.versionPopup);
        if(prompt && g.versionAccepted)eventLog("VERSION_OK_CLICK slot=%d dialog=closed",g.local);
    }catch(...){
        bool wasOpen=rt.view.admin || rt.view.rules;
        rt.view.rules=rt.view.admin=false;mouseForMenu(false);
        if(wasOpen){
            api->Log(mod,"Exception while opening host controls.");
            api->Toast("Money Matters could not draw the host menu.");
        }
    }
}
template<class F>static bool install(Call q,F hook,F &previous){
    return q.at && q.to && api->HookCall(mod,q.at,q.to,(void*)hook,(void**)&previous) && previous;
}
template<size_t... I>static bool installLookups(std::index_sequence<I...>){
    return (install(layout.lookup[I],lookup<int(I)>,oldLookup[I]) && ...);
}
static void bind(){
    api=MLBind();
    if(!api || api->version<5 || !api->Log)return;
    running=false;walletReady=false;menu::enabled=false;menu::pathsReady=false;menu::ticketReady=false;recoveryActions=false;
    menu::footerReady=menu::visible=false;
    if(!versionOK(api->loader_version) || !api->game || !api->HookCall || !api->Session ||
       !api->Subscribe || !api->ImGui || !api->KeyPressed || !api->FreeMouse || !api->Toast){
        api->Log(mod,"Mod Loader 4.0.1+ with API v5 is required.");return;
    }
    // Keep the shortcut responsive even when a game update blocks the shop.
    if(!api->Subscribe(mod,ML_FRAME,(void*)frame)){
        api->Log(mod,"No frame event. Host menu unavailable.");return;
    }
    char key[64]{};
    if(api->KeyName)api->KeyName(mod,menuKey,key,sizeof key);
    api->Log(mod,"Host controls binding = %s",key[0]?key:"unset");
    Image image;
    auto pe=read<int32_t>(Ptr(api->game)+60);
    if(pe<64 || pe>0x100000 || read<uint16_t>(Ptr(api->game))!=0x5a4d ||
       read<U>(Ptr(api->game)+pe)!=0x4550){
        api->Log(mod,"Unsupported executable header. Money Matters inactive.");return;
    }
    auto size=read<U>(Ptr(api->game)+pe+80);
    if(!image.init(api->game,size,Ptr(api->game)) || !layout.resolve(image)){
        api->Log(mod,"Game %s incompatible at %s (check %d). Original shop unchanged.",api->game_id,layout.area,layout.problem);return;
    }
    menu::binding={};
    if(!menu::binding.rendering(image)){
        api->Log(mod,"Game %s incompatible with ImGui %s or frame layout. No integration installed.",api->game_id,IMGUI_VERSION);return;
    }
    if(!layout.writeOwned || !layout.readCredits || !layout.profileDir || !layout.taskStates){
        api->Log(mod,"Game %s failed preflight: profile protection %d, live jobs %d. No integration installed.",
            api->game_id,int(layout.writeOwned!=0),int(layout.taskStates!=0));return;
    }
    const bool haveMenu=menu::binding.resolvePages(image,layout);
    api->Log(mod,"Checked game %s: task rows %u/%u, payout fields +%X/+%X, roster %d, peer fields +%X/+%X.",
        api->game_id,layout.definitionStride,layout.stateStride,layout.jobIncome,layout.salesIncome,
        layout.playerSlots,layout.peerSlot,layout.peerClosed);
    api->Log(mod,"Rescue monitor: %u chassis layouts, seats %d, spawn records %d, engine %d, drive inputs %d",
        unsigned(layout.baseCount),int(layout.occupied!=0),int(layout.spawnState!=0),int(layout.engine!=0),
        int(layout.drivingInputs && layout.parkReleased));
    api->Log(mod,"Site equipment filter = %s",layout.fleet?"native host send-back":"unavailable, equipment left in place");
    api->Log(mod,"Version mismatch removal = %s",layout.kickPlayer?"verified host kick":"manual host kick required");
    api->Log(mod,"Station button renderer = %s",layout.button?"native":"compatible outline");
    identifyStock(image);
    api->Log(mod,"Identified %u built-in station records, %u bytes per row.",unsigned(stock.size()),layout.registryStride);
    for(const auto& q:layout.lookup)if(q.shared)
        api->Log(mod,"Shared shop lookup +0x%X, asking Mod Loader to verify original +0x%X.",q.at,q.to);
    bool ok=api->Subscribe(mod,ML_TICK,(void*)tick) &&
       install(layout.init,start,oldStart) && install(layout.board,board,oldBoard) &&
       install(layout.classify[0],classify<0>,oldClass[0]) && install(layout.classify[1],classify<1>,oldClass[1]) &&
       install(layout.offers,shopOffers,oldOffers) && install(layout.buy,buy,oldBuy) &&
       install(layout.check,check,oldCheck) && installLookups(std::make_index_sequence<9>{}) &&
       install(layout.list[0],listed<0>,oldList[0]) && install(layout.list[1],listed<1>,oldList[1]) &&
       install(layout.rx[0],rx<0>,oldRx[0]) && install(layout.rx[1],rx<1>,oldRx[1]) &&
       install(layout.pump[0],pump<0>,oldPump[0]) && install(layout.pump[1],pump<1>,oldPump[1]);
    if(ok){
        walletReady=install(layout.moneySave[0],moneySave<0>,originalMoneySave[0]) &&
                    install(layout.moneySave[1],moneySave<1>,originalMoneySave[1]);
        api->Log(mod,"Local balance protection = %s",walletReady?"shop unlocks and credits protected on autosave and exit":"unavailable, profile unchanged");
        if(!walletReady){
            api->Log(mod,"Both native profile save callbacks are required. Money Matters inactive.");return;
        }
        bool clipboard=haveMenu &&
            install(menu::binding.call,menu::registerPage,menu::original) &&
            install(menu::binding.savesCall,menu::savesPage,menu::originalSaves);
        if(clipboard){
            const auto& b=menu::binding;
            menu::footerReady=install(b.footer,menu::finishButtons,menu::originalChannel);
            api->Log(mod,"Money Matters launcher = %s",menu::footerReady?"native button strip":"clipboard tab");
            api->Log(mod,"Saved tasks: %s, object %u, ledger +%X.",b.decodeSave?"verified":"unavailable",b.saveObjectSize,b.ledgerOffset);
            const bool artReady=install(b.logo,menu::logoTexture,menu::originalLogo);
            api->Log(mod,"Configure pictures = %s",artReady?"shop previews":"illustrations");
            menu::ticketReady=install(b.ticket[0],menu::drawTicket<0>,menu::originalTicket[0]) &&
                install(b.ticket[1],menu::drawTicket<1>,menu::originalTicket[1]) &&
                install(b.arrow,menu::drawArrow,menu::originalArrow);
            api->Log(mod,"Job Ticket = %s",menu::ticketReady?"linked to Enable Money Matters":"game default");
            using Controls=contract::MenuControls;
            menu::pathsReady=install(b.worldPath[0],menu::worldPath<0>,menu::originalWorldPath[0]) &&
                install(b.worldPath[1],menu::worldPath<1>,menu::originalWorldPath[1]);
            api->Log(mod,"Private contract save paths = %s",menu::pathsReady?"ready":"unavailable");
            menu::sheet.loadCatalog=[](Catalog& items){return catalog(items);};
            auto& controls=menu::sheet.controls;
            controls=Controls{};
            if(b.position)controls.position=code<Controls::Position>(b.position);
            if(b.beginChild && b.endChild){
                controls.begin=code<Controls::Begin>(b.beginChild);
                controls.end=code<Controls::End>(b.endChild);
            }
            if(b.rowHit)controls.row=code<Controls::Row>(b.rowHit);
            api->Log(mod,"Clipboard input = %s, row +%X, child +%X / +%X, cursor +%X",
                     b.rowHit?"native Site Register":"ImGui",b.rowHit,b.beginChild,b.endChild,b.position);
            api->Log(mod,"Clipboard layout: register +%X, keys %u, rows %u, saves +%u / %u, world +%X",
                     b.call.at,b.keySize,b.rowSize,b.savesAt,b.saveSize,b.siteField);
        }
        menu::enabled=clipboard;
        api->Log(mod,"Contract clipboard = %s",clipboard?"ready":"unavailable on this build");
        recoveryActions=layout.orderAction.at && layout.resetAction[0].at && layout.resetAction[1].at &&
            install(layout.orderAction,orderVehicle,oldOrder) &&
            install(layout.resetAction[0],resetVehicle<0>,oldReset[0]) &&
            install(layout.resetAction[1],resetVehicle<1>,oldReset[1]);
        bool replaceDialog=recoveryActions && install(layout.respawnDialog,vehicleDialog,oldDialog);
        api->Log(mod,"Rescue confirmations: %s. In-cab dialog replacement: %s",
            recoveryActions?"station and manual respawn":"unsupported",replaceDialog?"enabled":"unavailable");
        bool grid=install(layout.previews[0],preview<0>,previousArt[0]);
        bool detail=install(layout.previews[1],preview<1>,previousArt[1]);
        api->Log(mod,"Extra shop pictures enabled on grid %d and detail %d. File lookup %d.",int(grid),int(detail),int(layout.texture!=0));
    }
    running=ok;
    api->Log(mod,"%s / loader %s / game %s / %s",buildVersion.text().c_str(),api->loader_version,api->game_id,
        ok?"shop integration ready":"incomplete subscriptions or hooks, original shop unchanged");
}
}
extern "C" BOOL WINAPI DllMain(HINSTANCE module,DWORD why,LPVOID){
    if(why==DLL_PROCESS_ATTACH){
        money::pluginModule=module;
        __try{money::bind();}__except(EXCEPTION_EXECUTE_HANDLER){money::running=false;}
    }
    return TRUE;
}
