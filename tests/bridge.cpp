// The plugin integration translated against a fake Win32 / loader boundary.
// Files from the game are mapped as data only. fixtureCode substitutes separate C++ functions.
#include <cstddef>
#include "modloader.h"
#include "ui.hpp"
#include "imgui_internal.h"
#include <cassert>
#include <fstream>
#include <random>
#include <cstdarg>
#include <iostream>
#include <mutex>
#define DMM_FIXTURE
#define __except(x) catch(...)
#define EXCEPTION_EXECUTE_HANDLER 1
#define WINAPI
#define DLL_PROCESS_ATTACH 1
#define TRUE 1
using DWORD=unsigned;
using HINSTANCE=void*;
using LPVOID=void*;
using BOOL=int;
struct LARGE_INTEGER{long long QuadPart;};
struct FILETIME{DWORD dwLowDateTime,dwHighDateTime;};
struct IMAGE_DOS_HEADER{char pad[60];int32_t e_lfanew;};
struct IMAGE_NT_HEADERS64{struct{char pad[80];uint32_t SizeOfImage;} OptionalHeader;};
static int steamVersion=0;
static const char* myLabel="";
static void* friendsFixture(){return &steamVersion;}
static const char* localFixture(void* f){assert(f==&steamVersion);return myLabel;}
static const char* remoteFixture(void* f,uint64_t id){assert(f==&steamVersion);return id==63?"Jordan":id==64?"Casey":"[unknown]";}
static void* GetModuleHandleW(const wchar_t*){return steamVersion?&steamVersion:nullptr;}
static void* GetProcAddress(void*,const char* symbol){
    std::string fn(symbol);
    if((steamVersion==17 && fn=="SteamAPI_SteamFriends_v017") || (steamVersion==18 && fn=="SteamAPI_SteamFriends_v018"))return (void*)friendsFixture;
    if(fn=="SteamAPI_ISteamFriends_GetPersonaName")return (void*)localFixture;
    if(fn=="SteamAPI_ISteamFriends_GetFriendPersonaName")return (void*)remoteFixture;
    return nullptr;
}
static unsigned GetCurrentProcessId(){return 7;}
static void GetSystemTimeAsFileTime(FILETIME*t){*t={222,333};}
static void QueryPerformanceCounter(LARGE_INTEGER* t){t->QuadPart=50000;}
static uint64_t nowMs=22100;
static uint64_t GetTickCount64(){return nowMs;}
#define CP_UTF8 1
#define MB_ERR_INVALID_CHARS 1
static int MultiByteToWideChar(int,int,const char* s,int,wchar_t* d,int n){return int(mbstowcs(d,s,n));}
static MLApi fake;
static const MLApi* MLBind(){return &fake;}
#include "mod.cpp"
namespace money {
struct Offer {Str key;Str label;float cost;int pad;};
static_assert(sizeof(Offer)==72);
Offer entries[]={{{"loader",6,{}},{},3875,0},{{"pipe",4,{}},{},50,0},{{"truck",5,{}},{},3875.25f,0},{{"orphan_id",9,{}},{},75,0}};
vector<Registry> registry;
std::set<string> picturesSeen;
bool loading=false;
// Use the actual shipped table in the mapped image, plus simulated
// registrations in all three equipment groups and a late mod.
void populate(Image& im,const Layout& clean){
    auto site=im.find(im.function(clean.registry),"41b8........488d15........4889c148894424..e8");
    assert(site && im.u32(site+2)==34*sizeof(Registry));
    auto base=im.read<uint64_t>(im.u32(60)+48);
    U rows=site+13+im.read<int32_t>(site+9);
    assert(im.rodata.contains(rows,34*sizeof(Registry)));
    registry.clear();
    for(unsigned i=0;i<34;i++){
        U row=rows+i*sizeof(Registry);
        for(unsigned j=0;j<24;j+=8){
            auto offset=im.read<uint64_t>(row+j)-base;
            assert(offset<=UINT32_MAX && im.rodata.contains(U(offset)));
            Ptr addr=Ptr(im.bytes)+offset;
            memcpy(fake.game+row+j,&addr,sizeof addr);
        }
        registry.push_back(im.read<Registry>(row));
    }
    registry.push_back({"loader","Loader",0,0,{}});
    registry.push_back({"cz_580_paver","CZ 580 Paver",0,0,{}});
    registry.push_back({"mod_roller","Roller",0,1,{}});
    registry.push_back({"mod_trailer","Test trailer",0,2,{}});
    registry.push_back({"unavailable","Unavailable",0,0,{}});
    registry.push_back({"cz_580_paver","Duplicate",0,0,{}});
}
Vec catalogData{Ptr(entries),Ptr(entries+3),Ptr(entries+3)};
Path temp;
string path;
const char* pressedKey="";
bool mouse=false;
int pictures=0,deliveries=0,boardDraw=0;
int role=0;
bool networkSession=true;
int getSession(int *s){*s=role;return networkSession?1:0;}
void reg(SpanRows* rows){*rows={Ptr(registry.data()),loading?0:registry.size()};}
const Vec* cat(){return &catalogData;}
bool offer(const SV* id){return id->n==strlen(id->p) && strcmp(id->p,"unavailable");}
const char* label(const char* key){return key;}
Str* save(Str* s,Ptr){*s={path.c_str(),path.size(),{}};return s;}
void destroy(Str*){}
constexpr Ptr menuDevice=0x9910;
static bool supplyLogo=true;
static art::Texture logoImage{33,256,128};
static int logoCalls=0;
static std::map<string,int> menuPics;
static const art::Texture* logoStub(Ptr renderer){
    ++logoCalls;assert(renderer==menuDevice);
    return &logoImage;
}
void draw(Ptr renderer,ImDrawList* list,const char* k,ImVec2 a,ImVec2 b,float,int){
    if(!rt.playing)++menuPics[k];
    assert(renderer==(rt.playing?0x5510:menuDevice) && k && *k && b.x>a.x && b.y>a.y);picturesSeen.insert(k);pictures++;
    if(!strcmp(k,"cz_580_paver"))list->AddRectFilled(a,b,IM_COL32(214,208,196,255));
    else list->AddImageRounded(ImTextureRef(ImTextureID(17)),a,b,{0,0},{1,1},IM_COL32_WHITE,4);
}
string artpath;
Str* findArt(Str* value,const Str* id){
    artpath=art::utf8(temp/"mod"/(string(id->data,id->len)+".jpg"));
    *value={artpath.c_str(),artpath.size(),{}};return value;
}
int looseCalls=0;
const art::Texture* getArt(Ptr renderer,const Str* path,Ptr decode){
    assert(renderer==(rt.playing?0x5510:menuDevice) && path->len==strlen(path->data) && decode==Ptr(fake.game)+layout.decode);
    assert(string(path->data)==art::utf8(temp/"mod"/"ui"/"machines"/"cz_580_paver.png"));
    static art::Texture pic{27,640,480};++looseCalls;return &pic;
}
static Ptr fixtureBody=0,fixtureTool=0;
static string dispatchLabels[3];
static int checks241=0,equips241=0;
static bool rejectTool=false,tiltInstalled=false,gateInstalled=false,gateRefused=false;
static int gateRequests=0;
static U canGate=0,readGate=0;
static unsigned fixtureOff=0;
int drop(Ptr world,int slot,Ptr key,Ptr,int){
    if(fixtureBody && dispatchKey){
        assert(!slot && !check(world,slot,key) && !duplicateRental(world,slot,key));
        auto item=rt.g.items.find(keyOf(key));
        int ix=(item!=rt.g.items.end() && item->second.group==Category::Vehicles)?1:2;
        Ptr body=ix==1?fixtureBody:fixtureTool;
        auto address=read<Vec>(world+layout.machines).start+8*ix;
        assert(body && !read<Ptr>(address));
        memcpy((void*)address,&body,8);
        auto name=rentalInstance((Str*)(body+8),world,key);
        dispatchLabels[ix]=keyOf(Ptr(name));name->data=dispatchLabels[ix].c_str();
        return ix;
    }
    assert(!check(world,slot,key));assert(keyOf(key)=="pipe");deliveries++;return 3;
}
int buttonCalls=0;
static ImRect moneyButton;
uint64_t measureButton(int role,const char* label,float size){
    assert((role==7 || role==1) && size==0);
    auto v=ImGui::CalcTextSize(label);uint64_t bits;memcpy(&bits,&v,sizeof bits);return bits;
}
bool gameButton(const char* label,int palette,bool primary,float pad,const char* shortcut,float extra){
    assert(palette==int(primary) && !shortcut && pad>=0 && extra==0);
    auto h=ImGui::GetFontSize();
    ++buttonCalls;
    bool pressed=ImGui::InvisibleButton(label,{ImGui::CalcTextSize(label).x+h*pad,h*1.45f});
    if(!strcmp(label,"Money Matters"))moneyButton=ImGui::GetCurrentContext()->LastItemData.Rect;
    return pressed;
}
static int profileWrites=0;
static double profileValue=0;
static Ptr expectedSet=0;
static string worldClasses;
static string savedProfile(){
    std::ifstream in(temp/"owned.toml",std::ios::binary);
    assert(in);
    return string(std::istreambuf_iterator<char>(in),{});
}
Ptr mockProfile(){
    static string root;root=temp.string();
    static Str s{};s={root.data(),root.size(),{}};return Ptr(&s);
}
void saveProfile(Ptr owned,double value){
    assert(owned==expectedSet);profileValue=value;++profileWrites;
    // Model both parts of the native write. Restoring the cash alone
    // cannot pass if the live world gained or lost an equipment class.
    std::ofstream out(temp/"owned.toml",std::ios::binary);
    out<<"classes = ["<<worldClasses<<"]\ncredits = "<<value<<"\n";
    assert(out.good());
}
double readProfile(){return profileValue;}
static int orders=0,resets=0,targetIndex=0,stockDialogs=0;
static RespawnDialog pollDialog=nullptr;
static int nativeDialog(int mode,int forward,int blocked,int shortcut,double fee){
    assert((mode==1 || mode==2 || mode==3) && forward==1 && !blocked && !shortcut && fee==101.75);
    ++stockDialogs;return 2;
}
static int stationTarget(Ptr w,int slot,const Str* k){
    assert(w==rt.site && slot==rt.g.local && keyOf(Ptr(k))=="loader");return targetIndex;
}
static void executeOrder(Ptr w,Ptr data){
    assert(w==rt.site && keyOf(data)=="loader" && keyOf(data+32)=="bucket");
    assert(read<uint8_t>(data+64)==0 && read<uint8_t>(data+69)==1);
    orders++;
}
static bool executeReset(Ptr w,Ptr index,int a,int b){
    assert(w==rt.site && !index && !a && !b);resets++;return true;
}
// The register supplies packed dimensions, a hover output and a normal
// click-release result. Exercise the same Dear ImGui item lifecycle.
static unsigned rowCalls=0,enablePresses=0;
static ImGuiID enableId=0;
static bool registerRow(const char* label,uint64_t packed,bool* hover,unsigned flags){
    auto w=ImGui::GetCurrentWindow();
    assert(flags==0 && hover && !w->SkipItems);
    if(!strcmp(label,"##saveChoice"))assert(w->Flags&ImGuiWindowFlags_Popup);
    else assert(w->ParentWindow && !strcmp(w->ParentWindow->Name,"start screen"));
    ++rowCalls;
    *hover=false;
    ImVec2 size;memcpy(&size,&packed,sizeof size);
    assert(size.x>0 && size.y>0);
    ImRect bounds(w->DC.CursorPos,{w->DC.CursorPos.x+size.x,w->DC.CursorPos.y+size.y});
    ImGuiID id=w->GetID(label);
    ImGui::ItemSize(size,ImGui::GetStyle().FramePadding.y);
    if(!ImGui::ItemAdd(bounds,id,&bounds))return false;
    bool held=false,pressed=ImGui::ButtonBehavior(bounds,id,hover,&held);
    if(!strcmp(label,"##enable")){
        enableId=id;
        enablePresses+=unsigned(pressed);
    }
    return pressed;
}
static int decodeCalls=0,releaseCalls=0;
static bool stubDecode(const char* bytes,size_t n,void* object){
    ++decodeCalls;
    assert(n>=24 && read<Ptr>(Ptr(object))==Ptr(object)+16);
    static int ticks[10][5]={{0},{10},{-1,1},{-1},{-1},{-1},{-1},{-1},{-1},{-1}};
    Vec v{Ptr(ticks),Ptr(ticks)+sizeof ticks,Ptr(ticks)+sizeof ticks};
    memcpy((char*)object+menu::binding.ledgerOffset,&v,sizeof v);
    return bytes[8]==40;
}
static string constructedPath;
static void initPath(Str* out,const char* data,size_t n){
    assert(out->data==out->extra);
    constructedPath.assign(data,n);
    *out={constructedPath.c_str(),n,{}};
}
static std::set<size_t> returned,unsafe;
static Ptr fixtureType(Ptr w,size_t i){
    return read<Ptr>(read<Vec>(w+layout.fleet.descriptors).start+i*sizeof(Ptr));
}
static bool fixtureHead(Ptr,size_t i){return i!=7;}
static Ptr fixtureCheck(Ptr,size_t i){return unsafe.count(i);}
static void fixtureReturn(Ptr w,size_t i){
    auto slot=read<Vec>(w+layout.machines).start+i*sizeof(Ptr);
    assert(read<Ptr>(slot) && returned.insert(i).second);
    Ptr empty=0;memcpy((void*)slot,&empty,sizeof empty);
}
static int kicks=0;
static vector<int> kickedSlots;
static Ptr expectedNet=0,expectedWorld=0;
static bool fixtureKick(Ptr network,Ptr world,int player,bool ban){
    assert(network==expectedNet && world==expectedWorld && player>0 && !ban && role==0);
    kickedSlots.push_back(player);
    ++kicks;return true;
}
static float hintSize=15.f;
static vector<string> hintLines;
static vector<ImVec2> hintPoints;
static bool submitDelivery=false;
static void fixtureSettings(rentalDelivery::Sheet* sheet,const char* title,rentalDelivery::Options* args){
    assert(!strcmp(title,"DELIVERY SETTINGS") && sheet->a->x==30 && sheet->b->x==430);
    assert(sheet->colors==args->colors && args->metrics->divider==args->divider);
    assert(*args->metrics->text==13 && *sheet->caption==15 && *sheet->heading==11);
    assert(!*args->blocked && !args->state->allInUse && !*args->fieldMessage && !args->output->submitted);
    assert(args->request->model.len==0 && args->request->part.len==0);
    auto rows=(rentalDelivery::Row*)args->rows->start;
    auto keys=(Str*)args->keys->start;
    if(!strcmp(sheet->machine->id,"hauler")){
        assert(args->rows->end-args->rows->start==sizeof(*rows) && args->keys->start==args->keys->end);
        assert(!strcmp(rows[0].id,"tailgate") && !strcmp(rows[0].title,"tailgate"));
        auto labels=(const char**)rows[0].labels.start;
        assert(!strcmp(labels[0],"Tailgate") && !strcmp(labels[1],"No tailgate"));
        assert(rows[0].selected==!args->selected->tailgate);
        args->selected->tailgate=!args->selected->tailgate;
        args->output->submitted=submitDelivery;
        return;
    }
    bool excavator=!strcmp(sheet->machine->id,"excavator");
    assert(args->rows->end-args->rows->start==(excavator?2:1)*sizeof(*rows));
    assert(!strcmp(rows[0].id,"tool") && !strcmp(rows[0].title,excavator?"bucket":"tool"));
    assert(rows[0].selected==0 && keyOf(Ptr(&args->selected->tool))==keyOf(Ptr(keys)));
    auto labels=(const char**)rows[0].labels.start;
    assert(rows[0].labels.end-rows[0].labels.start==16 && args->keys->end-args->keys->start==64);
    assert(!strcmp(labels[1],excavator?"Breaker":"Rock bucket"));
    if(excavator){
        assert(!strcmp(rows[1].id,"stick") && !strcmp(rows[1].title,"dipper arm") && !rows[1].selected);
        auto arm=(const char**)rows[1].labels.start;
        assert(!strcmp(arm[0],"Coupler") && !strcmp(arm[1],"Tiltrotator"));
        args->selected->tilt=1;
    }
    args->selected->tool=keys[1];
    args->output->submitted=submitDelivery;
}
static void deliveryFixture(){
    assert(layout.rental.deliverySettings.to && layout.rental.palette && layout.rental.lineHeight);
    for(bool excavator:{false,true}){
        Item machine{excavator?"excavator":"large_loader","Machine"};
        Item bucket{string(standardTool(machine.key)),"Bucket"};
        Item extra{excavator?"breaker":"loader_rock_bucket",excavator?"Breaker":"Loader rock bucket"};
        for(bool submit:{false,true}){
            submitDelivery=submit;
            ui::View::Delivery data{machine,{&bucket,&extra},0,excavator,false,true};
            assert(rentalDelivery::draw(data,{30,40},{390,640})==submit);
            assert(data.selected==1 && data.tilt==excavator);
        }
    }
    assert(layout.rental.gate());
    Item hauler{"hauler","Articulated hauler",1000000};
    for(bool confirm:{false,true})for(int on:{0,1}){
        submitDelivery=confirm;
        ui::View::Delivery data{hauler,{},-1,false,false,true,on};
        assert(rentalDelivery::draw(data,{30,40},{390,640})==confirm);
        assert(data.gate==!on && data.selected==-1 && !data.tilt);
    }
    puts("PASS private Delivery Settings arguments, loader, excavator, both hauler options, cancel and submission.");
}
static int projections=0;
static bool projectionBehind=false;
static bool fixtureProject(Ptr camera,const WorldPoint* center,float w,float h,ImVec2* out){
    assert(camera==rt.site+layout.camera && w>0 && h>0 && center->pad==0);
    if(center->x==30.914)assert(center->z==64.022 && std::abs(center->y-35.193)<.01);
    else if(center->x==34.016)assert(center->z==59.931 && center->y>33.614);
    else assert(((center->x==15 && center->z==20) || (center->x==0 && center->z==42.5)) && std::abs(center->y-3.75)<.01);
    *out={w/2,h/2};++projections;return !projectionBehind;
}
uintptr_t fixtureCode(U n){
    if(n && n==layout.project)return Ptr(fixtureProject);
    if(n && n==layout.rental.deliverySettings.to)return Ptr(fixtureSettings);
    if(n && n==layout.rental.palette)return Ptr(+[](rentalDelivery::Palette* p,int id){assert(!id);return p;});

    if(n && n==layout.rental.definitions)return Ptr(+[](){return Ptr(125);});
    if(n && n==layout.rental.compatible)return Ptr(+[](const SV* tool,const SV* model,Ptr defs){
        assert(defs==125 && model->n==strlen(model->p) && tool->n==strlen(tool->p));
        return strcmp(tool->p,"bucket")!=0 && rentalPart(model->p,tool->p);
    });
    if(n && n==layout.rental.inspectFit)return Ptr(+[](Ptr world,size_t a,size_t m,bool on)->const char*{
        assert(world==rt.site && a==2 && m==1 && on);
        ++checks241;return rejectTool?"test refusal":nullptr;
    });
    if(n && n==layout.rental.equip)return Ptr(+[](Ptr world,size_t a,size_t m,bool on,int slot)->const char*{
        assert(world==rt.site && a==2 && m==1 && on && !slot && !rejectTool);
        ++equips241;return nullptr;
    });
    if(n && n==layout.rental.armFor)return Ptr(+[](Ptr table,Ptr body)->Ptr{
        assert(table==199 && body==fixtureBody);return 733;
    });
    if(n && n==layout.rental.tiltState)return Ptr(+[](Ptr arm)->Ptr{assert(arm==733);return tiltInstalled?1:0;});
    if(n && n==canGate)return Ptr(+[](Ptr body){assert(body==fixtureBody);return true;});
    if(n && n==readGate)return Ptr(+[](Ptr body){assert(body==fixtureBody);return gateInstalled;});
    if(n && n==layout.rental.requestGate)return Ptr(+[](Ptr w,size_t ix,bool on){
        assert(w==rt.site && ix==1 && gateInstalled!=on);++gateRequests;
        if(!gateRefused)gateInstalled=on;
    });
    if(n && n==layout.rental.requestTilt)return Ptr(+[](Ptr w,size_t ix,bool on){
        assert(w==rt.site && ix==1 && tiltInstalled!=on);tiltInstalled=on;
    });
    if(n && n==layout.rental.stand)return Ptr(+[](Ptr w,size_t i){
        assert((i==1 || i==2) && !returned.count(i));++fixtureOff;
        *(uint8_t*)(read<Vec>(w+layout.occupied).start+i)=0;
    });
    if(n && n==layout.rental.assign)return Ptr(+[](Ptr,size_t i,int slot){assert((i==1 || i==2) && !slot);});
    if(n && n==layout.rental.areas)return Ptr(+[](Str* arg)->Ptr{
        // Loose tools can have material slots but no paint page.
        std::string_view key(arg->data,arg->len);
        static Vec empty{};
        if(key.ends_with("_bucket"))return Ptr(&empty);
        struct PaintSlot {Str name;char rest[80];};
        static_assert(sizeof(PaintSlot)==112);
        static PaintSlot parts[]={{{"cab",3,{}}},{{"chassis",7,{}}},{{"bed",3,{}}}};
        static Vec rows{Ptr(parts),Ptr(parts+3),Ptr(parts+3)};
        return Ptr(&rows);
    });
    if(n && n==layout.jobHintHeight)return Ptr(+[](int style){if(style==4)return hintSize;assert(style==1 || style==3 || style==5);return 10.f+style;});
    if(n && n==layout.kickPlayer)return Ptr(fixtureKick);
    if(n && n==layout.fleet.model)return Ptr(fixtureType);
    if(n && n==layout.fleet.head)return Ptr(fixtureHead);
    if(n && n==layout.fleet.check)return Ptr(fixtureCheck);
    if(n && n==layout.fleet.sendBack)return Ptr(fixtureReturn);
    if(n && n==menu::binding.stringInit)return Ptr(initPath);
    if(n && n==menu::binding.decodeSave)return Ptr(stubDecode);
    if(n && n==menu::binding.dropSave)return Ptr(+[](void*){++releaseCalls;});
    if(n && n==menu::binding.rowHit)return Ptr(registerRow);
    if(n && n==menu::binding.position)return Ptr(ImGui::SetCursorScreenPos);
    if(n && n==menu::binding.beginChild)return Ptr(contract::MenuControls::Begin(ImGui::BeginChild));
    if(n && n==menu::binding.endChild)return Ptr(ImGui::EndChild);

    if(n && n==menu::binding.allocators)return Ptr(ImGui::GetAllocatorFunctions);
    if(n==layout.personalIndex || n==layout.siteIndex)return Ptr(stationTarget);
    if(n==layout.profileDir)return Ptr(mockProfile);
    if(n==layout.writeOwned)return Ptr(saveProfile);
    if(n==layout.readCredits)return Ptr(readProfile);
    if(n==layout.button)return Ptr(gameButton);
    if(n==layout.measureButton)return Ptr(measureButton);
    if(n==layout.packImage)return Ptr(findArt);
    if(n==layout.texture)return Ptr(getArt);
    if(n==layout.registry)return Ptr(reg);
    if(n==layout.allowed)return Ptr(offer);
    if(n==layout.translate)return Ptr(label);
    if(n==layout.saveName)return Ptr(save);
    if(n==layout.destroy)return Ptr(destroy);
    if(n==layout.picture)return Ptr(draw);
    if(n==layout.deliver)return Ptr(drop);
    abort();
}
static bool init(Ptr,Ptr,int,int){return true;}
static int normalBuys=0;
static bool normalBuy(Ptr,Ptr){++normalBuys;return true;}
static vector<string> checkStationOrder(Vec rows){
    vector<string> ids;
    Cash previous=0;
    for(Ptr p=rows.start;p<rows.end;p+=sizeof(NativeOffer)){
        auto key=keyOf(p);
        Cash expected=rt.g.book->price(rt.g.items.at(key));
        assert(expected>0 && expected>=previous && rt.shown.at(key)==expected);
        assert(read<NativeOffer>(p).cost==float(expected/100.0));
        previous=expected;
        ids.push_back(key);
    }
    assert(!ids.empty() && ids.size()==rt.shown.size());
    return ids;
}
static int render(Ptr,Ptr w,Ptr,unsigned){
    assert(entries[0].cost==3875);
    if(normalShop()){
        assert(!boardGroups && !boardOffers && nativeFrame);
        // Native prices and order must survive; an orphan offer must not
        // reach the known unsafe native classifier. Both sites protect
        // against late registry changes, including the selected detail.
        auto offers=shopOffers();
        auto rows=*offers;
        if(loading){assert(!rows.start && !rows.end);return 98;}
        const bool late=std::any_of(registry.begin(),registry.end(),[](auto& r){return !strcmp(r.key,"orphan_id");});
        const unsigned count=late?4:3;
        assert(offers!=cat() && rows.end-rows.start==count*sizeof(NativeOffer));
        assert(shopOffers()==offers);
        if(keyOf(Ptr(entries+2))=="hauler"){
            assert(keyOf(rows.start+sizeof(NativeOffer)*2)=="hauler");
            assert(read<NativeOffer>(rows.start+sizeof(NativeOffer)*2).cost==12789.5f);
            assert(classify<0>("hauler",6)==1 && classify<1>("hauler",6)==1);
        }
        for(unsigned i=0;i<count;i++){
            auto row=read<NativeOffer>(rows.start+i*sizeof(NativeOffer));
            assert(keyOf(rows.start+i*sizeof(NativeOffer))==keyOf(Ptr(entries+i)));
            assert(row.cost==entries[i].cost && row.pad==unsigned(entries[i].pad));
            assert(string(row.description.data,row.description.len)==
                string(entries[i].label.data?entries[i].label.data:"",entries[i].label.len));
        }
        assert(classify<0>("loader",6)==1 && classify<1>("loader",6)==1);
        assert(classify<0>("pipe",4)==2 && classify<1>("pipe",4)==2);
        assert(classify<0>("orphan_id",9)==(late?1:255) && classify<1>("orphan_id",9)==(late?1:255));
        assert(classify<0>(nullptr,5)==255 && classify<1>("",0)==255);
        auto before=registry;
        std::erase_if(registry,[](auto& r){return !strcmp(r.key,"loader");});
        assert(classify<0>("loader",6)==255 && classify<1>("loader",6)==255);
        assert(classify<0>("pipe",4)==2); // other items still display
        registry=std::move(before);
        loading=true;
        assert(classify<0>("loader",6)==255 && classify<1>("loader",6)==255);
        loading=false;
        return 98;
    }
    const bool changed=boardDraw==2;
    if(changed)registry.pop_back(); // Remove an entry between Board and the SHOP getter.
    auto rows=*shopOffers();std::map<string,float> shown;
    checkStationOrder(rows);
    if(changed)registry.push_back({"matdisp","Material Dispenser",0,0,{}});
    for(auto p=rows.start;p<rows.end;p+=72){
        auto item=read<NativeOffer>(p);
        assert(shown.emplace(keyOf(p),item.cost).second);
        assert(item.description.data && strlen(item.description.data)==item.description.len);
        auto key=keyOf(p);
        auto reg=std::find_if(registry.begin(),registry.end(),[&](auto &r){return r.key==key;});
        assert(reg!=registry.end() && reg->key!=item.key.data);
        auto expected=reg->type==1?0:reg->type==3?2:1;
        assert(classify<0>(item.key.data,item.key.len)==expected && classify<1>(item.key.data,item.key.len)==expected);
    }
    assert(!shown.count("orphan_id") && !rt.shown.count("orphan_id"));
    assert(classify<0>("orphan_id",9)==255 && classify<1>("orphan_id",9)==255);
    assert(classify<0>(nullptr,3)==255 && classify<1>("",0)==255);
    assert(shown.size()==(changed?9:10) && shown.at("truck")==3875.25f && shown.at("loader")==300 && shown.at("pipe")==50);
    assert(shown.at("tipper")==5000 && shown.at("large_loader")==8000 && shown.at("dozer")==12000 && shown.at("hauler")==10000);
    assert(shown.at("excavator")==350 && shown.at("cz_580_paver")==125);
    assert(bool(shown.count("matdisp"))==!changed && !shown.count("mod_roller") && !shown.count("mod_trailer"));
    if(changed)assert(!rt.shown.count("matdisp") && classify<0>("matdisp",7)==255);
    assert(!shown.count("forward_station") && !shown.count("unavailable"));
    assert(read<double>(w+layout.credits)==20400);
    boardDraw++;return 42;
}
static const char* allow(Ptr,int,Ptr){return nullptr;}
static void noPump(Ptr,Ptr){}
static void noRx(Ptr,Ptr,Ptr,const Vec*){}
static void unused(){abort();}
Ptr controlledCar=0;
#include "tag_view.hpp"
static U registeredView=0;
int hooks=0;
std::set<U> seen;
static U sharedSite=0,registeredTarget=0;
static int priorCalls=0;
static Ptr earlierLookup(Ptr tree,const char*,size_t){
    ++priorCalls;return tree+16;
}
static unsigned tickets[2]{},arrows=0;
template<int N>static void ticketStub(Ptr data,size_t site,uint64_t xy,float angle,bool active){
    assert(data==77 && site==9 && xy==0xdead1234cafef00dULL && angle==2.75f && active==(N==0));
    ++tickets[N];
}
static void arrowStub(Ptr list,Ptr box,uint64_t from,float y,uint64_t to,Ptr paper,U color){
    assert(list==71 && box==15 && from==29 && y==3.25f && to==96 && paper==101 && color==0x12345678);
    ++arrows;
}
static void (*callback)(Ptr)=nullptr;
static string toast;
static int menuOpens[2]{},selectionCalls=0,switchRequests=0;
static std::map<U,U> hookedTargets;
static constexpr FleetColor unpainted{.41f,.42f,.43f};
static fleetPaint::Surface drawTool[5]{};
static fleetPaint::Named drawArea=nullptr;
int attach(const char* m,U at,U target,void* fn,void** prev){
    auto& wheel=layout.attachments;
    bool tail=at==wheel.open[0].at || at==wheel.open[1].at || at==wheel.choose.at;
    assert(!strcmp(m,mod) && fn && at && target && fake.game[at]==(tail?0xe9:0xe8) && seen.insert(at).second);
    auto delta=read<int32_t>(Ptr(fake.game+at+1));
    // As in loader 4.0.1, a second callback must name the original game target.
    if(at==sharedSite){
        if(target!=registeredTarget)return 0;
    }else if(at==layout.finalView.at && layout.finalView.shared){
        if(target!=registeredView)return 0;
    }else if(at+5+delta!=target)return 0;
    hooks++;hookedTargets[at]=target;
    *prev=(void*)unused;
    if(at==layout.finalView.at){assert(fn==(void*)tagView::observe);*prev=(void*)nextView;}
    for(auto site:layout.rental.catalogRows)if(at==site.at)*prev=(void*)+[](const SV*){return true;};
    for(auto site:layout.rental.candidates)if(at==site.at)*prev=(void*)+[](Ptr,size_t){return true;};
    if(at==layout.rental.paint.at)*prev=(void*)+[](Ptr,size_t){return Ptr(1234);};
    if(at==layout.rental.toolArea.at){
        drawArea=(fleetPaint::Named)fn;
        *prev=(void*)+[](Ptr a,Ptr b,Ptr c){assert(a==5 && b==6 && c);return Ptr(&unpainted);};
    }
    for(size_t i=0;i<std::size(drawTool);++i)if(at==layout.rental.toolSurfaces[i].at){
        drawTool[i]=(fleetPaint::Surface)fn;
        *prev=(void*)+[](Ptr a,Ptr b,Ptr c,Ptr d){
            assert(a==5 && b==6 && c==7 && d);return Ptr(&unpainted);
        };
    }
    if(at==wheel.open[0].at){
        assert(fn==(void*)openAttachments<0>);
        *prev=(void*)+[](Ptr,uint8_t input){assert(input==1);++menuOpens[0];};
    }
    if(at==wheel.open[1].at){
        assert(fn==(void*)openAttachments<1>);
        *prev=(void*)+[](Ptr,uint8_t input){assert(input==2);++menuOpens[1];};
    }
    if(at==wheel.choose.at){
        assert(fn==(void*)chooseAttachment);
        *prev=(void*)+[](Ptr,Ptr key)->const char*{assert(key==123);++selectionCalls;return "native";};
    }
    if(at==wheel.request.at){
        assert(fn==(void*)requestAttachment);
        *prev=(void*)+[](Ptr,int slot,int machine,Ptr key){
            assert(slot==1 && machine==2 && key==123);++switchRequests;
        };
    }
    if(at==layout.jobOverview.at){
        assert(fn==(void*)jobOverview);
        *prev=(void*)+[](const char* name,bool* open,ImGuiWindowFlags flags){
            assert(!open && flags==0x312eb);
            return ImGui::Begin(name,open,flags);
        };
    }
    if(at==layout.jobHint.at){
        assert(fn==(void*)jobHint && target==layout.jobHint.to);
        *prev=(void*)+[](Ptr list,int style,ImVec2 point,const char* text,float wrap,ImU32 color){
            assert(list==519 && style==4 && wrap==0 && color==0xFFA37442);
            hintLines.emplace_back(text);hintPoints.push_back(point);
        };
    }
    if(at==layout.jobAmount.at){
        assert(fn==(void*)jobAmount && target==layout.jobAmount.to);
        *prev=(void*)+[](Str* out,double reward)->Str*{
            assert(reward==250000 || reward==0);
            *out={"native",6,{}};return out;
        };
    }
    if(at==sharedSite)*prev=(void*)earlierLookup;
    for(int i=0;i<2;++i)if(at==layout.moneySave[i].at){
        assert(fn==(i?(void*)moneySave<1>:(void*)moneySave<0>) && target==layout.writeOwned);
        *prev=(void*)saveProfile;
    }
    if(at==layout.previews[0].at || at==layout.previews[1].at)*prev=(void*)draw;
    for(int i=0;i<2;++i)if(at==menu::binding.worldPath[i].at){
        assert(fn==(i?(void*)menu::worldPath<1>:(void*)menu::worldPath<0>));
        *prev=(void*)+[](Str* out,const Str*){*out=Str{"ordinary.save",13,{}};return out;};
    }
    if(at==menu::binding.savesCall.at){
        assert(fn==(void*)menu::savesPage);
        *prev=(void*)+[](Ptr out,Ptr){return out;};
    }
    if(at==menu::binding.call.at)assert(fn==(void*)menu::registerPage);
    if(at==menu::binding.footer.at){
        assert(fn==(void*)menu::finishButtons);
        *prev=(void*)+[](ImDrawListSplitter* split,ImDrawList* list,int n){split->SetCurrentChannel(list,n);};
    }
    if(at==menu::binding.ticket[0].at){
        assert(fn==(void*)menu::drawTicket<0>);*prev=(void*)ticketStub<0>;
    }
    if(at==menu::binding.ticket[1].at){
        assert(fn==(void*)menu::drawTicket<1>);*prev=(void*)ticketStub<1>;
    }
    if(at==menu::binding.arrow.at){
        assert(fn==(void*)menu::drawArrow);*prev=(void*)arrowStub;
    }
    if(at==menu::binding.logo.at){
        assert(fn==(void*)menu::logoTexture);
        *prev=(void*)logoStub;
    }
    if(at==layout.init.at)*prev=(void*)init;
    if(at==layout.offers.at){assert(fn==(void*)shopOffers);*prev=(void*)cat;}
    if(at==layout.board.at)*prev=(void*)render;
    if(at==layout.buy.at)*prev=(void*)normalBuy;
    for(auto site:layout.list)if(at==site.at)*prev=(void*)+[](Ptr,Ptr){return true;};
    for(auto site:layout.classify)if(at==site.at)*prev=(void*)+[](const char*,size_t){return uint8_t(25);};
    if(at==layout.lookup[1].at)*prev=(void*)+[](Ptr tree,const char*,size_t){return tree+24;};
    if(at==layout.respawnDialog.at){pollDialog=(RespawnDialog)fn;*prev=(void*)nativeDialog;}
    if(at==layout.orderAction.at)*prev=(void*)executeOrder;
    for(auto c:layout.resetAction)if(c.at==at)*prev=(void*)executeReset;
    if(at==layout.check.at)*prev=(void*)allow;
    for(auto c:layout.rx)if(at==c.at)*prev=(void*)noRx;
    for(auto c:layout.pump)if(at==c.at)*prev=(void*)noPump;
    return 1;
}
static int context(MLImGui* c){
    c->context=ImGui::GetCurrentContext();ImGui::GetAllocatorFunctions(&c->alloc,&c->free,&c->user);
    c->scale=1;c->font_regular=c->font_bold=ImGui::GetFont();return 1;
}
static int closeCount=0;
static void next(Ptr w,const char* key,int expectedSpawner=-1){
    nowMs+=100;pressedKey=key;
    assert(callback);
    ImGui::NewFrame();callback(w);
    if(expectedSpawner>=0){
        // Reproduce the loader's Sheet() after the ML_FRAME callback.
        ImGui::SetNextWindowPos({1380,70},ImGuiCond_Appearing);
        ImGui::SetNextWindowSize({500,640},ImGuiCond_Always);
        constexpr auto flags=ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoCollapse|
            ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoScrollWithMouse|
            ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoDocking;
        bool show=ImGui::Begin("##dtspawner",nullptr,flags);
        auto window=ImGui::GetCurrentWindow();
        assert((show && !window->Hidden)==bool(expectedSpawner));
        if(show){
            if(ImGui::InvisibleButton("##close",{22,22}))++closeCount;
            else assert(expectedSpawner);
            ImGui::BeginChild("##rows",{0,200});
            assert(!ImGui::Button("Spawn"));
            ImGui::EndChild();
        }else assert(window->Hidden);
        ImGui::End();
        ImGui::SetNextWindowSize({100,100});
        assert(ImGui::Begin("unrelated panel"));ImGui::End();
    }
    ImGui::Render();
}
static Message msg;
void sent(Ptr,uint8_t lane,const void* data,size_t len){
    assert(!lane && len<=sizeof(Message));
    memcpy(&msg,data,len);assert(msg.valid(len));
}
template<class T>void store(Ptr p,T v){memcpy((void*)p,&v,sizeof v);}
static void rentalFixture(){
    Runtime prior;std::swap(prior,rt);
    vector<uint8_t> memory(0x40000);
    auto w=Ptr(memory.data());
    auto& g=rt.g;rt.site=w;rt.initialized=rt.playing=true;
    auto dir=temp/"rentals";
    std::filesystem::create_directories(dir);
    g.path=dir/"contract_12345.DirtTownMoneyMatters";
    g.contractNumber=12345;g.headerBytes=12;
    g.self=g.online[0]=1;g.loaded=g.host=g.rentalSupported=true;g.nonce=g.epoch=700;
    g.rentalVacant=rentalVacant;g.toolLocation=rentalToolLocation;
    g.items["dozer"]={"dozer","Crawler dozer",1200000};
    g.items["truck"]={"truck","Pickup",1200000};
    std::ofstream out(g.path,std::ios::binary|std::ios::trunc);
    uint32_t header[]={0x33434d4d,12,12345};
    out.write((char*)header,sizeof header);
    auto write=[&](Record r){
        r.seal(uint32_t(g.book->journal.size()+1));assert(g.book->apply(r));
        out.write((char*)&r,sizeof r);
    };
    Record info;info.kind=MapInfo;info.user=1;put(info.key,"A");write(info);
    Record start;start.kind=ContractMap;start.money=1;put(start.name,"aaaaaaaaaaaaaaaa");put(start.key,"A");write(start);
    Record account;account.kind=Join;account.user=1;account.money=openingFunds;put(account.name,"Tim");put(account.key,"opening");write(account);
    out.close();
    auto flush=[&](){
        for(int i=0;i<32 && (g.io || !g.todo.empty());++i)g.advance(deliver);
        assert(!g.failure && !g.io && g.todo.empty());
    };
    Ptr machines[3]{},specs[3]{};Str type{"dozer",5,{}};
    struct Body {Ptr table;Str name;} personal{},leased{};
    personal.name={"dozer_1",7,{}};
    machines[0]=Ptr(&personal);specs[0]=specs[1]=Ptr(&type);
    uint8_t state[]={2,2,2},seats[]={0,0,0};int sims[3]{};
    auto use=[&](U off,auto& a){
        Ptr p=Ptr(a);store(w+off,Vec{p,p+sizeof a,p+sizeof a});
    };
    use(layout.machines,machines);use(layout.fleet.descriptors,specs);use(layout.spawnState,state);
    use(layout.occupied,seats);use(layout.simulators,sims);
    auto savedGrid=oldRentalGrid;
    oldRentalGrid=ImGui::BeginChild;
    auto savedRow=oldShopTab;
    auto savedFill=oldShopFill;auto savedLabel=oldShopLabel;
    oldShopFill=+[](ImDrawList* list,const ImVec2& a,const ImVec2& b,ImU32 c,float,int){list->AddRectFilled(a,b,c);};
    oldShopLabel=+[](Ptr p,int style,ImVec2 pos,const char* txt,float,ImU32 c){
        assert(style==1);
        if(!strcmp(txt,"RENTAL") || !strcmp(txt,"SHOP"))assert(pos.y>=108 && pos.y<=115);
        else assert(pos.y>155 && pos.y<220);
        ((ImDrawList*)p)->AddText(pos,c,txt);
    };
    rt.frameNumber=12;rt.atBoard=13;
    ++rt.frameNumber;
    auto clock=g.current;
    g.current+=60000;assert(rt.stationVisible());
    ++rt.frameNumber;assert(rt.stationVisible());
    ++rt.frameNumber;assert(!rt.stationVisible());
    g.current=clock;

    oldShopTab=+[](const char* label,uint64_t packed,bool* hover,unsigned){
        ImVec2 size;memcpy(&size,&packed,sizeof size);
        bool pressed=ImGui::InvisibleButton(label,size);
        if(!strcmp(label,"##mmRentalTab")){
            assert(ImGui::GetItemRectMin().y<=100 && ImGui::GetItemRectMax().y>=137);
            assert(size.x>95);
        }
        *hover=ImGui::IsItemHovered();return pressed;
    };
    auto savedGradient=oldTicket;auto savedRail=oldRail;
    oldTicket=+[](ImDrawList* list,const ImVec2& a,const ImVec2& b,ImU32 x,ImU32 y,ImU32 z,ImU32 w){
        list->AddRectFilledMultiColor(a,b,x,y,z,w);
    };
    oldRail=oldShopFill;
    alignas(8) uint8_t menuState[2048]{};
    auto& r=layout.rental;
    ImGui::NewFrame();deliveryFixture();ImGui::Render();
    auto& original=*reinterpret_cast<Str*>(menuState+r.selection);
    original={"truck",5,{}};
    auto tabFrame=[&](float x,bool exitCategory=false){
        ImGui::NewFrame();
        {
            RentalPass pass;
            bool in=pass.enter(Ptr(menuState));
            assert(in==rt.view.rentalPage);
            ImGui::SetNextWindowPos({20,20});ImGui::SetNextWindowSize({1100,670});
            assert(ImGui::Begin("station board",nullptr,ui::flags));
            auto list=ImGui::GetWindowDrawList();
            auto before=ImGui::GetCurrentWindow()->ClipRect;
            if(in){
                assert(menuState[r.shop]==1 && !menuState[r.other] && menuState[r.category]==(rt.view.partsPage?0:1));
                ticketPaper(list,{725,x>700?168.f:72.f},{1080,670},IM_COL32_WHITE,IM_COL32_WHITE,IM_COL32_WHITE,IM_COL32_WHITE);
                assert(pass.clipped && !ImGui::IsRectVisible({755,200},{890,250}));
                assert(!buy(w,0));
                stationRail(list,{36,151},{718,153},IM_COL32_BLACK,0,0);
                assert(!pass.clipped && pass.drawn && ImGui::GetCurrentWindow()->ClipRect.Max.x==before.Max.x);
                if(exitCategory)menuState[r.shop]=0;
            }
            ImVec2 size{100,46};uint64_t packed;memcpy(&packed,&size,sizeof size);
            bool hover=false;
            ImGui::SetCursorScreenPos({x,100});
            if(stationShop("##tab",packed,&hover,0))menuState[r.shop]=1;
            bool down=menuState[r.shop];
            if(in && !pass.leaving)assert(!down);
            float d=down?5.328f:0.f;
            shopFill(list,{x+d,100+d},{x+95+d,137+d},down?IM_COL32(232,100,30,255):IM_COL32(205,182,128,255),0,0);
            auto marker=list->VtxBuffer.Size;
            shopLabel(Ptr(list),1,{x+15+d,108+d},"SHOP",0,IM_COL32_BLACK);
            if(rt.view.rentalPage){
                bool orange=false;
                for(int j=marker;j<list->VtxBuffer.Size;j++)orange|=list->VtxBuffer[j].col==IM_COL32(232,100,30,255);
                assert(orange);
            }
            if(in && !pass.leaving)assert(menuState[r.shop]==1);
            auto parent=ImGui::GetCurrentWindow();
            ImGui::SetCursorScreenPos({40,160});
            bool rented=in && !pass.leaving;
            assert(stationGrid("magnets",{664,460},ImGuiChildFlags_NavFlattened,ImGuiWindowFlags_NoBackground));
            auto grid=ImGui::GetCurrentWindow();
            assert(grid!=parent && grid->Pos.x==40 && grid->Size.x==664);
            if(rented){
                ImGuiWindow *pool=nullptr,*donors=nullptr;
                for(auto child:parent->DC.ChildWindows){
                    if(strstr(child->Name,"##mmPool"))pool=child;
                    if(strstr(child->Name,"##mmContributors"))donors=child;
                }
                assert(pool && donors && grid->Pos.y>200 && grid->Size.y>195);
                assert(pool->Pos.y>grid->Pos.y+grid->Size.y && donors->Pos.y==pool->Pos.y);
                assert(pool->Pos.x+pool->Size.x<donors->Pos.x && donors->Pos.x+donors->Size.x<=704);
                assert(pool->Pos.y+pool->Size.y<=620 && donors->Pos.y+donors->Size.y<=620);
            }else assert(grid->Pos.y==160 && grid->Size.y==460);
            assert(strstr(grid->Name,rented?"ironhorn":"magnets"));
            ImGui::Dummy({50,400});
            ImGui::EndChild();
            assert(ImGui::GetCurrentWindow()==parent);
            ImGui::Dummy({1,1});
            ImGui::End();pass.finish();
            assert(!ImGui::GetCurrentContext()->OpenPopupStack.Size);
        }
        assert(!stationRental && keyOf(Ptr(&original))=="truck");
        ImGui::Render();
    };
    auto& io=ImGui::GetIO();
    for(int page:{-1,0,1,2}){
        printf("Rental navigation from page %d\n",page);
        menuState[r.shop]=page>=0;menuState[r.category]=uint8_t(std::max(0,page));
        float x=page==2?967.f:300.f;
        io.AddMousePosEvent(x==300.f?470.f:900.f,120.f);
        tabFrame(x);tabFrame(x);
        io.AddMouseButtonEvent(0,true);tabFrame(x);tabFrame(x);
        assert(!rt.view.rentalPage);
        io.AddMouseButtonEvent(0,false);tabFrame(x);
        assert(rt.view.rentalPage);rt.view.pickRental("dozer",0);tabFrame(x);
        assert(rt.view.rentalPage && menuState[r.category]==std::max(page,0));
        rt.view.selectedOffer(true,"breaker");tabFrame(x);
        assert(rt.view.partsPage && rt.view.partChoice=="breaker" && menuState[r.category]==std::max(page,0));
        if(page==-1)tabFrame(x,true);
        else{
            io.AddMousePosEvent(x+30,120);tabFrame(x);
            io.AddMouseButtonEvent(0,true);tabFrame(x);
            io.AddMouseButtonEvent(0,false);tabFrame(x);
        }
        assert(!rt.view.rentalPage);
    }
    // Test providers live only in this harness. Test the real row helper
    // including release, deferred commit, service filters and overflow.
    static constexpr RentalMachine aFleet[]={{"excavator",excavatorExtras}};
    static constexpr RentalMachine bFleet[]={{"large_loader",loaderExtras}};
    static constexpr RentalCompany companies[]={
        {"a","TEST A","Test A","A",aFleet},{"b","TEST B","Test B","B",bFleet},
        {"c","TEST C","Test C","C",{}},{"d","TEST D","Test D","D",{}}
    };
    auto& v=rt.view;
    v.rentalPage=true;v.selectCompany(companies[0]);
    v.pickRental("excavator",23);v.spawnSheet=true;v.fitChoice="breaker";
    auto pool=g.book->pool;
    auto companyFrame=[&](float width){
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({20,20});ImGui::SetNextWindowSize({1100,670});
        ImGui::Begin("station board",nullptr,ui::flags);
        {
            RentalPass pass;assert(pass.enter(Ptr(menuState)));
            pass.tabHeight=36;
            float used=companyTabs(pass,{40,160},{width,460},companies);
            assert(used>36 && used<75 && ImGui::GetCursorScreenPos().y==160+used);
            ImGui::Dummy({1,1});
            pass.finish();
        }
        ImGui::End();ImGui::Render();
        assert(!stationRental && g.book->pool==pool && keyOf(Ptr(&original))=="truck");
    };
    auto companyClick=[&](float width,float x){
        auto before=v.company;
        io.AddMousePosEvent(x,185);companyFrame(width);companyFrame(width);
        io.AddMouseButtonEvent(0,true);companyFrame(width);companyFrame(width);
        assert(v.company==before);
        io.AddMouseButtonEvent(0,false);companyFrame(width);companyFrame(width);
    };
    companyClick(660,75);
    assert(v.company==&companies[0] && v.spawnSheet && v.leaseChoice==23 && v.fitChoice=="breaker");
    companyClick(660,154);
    assert(v.company==&companies[1] && !v.spawnSheet && !v.leaseChoice && v.fitChoice.empty() && v.rentalKey().empty());
    v.selectedOffer(false,"excavator");assert(v.rentalKey().empty());
    v.selectedOffer(true,"breaker");assert(!v.partsPage);
    v.selectedOffer(true,"forks");assert(v.partsPage && v.machineChoice=="large_loader");
    companyClick(240,253);assert(v.company==&companies[2] && !v.partsPage);
    companyClick(240,65);assert(v.company==&companies[1]);
    v.selectCompany(rentalCompanies[0]);v.closeRental();
    oldRentalGrid=savedGrid;
    oldShopTab=savedRow;oldShopFill=savedFill;oldShopLabel=savedLabel;
    puts("PASS native company tabs, overflow navigation, isolated fleets, preserved pool and stable grid bounds.");
    oldTicket=savedGradient;oldRail=savedRail;
    puts("PASS native Rental from board, Machines, Attachments and Materials. SHOP, category exit, selected orange, ticket clipping, purchase isolation.");
    fixtureOff=0;fixtureBody=Ptr(&leased);returned.clear();
    g.buy("pool",1000000,Deposit);flush();g.buy("dozer",600000,Hire);flush();
    assert(g.book->leases.size()==1);
    auto id=g.book->leases.begin()->first;
    g.buy(std::to_string(id)+"/",0,Dispatch);flush();
    store(w+layout.rental.clock,U(40));
    rentalTick(w);rentalTick(w);flush();
    auto& l=g.book->leases.at(id);
    assert(l.instance.starts_with("dozer_912345") && l.instance.find_first_not_of("0123456789",6)==string::npos && vehicleType(g,l.instance)==&g.items.at("dozer") && machines[1]==Ptr(&leased));
    assert(!dispatchKey && !dispatchName && !g.book->owns(1,"dozer"));
    SV dozerRow{5,"dozer"};
    assert(!personalRow<0>(&dozerRow) && !personalRow<1>(&dozerRow));
    assert(!listed<0>(w,Ptr(&type)) && lookup<1>(w+layout.owners,"dozer",5)==w+layout.owners+8);
    // Guest gets the world object first, while the journal is still behind.
    auto saved=g.book->leases.extract(id);g.host=false;g.advertisedMode=1;g.contractNumber=0;
    assert(!personalCandidate<0>(w,1) && personalCandidate<0>(w,0));
    assert(!personalRow<1>(&dozerRow));
    g.host=true;g.advertisedMode=-1;g.contractNumber=12345;g.book->leases.insert(std::move(saved));
    assert(!personalCandidate<0>(w,1) && !personalCandidate<1>(w,1) &&
           !personalCandidate<2>(w,1) && !personalCandidate<3>(w,1));
    g.book->people.at(1).owns.insert("dozer");
    assert(personalRow<0>(&dozerRow) && personalRow<1>(&dozerRow));
    assert(personalCandidate<0>(w,0) && personalCandidate<2>(w,0) && !personalCandidate<0>(w,1));
    g.book->people.at(1).owns.erase("dozer");
    g.book->enabled=false;
    assert(personalRow<0>(&dozerRow) && personalCandidate<0>(w,1));
    g.book->enabled=true;
    puts("PASS personal rows require a purchase, same-model personal copy remains available, rentals excluded from all four live searches, vanilla untouched.");
    seats[1]=1;store(w+layout.controlledIndex,int(1));store(w+layout.controlledKind,layout.vehicleKind);
    store(w+layout.rental.clock,U(40+60*600));rentalTick(w);flush();
    assert(g.drivenLease==id && rt.rentalPieces.size()==1);
    {
        // Reproduce the native top-right pivot and the call into Begin.
        // The original draw positions itself afresh on every frame.
        assert(overviewSpacing && running);
        auto exercise=[&](const char* name,bool active,bool enabled,float margin){
            ImGui::NewFrame();
            auto size=ImGui::GetIO().DisplaySize;
            g.drivenLease=active?id:0;g.book->enabled=enabled;
            auto layout=ui::View::timerLayout(size,1);
            bool spaced=enabled && active && !strcmp(name,"mission");
            ImGui::SetNextWindowPos({size.x-margin,margin},ImGuiCond_Always,{1,0});
            ImGui::SetNextWindowSize({360,150});
            jobOverview(name,nullptr,0x312eb);
            auto actual=ImGui::GetWindowPos();
            assert(actual.y==margin+(spaced?layout.height()+layout.gap:0));
            ImGui::End();ImGui::Render();
        };
        exercise("mission",true,true,12);
        exercise("mission",true,true,12);
        exercise("mission",true,true,23);
        exercise("mission",true,false,12);
        exercise("mission",false,true,12);
        exercise("other overlay",true,true,12);
        exercise("mission",true,true,12);
        puts("PASS pinned Jobs reserves one timer row only while driving a rental, moved margins, exit, vanilla and unrelated windows.");
    }
    assert(!rentalVacant(l));
    auto activeKey=std::to_string(id)+"/"+l.instance;
    moveRental(id,l,RentalDespawn);assert(!g.sent && g.todo.empty());
    g.buy(activeKey,0,RentalDespawn);flush();
    assert(!l.ready() && g.book->deployed(activeKey) && machines[1]);
    g.book->people.at(1).owns.insert("dozer");
    assert(personalRow<0>(&dozerRow) && !personalCandidate<0>(w,1) && personalCandidate<0>(w,0));
    g.book->people.at(1).owns.erase("dozer");
    assert(rentalPaint(w,0)==1234);
    auto tree=(fleetPaint::Tree*)rentalPaint(w,1);
    assert(tree && tree->root->key.len==5 && tree->count==1);
    auto area=(fleetPaint::Area*)((fleetPaint::Model*)tree->root)->areas.root;
    assert(area->rgb[0]==.170f && area->rgb[1]==.650f && area->rgb[2]==.630f);
    store(w+layout.rental.clock,U(40+60*600+13));rentalTick(w);
    saveRentalTimes(true);assert(l.ticks==rentalTerm-60*600-13);
    auto disk=Job::launch(g.path,{}, {},SIZE_MAX,1,{},12,12345);
    assert(disk->good && disk->loaded->leases.at(id).ticks==l.ticks);
    store(w+layout.rental.clock,U(40+rentalTerm-1));rentalTick(w);flush();
    assert(machines[1] && !fixtureOff && l.left(g.rentalClock)==1);
    store(w+layout.rental.clock,U(40+rentalTerm));rentalTick(w);flush();rentalTick(w);flush();
    assert(fixtureOff==1 && !seats[1] && !machines[1] && machines[0]==Ptr(&personal));
    assert(g.book->leases.empty() && g.book->previous.empty() && g.book->pool==400000 && !g.drivenLease);
    assert(rentalPaint(w,1)==1234);
    assert(layout.rental.tools() && layout.rental.tilt());
    g.rentalFit=nativeToolFit;
    store(w+layout.rental.armTable,Ptr(199));
    vector<uint8_t> tool(0x8000),cab(0x8000);
    fixtureTool=Ptr(tool.data());fixtureBody=Ptr(cab.data());
    Ptr nativeTools[]={fixtureTool};use(layout.tools,nativeTools);
    Id owners[]={1,1,1};use(layout.spawnSteam,owners);
    assert(layout.carrier && layout.tools && layout.rental.detaches);
    Layout::Basis excavator{},bucket{};
    for(auto& b:layout.bases)if(b.table){
        assert(b.position);
        if(b.rotating)excavator=b;
        else if(!b.spec && !bucket.table)bucket=b;
    }
    assert(excavator.table && bucket.table && excavator.up);
    store(fixtureBody,Ptr(fake.game+excavator.table));store(fixtureTool,Ptr(fake.game+bucket.table));
    Record earnings;earnings.kind=Earn;earnings.user=1;earnings.money=20000000;
    assert(g.enqueue(earnings));flush();
    g.buy("pool",20000000,Deposit);flush();
    U clock241=40+rentalTerm+10;
    auto advanceTick=[&](U ticks=1){clock241+=ticks;store(w+layout.rental.clock,clock241);rentalTick(w);flush();};
    {
        auto& layoutGate=layout.rental;
        store(w+layout.controlledKind,U(0));
        assert(layoutGate.gate());g.gateSupported=true;
        vector<Ptr> methods(layoutGate.gateState/sizeof(Ptr)+1);
        canGate=layoutGate.methods.begin+1;readGate=canGate+1;
        methods[layoutGate.gateSupported/sizeof(Ptr)]=Ptr(fake.game+canGate);
        methods[layoutGate.gateState/sizeof(Ptr)]=Ptr(fake.game+readGate);
        store(fixtureBody,Ptr(methods.data()));
        Str model{"hauler",6,{}};
        specs[1]=Ptr(&model);
        g.items["hauler"]={"hauler","Articulated hauler",1000000};
        g.buy("hauler",g.book->rentalPrice(g.items.at("hauler"),1),Hire);flush();
        auto number=g.book->leases.rbegin()->first;
        auto& hire=g.book->leases.at(number);
        auto prefix=std::to_string(number)+"/";
        auto funds=g.book->pool;
        for(bool requested:{false,true}){
            returned.clear();gateInstalled=!requested;gateRequests=0;
            g.buy(prefix+(requested?"+tailgate":"+no-tailgate"),0,Dispatch);flush();
            assert(hire.gate==requested && hire.pending);
            advanceTick();advanceTick();
            assert(hire.pending && gateInstalled==requested && gateRequests==1);
            advanceTick();
            assert(!hire.pending && !hire.instance.empty() && machines[1]==fixtureBody && !machines[2]);
            auto replay=Job::launch(g.path,{}, {},SIZE_MAX,1,{},12,12345);
            assert(replay->good && replay->loaded->leases.at(number).gate==requested);
            g.buy(prefix+hire.instance,0,RentalRespawn);flush();advanceTick();
            gateInstalled=!requested;returned.clear();
            advanceTick();advanceTick();advanceTick();
            assert(!hire.pending && hire.gate==requested && gateInstalled==requested && gateRequests==2);
            g.buy(prefix+hire.instance,0,RentalDespawn);flush();advanceTick();
            assert(hire.ready() && !machines[1] && machines[0]==Ptr(&personal) && g.book->pool==funds);
        }
        returned.clear();gateInstalled=false;gateRefused=true;
        g.buy(prefix+"+tailgate",0,Dispatch);flush();advanceTick();advanceTick();
        advanceTick(3*rentalHz);
        assert(hire.ready() && !machines[1] && g.book->pool==funds);
        gateRefused=false;returned.clear();gateInstalled=true;
        g.buy(prefix+"+tailgate",0,Dispatch);flush();advanceTick();advanceTick();
        assert(!hire.pending && !hire.instance.empty());
        advanceTick(rentalTerm);advanceTick();
        assert(!g.book->leases.count(number) && machines[0]==Ptr(&personal));
        canGate=readGate=0;
        store(fixtureBody,Ptr(fake.game+excavator.table));
        puts("PASS native hauler gate selection, verified fit on the hired copy only, refusal, replay, respawn, expiry.");
    }
    auto checkColor=[](Ptr paint,FleetColor expected){
        assert(paint && paint!=1234);
        auto& model=*(fleetPaint::Model*)((fleetPaint::Tree*)paint)->root;
        auto& areas=model.areas;
        auto key=keyOf(Ptr(&model.node.key));
        if(key.ends_with("_bucket")){
            assert(areas.count==2 && keyOf(Ptr(&areas.left->key))=="bucket");
        }else assert(areas.count==4);
        auto verify=[&](auto&& self,fleetPaint::Node* n)->int{
            if(!n)return 0;
            assert(((fleetPaint::Area*)n)->rgb==expected);
            return 1+self(self,n->left)+self(self,n->right);
        };
        assert(size_t(verify(verify,areas.root))==areas.count);
    };
    const FleetColor yellow{.950f,.900f,.180f},fleetRed{.910f,.000f,.000f},teal{.170f,.650f,.630f};
    const FleetColor gravel{.790f,.790f,.770f};
    const FleetColor fleetColors[]={teal,yellow,fleetRed,gravel};
    // Drive the same call sites registered with the loader. A copied
    // palette pair must work in both bucket passes. Gray is the original
    // material returned if the game cannot resolve a tint.
    auto checkToolPaint=[&](FleetColor expected){
        Ptr map=rentalPaint(w,2);
        checkColor(map,expected);
        Ptr pair[]={map,specs[2]},other[]={1234,specs[2]};
        assert(drawArea && read<FleetColor>(drawArea(5,6,Ptr(pair)))==expected);
        assert(drawArea(5,6,Ptr(other))==Ptr(&unpainted));
        for(auto draw:drawTool){
            assert(draw && read<FleetColor>(draw(5,6,7,Ptr(pair)))==expected);
            assert(draw(5,6,7,Ptr(other))==Ptr(&unpainted));
        }
        // The very next draw is a personal vehicle. Even a stale copy
        // of the last tool's pair must then use the original material.
        assert(rentalPaint(w,0)==1234 && drawArea(5,6,Ptr(pair))==Ptr(&unpainted));
        for(auto draw:drawTool)assert(draw(5,6,7,Ptr(pair))==Ptr(&unpainted));
    };
    auto testSetup=[&](string model,string accessory,bool tilt,bool refuse){
        returned.clear();checks241=equips241=0;rejectTool=refuse;tiltInstalled=false;
        Str vehicle{model.c_str(),model.size(),{}},toolKey{accessory.c_str(),accessory.size(),{}};
        specs[1]=Ptr(&vehicle);specs[2]=Ptr(&toolKey);
        g.items[model]={model,model,100000};
        for(auto k:{string(standardTool(model)),accessory,string("tiltrotator")})
            g.items[k]={k,k,100000,Category::Attachments};
        g.buy(model,g.book->rentalPrice(g.items.at(model),1),Hire);flush();
        auto ix=g.book->leases.rbegin()->first;
        auto prefix=std::to_string(ix)+"/";
        if(accessory!=standardTool(model)){g.buy(prefix+accessory,50000,HirePart);flush();}
        if(tilt){g.buy(prefix+"tiltrotator",50000,HirePart);flush();}
        auto& rental=g.book->leases.at(ix);
        g.buy(prefix+accessory+(tilt?"+tiltrotator":""),0,Dispatch);flush();
        assert(rental.pending && rental.instance.empty());
        advanceTick();advanceTick(0);
        assert(rental.pending && machines[1] && machines[2] && !checks241 && !equips241);
        if(tilt){advanceTick();assert(tiltInstalled && !checks241 && !equips241);}
        advanceTick();
        assert(checks241==1 && !rental.pending && !g.book->owns(g.self,accessory));
        if(refuse){
            assert(!equips241 && rental.ready() && rental.ticks==rentalTerm);
        }else{
            assert(equips241==1 && rental.part==accessory && rental.tilt==tilt && rental.anchor==clock241);
            assert(rental.instance==dispatchLabels[1] && rental.tools.at(accessory).instance==dispatchLabels[2]);
            advanceTick();assert(rt.rentalPieces.size()==2);
            checkColor(rentalPaint(w,1),teal);
            checkToolPaint(teal);
            assert(!personalCandidate<0>(w,1) && !personalCandidate<3>(w,2));
            SV attachmentRow{accessory.size(),accessory.c_str()};
            assert(!personalRow<0>(&attachmentRow) && !personalRow<1>(&attachmentRow));
            if(accessory=="excavator_bucket" || accessory=="large_bucket"){
                auto& part=rental.tools.at(accessory);
                auto original=part.instance;
                store(fixtureTool+layout.carrier,Ptr(0));
                g.buy(part.actionKey(ix,accessory),0,ToolDespawn);flush();advanceTick();
                assert(!machines[2] && part.instance.empty() && rentalPaint(w,2)==1234);
                returned.clear();g.buy(part.actionKey(ix,accessory),0,ToolRespawn);flush();
                advanceTick();advanceTick();
                assert(machines[2] && part.instance!=original && machines[1]==fixtureBody);
                checkToolPaint(teal);
                puts("PASS included bucket uses rental RGB after Despawn and loose Spawn without paint menu rows.");
            }
            if(accessory=="planing_bucket"){
                auto playerPos=fake.PlayerPos;
                auto pool=g.book->pool;
                auto& t=rental.tools.at(accessory);
                auto tag=rental.toolNumber(ix,accessory);
                auto key=t.actionKey(ix,accessory);
                assert(!tag.empty() && tag!=rentalNumber(ix));
                // Use the reported host and guest walker positions with
                // the excavator and bucket from the same captured frame.
                store(fixtureBody+excavator.position,WorldPoint{30.914,31.543,64.022});
                store(fixtureTool+bucket.position,WorldPoint{34.016,33.614,59.931});
                store(fixtureBody+excavator.up,Axis{0,1,0,0});
                store(fixtureTool+layout.carrier,fixtureBody);
                double up=0;assert(chassisUp(fixtureBody,up) && up==1.);
                assert(rentalToolLocation(ix,accessory,t).lease==ix);
                assert(!rentalMountEmpty(ix,rental));
                fake.PlayerPos=+[](Ptr,double* p){
                    p[0]=rt.g.host?38.323:40.410;p[1]=30.770;p[2]=rt.g.host?61.379:72.033;
                    return 1;
                };
                auto rendered=[&](int count){
                    projections=0;ImGui::NewFrame();
                    auto list=ImGui::GetBackgroundDrawList();int v=list->VtxBuffer.Size;
                    drawRentalNumbers(w,1,ImGui::GetFont());
                    assert(projections==count && (list->VtxBuffer.Size>v)==(count>0));
                    ImGui::Render();
                };
                rendered(1);g.host=false;rendered(1);
                store(fixtureBody+excavator.up,Axis{});rendered(1);
                assert(!chassisUp(fixtureBody,up)); // tags do not require a valid roll sample
                store(fixtureTool+layout.carrier,Ptr(0));
                assert(rentalToolLocation(ix,accessory,t).state==ToolLocation::Loose);rendered(2);
                {
                    auto savedEye=read<tagView::Eye>(w+layout.camera);
                    tagView::Eye mainEye{33,34,76,0,0,0,75};
                    store(w+layout.camera,mainEye);
                    tagView::history.enable(true);
                    auto points=[&](float yaw,float tilt){
                        auto head=mainEye;head.yaw=yaw;head.x+=.24;
                        auto size=ImGui::GetIO().DisplaySize;
                        auto view=makeView(head,tilt,size.x/size.y);
                        feedView(view);projections=0;
                        ImGui::NewFrame();
                        auto list=ImGui::GetBackgroundDrawList();int first=list->VtxBuffer.Size;
                        drawRentalNumbers(w,1,ImGui::GetFont());
                        assert(!projections); // no fallback for a point outside the tracked view
                        if(yaw>2)assert(list->VtxBuffer.Size==first);
                        else{
                            ImVec2 expected;
                            assert(view.pixel(30.914,35.193,64.022,size,expected));
                            bool near=false;
                            for(int j=first;j<list->VtxBuffer.Size;++j){
                                auto p=list->VtxBuffer[j].pos;
                                if(std::abs(p.x-expected.x)<3 && std::abs(p.y-expected.y)<3)near=true;
                            }
                            assert(near);
                        }
                        int n=list->VtxBuffer.Size-first;
                        ImGui::Render();
                        return n;
                    };
                    int pair=points(.12f,.22f);
                    store(fixtureTool+layout.carrier,fixtureBody);
                    int single=points(.12f,.22f);assert(pair>single && single>0);
                    store(fixtureTool+layout.carrier,Ptr(0));
                    assert(points(2.5f,0)==0);
                    assert(points(0,0)>single);
                    tagView::history.enable(false);
                    store(w+layout.camera,savedEye);
                    rendered(2);
                    puts("PASS guest tracked tag pixel, loose tool, hidden mounted tool, rear rejection without ghost labels, recenter and stock fallback.");
                }
                assert(rentalMountEmpty(ix,rental));
                nativeTools[0]=0;rendered(1);nativeTools[0]=fixtureTool;
                std::swap(machines[0],machines[2]);rendered(1);std::swap(machines[0],machines[2]);
                store(fixtureTool+layout.carrier,machines[0]);
                auto oldName=personal.name;auto oldType=specs[0];
                specs[0]=specs[1];personal.name={"excavator_3",11,{}};
                g.items[model].title="Excavator";
                g.book->people.at(1).owns.insert(model);
                seats[0]=1;sims[0]=1; // a different driver does not change the owner
                assert(rentalToolLocation(ix,accessory,t).machine=="Excavator · Tim");rendered(1);
                g.host=true;rendered(1);fake.PlayerPos=playerPos;
                // If a changed group would remove the carrier, refuse it.
                std::array<unsigned char,160> group{};
                auto p=Ptr(group.data());size_t member=0;
                store(w+layout.rental.groups,p);store(p+layout.rental.groupKey,size_t(2));
                store(p+layout.rental.members,Vec{Ptr(&member),Ptr(&member)+8,Ptr(&member)+8});
                // A tool's group must never color the personal machine carrying it.
                SiteRoster groupList;assert(groupList.load(w));
                bindPieces(w,groupList,2,ix);
                assert(!rt.rentalPieces.count(0) && rentalPaint(w,0)==1234);
                checkToolPaint(teal);
                assert(!returnRental(w,t.instance,accessory) && machines[0] && machines[2] && returned.empty());
                store(w+layout.rental.groups,Ptr(0));
                const auto started=rental.anchor;
                const auto beforeOff=fixtureOff;
                auto first=t.instance;
                g.buy(key,0,ToolRespawn);flush();
                assert(!t.requester && t.instance==first && machines[2] && returned.empty());
                store(fixtureTool+layout.carrier,Ptr(0));
                // The driver picks it up while the accepted request is being written.
                g.buy(key,0,ToolRespawn);flush();assert(t.requester==1);
                store(fixtureTool+layout.carrier,machines[0]);advanceTick();advanceTick();
                assert(!t.requester && t.instance==first && machines[2] && returned.empty());
                assert(t.actionKey(ix,accessory)!=key && g.book->previous.empty());
                store(fixtureTool+layout.carrier,Ptr(0));
                g.buy(t.actionKey(ix,accessory),0,ToolRespawn);flush();assert(t.requester==1);
                advanceTick();assert(machines[0]==Ptr(&personal) && seats[0] && !machines[2] && machines[1]==fixtureBody);
                assert(returned==std::set<size_t>{2} && fixtureOff==beforeOff);
                returned.clear();store(fixtureTool+layout.carrier,Ptr(0));advanceTick();advanceTick();
                assert(!t.requester && t.instance==dispatchLabels[2] && rental.toolNumber(ix,accessory)==tag);
                assert(rentalToolLocation(ix,accessory,t).state==ToolLocation::Loose && equips241==1);
                assert(!personalCandidate<2>(w,2));
                store(fixtureTool+layout.carrier,machines[0]);
                g.buy(t.actionKey(ix,accessory),0,ToolDespawn);flush();advanceTick();
                assert(machines[2] && !t.instance.empty() && returned.empty());
                store(fixtureTool+layout.carrier,Ptr(0));
                g.buy(t.actionKey(ix,accessory),0,ToolDespawn);flush();advanceTick();
                assert(!machines[2] && !t.requester && t.instance.empty() && seats[0] && machines[0]==Ptr(&personal));
                assert(returned==std::set<size_t>{2} && fixtureOff==beforeOff);returned.clear();
                g.buy(t.actionKey(ix,accessory),0,ToolRespawn);flush();advanceTick();advanceTick();
                assert(t.instance==dispatchLabels[2] && rental.anchor==started && g.book->pool==pool && equips241==1);
                checkToolPaint(teal);
                store(fixtureTool+layout.carrier,machines[0]);
                advanceTick(rentalTerm);advanceTick();
                assert(!g.book->leases.count(ix) && machines[0]==Ptr(&personal) && seats[0] &&
                       !machines[1] && !machines[2] && fixtureOff==beforeOff+1);
                store(fixtureTool+layout.carrier,Ptr(0));seats[0]=0;sims[0]=0;
                personal.name=oldName;specs[0]=oldType;g.book->people.at(1).owns.erase(model);
                puts("PASS excavator tag from both walkers, loose and mounted bucket, buyer vs driver, blocked mounted clicks, pickup during flush, loose tool return, spawn and expiry.");
                return;
            }
            if(tilt){
                // The only sold machine in this fixture has a separate slot.
                store(w+layout.controlledKind,U(0));
                assert(rentalVacant(rental));
                auto left=rental.left(g.rentalClock);
                auto oldKey=prefix+rental.instance,oldTool=rental.tools.at(accessory).instance;
                auto pool=g.book->pool;
                moveRental(ix,rental,RentalRespawn);flush();
                assert(rental.pending && rental.ticks==left && rental.part==accessory && rental.tilt);
                assert(g.book->previous.size()==1 && g.book->previous.begin()->second.tools.at(accessory).instance==oldTool);
                advanceTick();
                assert(!machines[1] && !machines[2] && g.book->previous.empty());
                returned.clear();
                advanceTick();advanceTick();
                assert(!rental.pending && prefix+rental.instance!=oldKey && rental.tools.at(accessory).instance!=oldTool);
                assert(rental.left(g.rentalClock)==left && equips241==2 && tiltInstalled);
                g.buy(oldKey,0,RentalDespawn);flush();
                assert(!rental.ready() && machines[1] && machines[2]);
                advanceTick(90);moveRental(ix,rental,RentalDespawn);flush();
                assert(rental.ready() && rental.ticks==left-90 && rental.options.count(accessory));
                advanceTick();
                assert(!machines[1] && !machines[2] && g.book->pool==pool && machines[0]==Ptr(&personal));
                advanceTick(900);assert(rental.left(g.rentalClock)==left-991);
                returned.clear();
                g.buy(prefix+accessory+"+tiltrotator",0,Dispatch);flush();advanceTick();advanceTick();
                assert(!rental.pending && rental.left(g.rentalClock)==left-993 && equips241==3);
                puts("PASS occupied refusal, exact host Respawn, fitted setup, stale key refusal, Despawn and pickup keep counting and personal slot survives.");
            }
            advanceTick(rentalTerm);advanceTick();assert(!g.book->leases.count(ix));
        }
        assert(machines[0]==Ptr(&personal) && !machines[1] && !machines[2]);
    };
    testSetup("excavator","excavator_bucket",false,false);
    testSetup("large_loader","large_bucket",false,false);
    testSetup("excavator","breaker",true,false);
    testSetup("large_loader","forks",false,true);
    testSetup("excavator","planing_bucket",false,false);
    {
        auto prevPool=g.book->pool;
        auto off=fixtureOff;
        returned.clear();rejectTool=false;
        Str toolKey{"planing_bucket",14,{}};
        specs[2]=Ptr(&toolKey);store(fixtureTool+layout.carrier,Ptr(0));
        g.buy("ironhorn/planing_bucket",50000,HireLoose);flush();
        auto id=g.book->leases.rbegin()->first;
        auto& lease=g.book->leases.at(id);
        assert(lease.standalone && !lease.counting() && g.book->pool==prevPool-50000);
        advanceTick(800);advanceTick(0);
        assert(machines[2] && !machines[1] && lease.counting() && lease.left(g.rentalClock)==rentalTerm);
        assert(rt.rentalTools.count({id,"planing_bucket"}) && !rt.rentalRoots.count(id));
        assert(leasedPiece(w,2) && !personalCandidate<0>(w,2));
        auto& part=lease.tools.at("planing_bucket");
        assert(part.instance==dispatchLabels[2]);
        checkToolPaint(teal);
        // The engine can recycle the same slot and body between roster scans.
        auto original=read<Str>(fixtureTool+8);
        store(fixtureTool+8,Str{"personal_2",10,{}});
        assert(rentalPaint(w,2)==1234);
        store(fixtureTool+8,original);
        g.buy(part.actionKey(id,"planing_bucket"),0,ToolDespawn);flush();
        advanceTick(120);assert(!machines[2] && lease.left(g.rentalClock)==rentalTerm-120 && !part.requester);
        returned.clear();g.buy(part.actionKey(id,"planing_bucket"),0,ToolRespawn);flush();
        advanceTick();advanceTick();assert(machines[2] && lease.left(g.rentalClock)==rentalTerm-122);
        checkToolPaint(teal);
        assert(g.fleet.set(0,"[0.101, 0.202, 0.303]"));checkToolPaint({.101f,.202f,.303f});
        g.fleet={};
        store(fixtureTool+layout.carrier,machines[0]);advanceTick(rentalTerm-122);advanceTick();
        assert(!g.book->leases.count(id) && !machines[2] && machines[0]==Ptr(&personal) && fixtureOff==off);
        assert(g.book->pool==prevPool-50000);
        puts("PASS Near Forward Station delivery, exact tag, Despawn, respawn, expiry on personal carrier and one charge.");
    }
    {
        string model="unit_mod";
        returned.clear();rejectTool=false;
        Str vehicle{model.c_str(),model.size(),{}};
        specs[1]=Ptr(&vehicle);specs[2]=0;
        g.items[model]={model,model,0,Category::Vehicles,false,true};
        Record price;price.kind=Price;put(price.name,"auto");put(price.key,model);price.money=9000000;
        assert(g.enqueue(price));flush();
        assert(g.rentalOffer(rentalCompanies[1],g.items.at(model)));
        auto rate=g.book->rentalPrice(g.items.at(model),1,&rentalCompanies[1]);
        assert(rate==4500000 && g.book->pool>=rate);
        g.buy(model,rate,Hire);flush();assert(!g.book->leases.empty());
        auto number=g.book->leases.rbegin()->first;
        g.buy(std::to_string(number)+"/",0,Dispatch);flush();advanceTick();advanceTick();
        auto& unit=g.book->leases.at(number);
        assert(unit.company==&rentalCompanies[1] && !unit.pending && !unit.instance.empty());
        assert(rt.rentalRoots.at(number).index==1 && !personalCandidate<0>(w,1));
        auto paint=rentalPaint(w,1);
        checkColor(paint,yellow);
        g.host=false;g.advertisedMode=1;
        assert(rentalPaint(w,1)==paint && rentalPaint(w,0)==1234);
        g.host=true;g.advertisedMode=-1;
        auto savedCompany=unit.company;
        for(auto index:{0,2,3}){
            unit.company=&rentalCompanies[index];
            auto other=rentalPaint(w,1);assert(other!=paint);
            auto expected=fleetColors[index];
            checkColor(other,expected);checkColor(paint,yellow);
            g.host=false;g.advertisedMode=1;
            checkColor(rentalPaint(w,1),expected);
            g.host=true;g.advertisedMode=-1;
        }
        unit.company=savedCompany;
        assert(rentalPaint(w,1)==paint && rentalPaint(w,0)==1234);
        puts("PASS Blackridge yellow, Redstone red and Gravel Creek gray across all paint areas, guest and same-model fleets.");
        // Deliver an independent tool and move it between a different
        // rental and a personal machine. Exercise each possible issuer.
        Str toolKey{"planing_bucket",14,{}};
        specs[2]=Ptr(&toolKey);store(fixtureTool+layout.carrier,Ptr(0));
        g.buy("ironhorn/planing_bucket",50000,HireLoose);flush();
        auto otherId=g.book->leases.rbegin()->first;
        assert(otherId!=number);
        auto& loose=g.book->leases.at(otherId);
        advanceTick();advanceTick();
        assert(loose.standalone && machines[2] && rt.rentalPieces.at(2).lease==otherId);
        auto provider=loose.company;
        for(bool host:{true,false}){
            g.host=host;g.advertisedMode=host?-1:1;
            if(!host){
                // The guest roster must stay clear until the complete
                // journal has arrived and a current host reply exists.
                g.total=uint32_t(g.book->journal.size()+1);
                rentalTick(w);
                assert(!g.ready() && rt.rentalPieces.empty());
                g.total=uint32_t(g.book->journal.size());g.lastReply=g.current;
            }
            assert(g.ready());
            for(size_t i=0;i<4;++i){
                loose.company=&rentalCompanies[i];
                unit.company=&rentalCompanies[(i+1)%4];
                for(Ptr mount:{Ptr(0),machines[1],machines[0]}){
                    store(fixtureTool+layout.carrier,mount);
                    rt.rentalRevision=0;rentalTick(w);
                    assert(rt.rentalPieces.at(2).lease==otherId && rt.rentalPieces.at(1).lease==number);
                    checkToolPaint(fleetColors[i]);
                    checkColor(rentalPaint(w,1),fleetColors[(i+1)%4]);
                    assert(g.fleet.set(i,"[.03, .40052, 1]"));
                    checkToolPaint(FleetColor{.03f,.40052f,1.f});
                    checkColor(rentalPaint(w,1),fleetColors[(i+1)%4]);
                    assert(g.fleet.set((i+1)%4,"[1, 0.2, 0.3]"));
                    checkColor(rentalPaint(w,1),FleetColor{1.f,.2f,.3f});
                    assert(rentalPaint(w,0)==1234);
                    g.fleet={};
                }
            }
        }
        loose.company=provider;unit.company=savedCompany;g.host=true;g.advertisedMode=-1;
        store(fixtureTool+layout.carrier,Ptr(0));
        puts("PASS independent rental tool keeps each fleet color loose, on other rental and personal carrier, host and guest.");
        advanceTick(rentalTerm);advanceTick();advanceTick();advanceTick();
        assert(!g.book->leases.count(otherId) && !machines[2]);
        assert(!g.book->leases.count(number) && !machines[1] && machines[0]==Ptr(&personal));
        puts("PASS Blackridge mod delivery, exact instance, personal list exclusion and expiry.");
    }
    rejectTool=false;fixtureTool=0;
    puts("PASS exact machine and tool slots, default buckets, tiltrotator plus breaker, refused tool rollback, expiry and separate personal copy.");
    // An abandoned rental is already on its side on reload. The first
    // station action forces a host sample, commits the incident and prompts.
    vector<uint8_t> emptyCab(0x8000);fixtureBody=Ptr(emptyCab.data());
    Layout::Basis chassis{};
    for(auto& b:layout.bases)if(!b.spec && b.table)chassis=b;
    store(fixtureBody,Ptr(fake.game+chassis.table));store(fixtureBody+chassis.up,Axis{1,0,0,0});
    specs[1]=Ptr(&type);specs[2]=0;returned.clear();g.current=nowMs;
    g.buy("dozer",g.book->rentalPrice(g.items.at("dozer"),1),Hire);flush();
    id=g.book->leases.rbegin()->first;
    g.buy(std::to_string(id)+"/",0,Dispatch);flush();advanceTick();advanceTick();
    auto& copy=g.book->leases.at(id);
    // No extra numbers for incidental paint pieces on a rental.
    // The driver position, not a free camera, sets the exact 3-D cutoff.
    assert(chassis.position && rt.rentalPieces.count(1));
    assert(rt.rentalRoots.size()==1 && rt.rentalRoots.at(id).index==1);
    auto playerPos=fake.PlayerPos;
    fake.PlayerPos=+[](Ptr site,double* v){
        assert(site==rt.site);v[0]=v[1]=v[2]=0.;return 1;
    };
    auto checkTag=[&](WorldPoint p,bool expected){
        store(fixtureBody+chassis.position,p);
        ImGui::NewFrame();projections=0;
        auto d=ImGui::GetBackgroundDrawList();int count=d->VtxBuffer.Size;
        drawRentalNumbers(w,1.f,ImGui::GetFont());
        assert((d->VtxBuffer.Size>count)==expected && projections==int(expected || projectionBehind));
        ImGui::Render();
    };
    checkTag({15,0,20},true);checkTag({15,.01,20},false);checkTag({15,0,20.001},false);
    projectionBehind=true;checkTag({15,0,20},false);projectionBehind=false;
    g.host=false;checkTag({15,0,20},true);
    assert(setTagDistance("  42.5  "));
    checkTag({0,0,42.5},true);checkTag({0,0,42.5001},false);
    assert(setTagDistance("10"));checkTag({15,0,20},false);
    rentalTagDistance=defaultTagDistance;g.host=true;
    // Even a repeated paint slot for one machine must project only once.
    machines[2]=machines[1];rt.rentalPieces[2]=rt.rentalPieces.at(1);
    checkTag({15,0,20},true);
    machines[2]=0;rt.rentalPieces.erase(2);
    // Two live copies of the same model have different numbers. Grouping
    // both under one paint entry cannot replace either primary vehicle.
    vector<uint8_t> other=emptyCab;
    auto second=Ptr(other.data());
    g.buy("dozer",g.book->rentalPrice(g.items.at("dozer"),1),Hire);flush();
    auto nextId=g.book->leases.rbegin()->first;
    assert(nextId!=id);
    g.buy(std::to_string(nextId)+"/",0,Dispatch);flush();
    auto& secondLease=g.book->leases.at(nextId);
    Record secondSpawn;secondSpawn.kind=Placed;secondSpawn.request=nextId;
    secondSpawn.user=g.rentalClock;secondSpawn.money=secondLease.ticks;
    put(secondSpawn.key,copy.instance);
    assert(!g.book->validEvent(secondSpawn,g.book->maps.at(g.book->stage-1).stamp));
    put(secondSpawn.key,rentalLabel(secondLease.model,g.contractNumber,secondLease.dispatchId));
    assert(g.enqueue(secondSpawn));flush();
    assert(!secondLease.instance.empty() && secondLease.instance!=copy.instance);
    // The native object owns its name after the ledger has cleared the instance.
    store(second+8,Str{secondSpawn.key,strlen(secondSpawn.key),{}});
    store(second+chassis.position,WorldPoint{15,0,20});
    specs[2]=specs[1];machines[2]=second;
    rt.rentalRevision=0;rentalTick(w);
    assert(rt.rentalRoots.size()==2 && rt.rentalRoots.at(id).index==1 &&
           rt.rentalRoots.at(nextId).index==2 && rentalNumber(id)!=rentalNumber(nextId));
    rt.rentalPieces[2]=rt.rentalPieces.at(1);projections=0;
    ImGui::NewFrame();drawRentalNumbers(w,1.f,ImGui::GetFont());ImGui::Render();
    assert(projections==2);
    assert(rentalVacant(secondLease));moveRental(nextId,secondLease,RentalDespawn);flush();
    assert(secondLease.ready());advanceTick();
    assert(secondLease.ready() && !machines[2]);specs[2]=0;
    rt.rentalRevision=0;rentalTick(w);
    assert(rt.rentalRoots.size()==1 && rt.rentalRoots.count(id));
    puts("PASS two same-model rental tags, one per lease, configurable local range on guest and duplicate piece suppression.");
    std::swap(machines[0],machines[1]);checkTag({15,0,20},false);std::swap(machines[0],machines[1]);
    store(fixtureBody+chassis.position,WorldPoint{});fake.PlayerPos=playerPos;
    puts("PASS one active rental tag at 25 m, 3-D distance rejection, rear projection rejection and stale slot suppression.");
    g.rescueSupported=true;g.sampleRentals=sampleRentals;
    assert(g.edit(RescueRule,1));flush();
    auto balance=g.book->balance(1);pool=g.book->pool;
    moveRental(id,copy,RentalDespawn);flush();
    assert(g.recovery.lease==id && g.recovery.despawn && g.incident() &&
           !strcmp(g.incident()->name,"tipped") && g.book->pool==pool);
    store(fixtureBody+chassis.up,Axis{0,1,0,0});sampleRentals();flush();resumeRecovery(w);
    assert(!g.recovery.serial && !g.book->incidents.count(copy.instance) && g.book->pool==pool);
    store(fixtureBody+layout.engineProbes,int8_t(1));sampleRentals();flush();
    moveRental(id,copy,RentalRespawn);assert(!g.recovery.serial && !g.sent && g.todo.empty());
    moveRental(id,copy,RentalDespawn);
    assert(g.recovery.lease==id && g.recovery.despawn && !strcmp(g.incident()->name,"flooded"));
    g.recovery.checked=true;assert(g.confirmRecovery());flush();
    assert(copy.ready() && !copy.offsiteClock && g.book->balance(1)==balance && g.book->pool==pool-rescueFee);
    puts("PASS unoccupied tipped rental at first click, free righting, verified flooded Despawn charged to pool.");
    fixtureBody=0;returned.clear();std::swap(prior,rt);
    puts("PASS host dispatch, occupied rental, immutable paint, profile isolation, exact saved tick, dismount at expiry, same-model personal vehicle retained.");
}

static void equipmentFixture(Ptr w){
    auto& g=rt.g;
    assert(layout.fleet && layout.fleet.findTask==4 && layout.fleet.machineTasks==0x288019);
    assert(g.ready() && g.host && g.configurable() && g.headerBytes && g.book->stage==1);
    auto oldDefs=read<Vec>(w+layout.taskDefs),oldStates=read<Vec>(w+layout.taskStates);
    auto oldTime=g.current;
    struct Row {const char* model;const char* name;};
    const Row rows[]={
        {"truck","truck_1"},{"forward_station","mobile_shop"},{"feeder","feeder"},
        {"wheeled_crusher","crush"},{"screener","screen"},{"mod_belt","belt"},
        {"excavator_bucket","excavator_2"},{"large_loader","part_of_other_machine"},
        {"dozer","assigned_bulldozer"},{"excavator","excavator_5"},{"hauler","hauler"},
        {"trailer","tipping"},{"bale_trailer","bales"},{"mod_trailer","lowboy"},
        {"hooklift","hooklift_2"},{"hooklift","hooklift_3"},{"compactor","roller_2"},
        {"compactor","roller_3"},{"large_loader","large_loader_2"},{"large_loader","large_loader_3"},
        {"dozer","bought"},{"excavator","newly_delivered"},{"unknown","dozer"},
        {"hauler","seated"},{"dozer","bucket_detached"},{"cz_580_paver","grader"},
        {"dirtbike","bike"},{"snowmobile","sled"},{"bandvagn","carrier"},{"flatrack","box"}
    };
    constexpr size_t count=std::size(rows);
    Ptr machines[count]{},specs[count]{};Str classes[count]{};
    struct Body {Ptr table;Str name;} bodies[count]{};
    uint8_t state[count]{},seats[count]{};int sims[count]{};
    for(size_t i=0;i<count;++i){
        classes[i]={rows[i].model,strlen(rows[i].model),{}};
        bodies[i].name={rows[i].name,strlen(rows[i].name),{}};
        machines[i]=Ptr(&bodies[i]);specs[i]=Ptr(&classes[i]);
    }
    state[20]=2;state[21]=1;seats[23]=1;
    g.items["mod_belt"]={"mod_belt","Portable Conveyor",0,Category::Trailers};
    auto use=[&](U off,auto& array){
        Ptr start=Ptr(array);store(w+off,Vec{start,start+sizeof array,start+sizeof array});
    };
    use(layout.machines,machines);use(layout.fleet.descriptors,specs);use(layout.spawnState,state);
    use(layout.occupied,seats);use(layout.simulators,sims);
    struct Need {U kind;const char* target;};
    const Need jobs[]={{21,"assigned_bulldozer"},{4,"excavator_5"},{3,"hauler"},{21,"hooklift_2"},
        {4,"compactor"},{0,"large_loader"},{1,"grader"},{19,"bike"},{15,"sled"},{21,"carrier"}};
    vector<uint8_t> defs(std::size(jobs)*layout.definitionStride),states(std::size(jobs)*layout.stateStride);
    for(size_t j=0;j<std::size(jobs);++j){
        Ptr row=Ptr(defs.data())+j*layout.definitionStride;
        store(row,jobs[j].kind);store(row+layout.fleet.taskMachine,Str{jobs[j].target,strlen(jobs[j].target),{}});
    }
    auto mark=[&](size_t j,uint8_t flag){states[layout.stateStride*j]=flag;};
    mark(9,1);
    auto tasks=[&](U off,auto& v){auto a=Ptr(v.data());store(w+off,Vec{a,a+v.size(),a+v.size()});};
    tasks(layout.taskDefs,defs);tasks(layout.taskStates,states);
    auto pass=[&](){g.current+=1100;filterSiteEquipment(w);};
    returned.clear();unsafe={24};
    auto mode=[&](bool loader,bool native){
        networkSession=loader;
        store(w+layout.netActive,uint8_t(native));
        store(w+layout.netHost,uint8_t(native));
        auto clock=g.current;
        assert(ensure(w) && g.host && g.local==0);
        g.current=clock;
        assert(rt.multiplayerHost==(loader && native));
    };
    // Solo is also slot zero. Exercise both directions of a session transition.
    mode(false,false);pass();pass();
    mode(false,true);pass();
    mode(true,false);pass();
    assert(returned.empty() && !rt.siteFleet.captured && !rt.siteFleet.next);
    mode(true,true);
    auto number=g.contractNumber;
    g.contractNumber=0;pass();g.contractNumber=number;
    g.host=false;pass();g.host=true;
    g.book->enabled=false;pass();g.book->enabled=true;
    auto binding=layout.fleet;layout.fleet={};pass();layout.fleet=binding;
    mark(4,2);pass();mark(4,0);
    assert(returned.empty() && !rt.siteFleet.captured);
    auto rev=g.book->journal.size();auto cash=g.book->balance(g.self);
    pass();
    const std::set<size_t> expected={8,9,10,11,12,13,15,19,25,28};
    assert(returned==expected);
    // A new order reusing a slot and personal spawns are outside the sweep.
    machines[8]=Ptr(&bodies[8]);state[8]=2;
    mark(3,1);mark(4,1);mark(5,1);seats[23]=0;unsafe.clear();
    state[26]=2;mark(7,1);
    mode(false,false);pass();assert(returned==expected);
    mode(true,true);
    pass();
    assert(returned.size()==expected.size()+6);
    for(auto id:{14,16,17,18,23,24})assert(!machines[id]);
    mark(8,1);pass();assert(!machines[27] && returned.size()==expected.size()+7);
    assert(machines[8] && machines[20] && machines[21] && machines[26]);
    assert(g.book->journal.size()==rev && cash==g.book->balance(g.self));
    for(auto field:{layout.machines,layout.fleet.descriptors,layout.spawnState,layout.occupied,layout.simulators})store(w+field,Vec{});
    store(w+layout.taskDefs,oldDefs);store(w+layout.taskStates,oldStates);
    rt.siteFleet={};g.current=oldTime;g.items.erase("mod_belt");returned.clear();
    puts("PASS solo keeps all equipment, multiplayer host removes eligible machines, delayed removal stops outside multiplayer.");
}
static unsigned sessions=0;
static void logStub(const char*,const char* fmt,...){
    if(!strncmp(fmt,"Map session ready.",18))++sessions;
    if(strncmp(fmt,"F10 ",4))return;
    va_list args;va_start(args,fmt);
    std::cout<<"Simulated session: ";vprintf(fmt,args);std::cout<<"\n";va_end(args);
}
// Use non-overlapping buffers matching the register's native key, row and
// save spans, plus the actual loader callback and the regular ensure path.
static void registerFixture(Ptr w,Image& image){
    assert(menu::binding.decodeSave && menu::binding.dropSave);
    auto sample=temp/"selected.save";
    std::ofstream(sample,std::ios::binary)<<"DIGSAVEG("<<string(50,'x');
    assert(menu::savedTasks(sample).label()=="20%" && decodeCalls==releaseCalls);
    std::ofstream(sample,std::ios::binary)<<"DIGSAVEGx"<<string(50,'x');
    assert(!menu::savedTasks(sample).known && decodeCalls==releaseCalls);
    std::filesystem::remove(sample);
    auto savedPath=path;
    auto& desk=menu::desk;
    desk={};menu::sites.clear();menu::refresh=0;menu::pending=menu::reload=false;
    auto folder=temp/"DirtTownMoneyMatters"/"Contracts";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(temp/"saves");
    std::filesystem::create_directories(temp/"sites");
    for(auto name:{"one.toml","two.toml"})
        std::ofstream(temp/"sites"/name)<<"[mission]\n[[mission.task]]\ntype='fill'\n";
    std::ofstream(temp/"sites"/"empty.toml")<<"[mission]\nname='A sandbox'\n";
    std::ofstream(temp/"saves"/"test_old.save")<<"DIGSAVEG"<<string(40,'x');
    auto callback=menu::original;
    menu::original=[](Ptr out,Ptr,Ptr)->Ptr{
        unsigned front=tickets[0],back=tickets[1],line=arrows;
        menu::drawTicket<1>(77,9,0xdead1234cafef00dULL,2.75f,false);
        menu::drawTicket<0>(77,9,0xdead1234cafef00dULL,2.75f,true);
        menu::drawArrow(71,15,29,3.25f,96,101,0x12345678);
        const unsigned visible=!(menu::visible && menu::desk.enabled && menu::ticketReady);
        assert(tickets[0]==front+visible && tickets[1]==back+visible && arrows==line+visible);
        memset((void*)out,0,64);return out;
    };
    std::wstring keys[]={L"sites/one",L"sites/two"};
    string titles[]={"FLOWER HILL","TEST"},files[]={"test.save","test_old.save"};
    uint8_t rawKeys[80]{},rawRows[416]{},rawFiles[336]{},out[64]{};
    Vec rows{Ptr(rawRows),Ptr(rawRows)+416,Ptr(rawRows)+416};
    Vec ids{Ptr(rawKeys),Ptr(rawKeys)+80,Ptr(rawKeys)+80};
    Vec saves{Ptr(rawFiles),Ptr(rawFiles)+336,Ptr(rawFiles)+336};
    for(int i=0;i<2;i++){
        store(ids.start+i*40,Str{(char*)keys[i].data(),keys[i].size(),{}});
        store(rows.start+i*208,Str{titles[i].data(),titles[i].size(),{}});
        store(saves.start+i*168,Str{files[i].data(),files[i].size(),{}});
    }
    store(rows.start+208+160,saves);
    vector<contract::Site> captured;assert(menu::capture(ids,rows,captured));
    assert(captured.size()==2 && captured[1].key=="sites/two" && captured[1].saves[1]=="test_old.save");
    auto invalid=ids;--invalid.end;assert(!menu::capture(invalid,rows,captured));
    auto malformed=rows;malformed.end-=208;assert(!menu::capture(ids,malformed,captured));
    auto& io=ImGui::GetIO();
    auto contextField=Ptr(fake.game+menu::binding.context);
    auto savedContext=read<Ptr>(contextField);
    store(contextField,ImGui::GetCurrentContext());
    auto originalFonts=fake.ImGui;
    auto gui=ImGui::GetCurrentContext();
    auto savedSize=io.DisplaySize;
    float savedScale=ImGui::GetStyle().FontScaleMain;
    io.DisplaySize={2560,1440};ImGui::GetStyle().FontScaleMain=1.25f;
    // The backdrop runs the normal tick callback, including a burst
    // before the first register frame. It must never own a map session.
    auto beforeSessions=sessions;
    assert(!rt.playing && !rt.initialized && !rt.site);
    for(int n=0;n<60;++n)tick(w);
    assert(sessions==beforeSessions && !ensure(w) && !rt.site);
    rowCalls=enablePresses=0;
    ImRect launcher;
    int extraButtons=0;
    float firstWidth=117;
    bool crowded=false;
    auto frame=[&](bool registerPage=true){
        nowMs+=20;
        ImGui::NewFrame();
        if(!rt.playing){
            for(int n=0;n<gui->FrameCount%4;++n)tick(w);
            money::callback(w);
            assert(!rt.site && !rt.g.io && !rt.initialized && !mouse);
        }
        if(supplyLogo){
            int calls=logoCalls;
            assert(menu::logoTexture(menuDevice)==&logoImage && logoCalls==calls+1);
        }
        ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("start screen",nullptr,0x20bb);
        auto parent=ImGui::GetCurrentWindow();
        ImDrawList* paper=nullptr;
        if(registerPage){
            ImGui::SetCursorScreenPos({io.DisplaySize.x==2560?1926.f:1450.f,160});
            ImGui::BeginChild("register",{402,630},ImGuiChildFlags_NavFlattened,0x88);
            ImGui::Selectable("FLOWER HILL");ImGui::EndChild();
            ImGui::SetCursorScreenPos({io.DisplaySize.x-300,io.DisplaySize.y-172});
            ImGui::BeginChild("chit",{270,135},ImGuiChildFlags_NavFlattened,0x98);
            ImGui::Selectable("New site");ImGui::EndChild();
            auto id=gui->LastItemData.ID;
            auto cursor=parent->DC.CursorPos;
            bool shown=menu::visible;
            bool missed=menu::lastFrame+1==gui->FrameCount && menu::launcherFrame!=menu::lastFrame;
            bool configuring=menu::view.admin || menu::view.rules || menu::view.ruleWarning;
            if(gui->FrameCount%2)ImGui::PushClipRect({1926,180},{2438,990},true);
            assert(menu::registerPage(Ptr(out),Ptr(&ids),Ptr(&rows))==Ptr(out));
            if(gui->FrameCount%2)ImGui::PopClipRect();
            if(!shown && menu::footerReady && !missed)assert(parent->DC.ChildWindows.Size==2);
            if(!configuring && shown){
                assert(gui->CurrentWindow==parent && parent->DC.ChildWindows.Size==3);
                auto child=parent->DC.ChildWindows.back();
                assert(child->ParentWindow==parent && child->Active && !child->Hidden);
                assert(child->ChildFlags==ImGuiChildFlags_NavFlattened);
                assert(parent->DC.CursorPos.x==cursor.x && parent->DC.CursorPos.y==cursor.y);
                assert(gui->LastItemData.ID==id);
                paper=child->DrawList;
                assert(paper->VtxBuffer.Size>800);
            }
            bool pending=menu::pending;
            auto before=rowCalls;
            uint8_t again[64]{};
            assert(menu::registerPage(Ptr(again),Ptr(&ids),Ptr(&rows))==Ptr(again));
            assert(!read<U>(Ptr(again)) && menu::pending==pending && before==rowCalls);
        }else ImGui::TextUnformatted("Settings");
        // The native paper is sized from the last button after switching
        // back to layer zero. Vary the preceding labels and button count.
        auto list=parent->DrawList;
        list->ChannelsSplit(2);list->ChannelsSetCurrent(1);
        ImGui::SetCursorScreenPos({firstWidth,io.DisplaySize.y-60});
        const auto em=ImGui::GetFontSize();
        gameButton("Settings",0,false,1.1f,nullptr,0);
        ImGui::SameLine(0,.5f*em);gameButton("Mods",0,false,1.1f,nullptr,0);
        ImGui::SameLine(0,.5f*em);gameButton("Quit",0,false,1.1f,nullptr,0);
        for(int index=0;index<extraButtons;++index){
            ImGui::SameLine(0,.5f*em);ImGui::PushID(index);
            gameButton("New option",0,false,1.1f,nullptr,0);ImGui::PopID();
        }
        auto last=gui->LastItemData;
        int countBefore=buttonCalls;
        menu::finishButtons(&list->_Splitter,list,0);
        assert(list->_Splitter._Current==0);
        if(registerPage && menu::footerReady){
            assert(buttonCalls==countBefore+1);
            launcher=moneyButton;
            assert(launcher.Min.x>=0 && launcher.Max.x<=io.DisplaySize.x);
            if(crowded){
                assert(launcher.Max.y<last.Rect.Min.y && gui->LastItemData.ID==last.ID);
            }else{
                assert(gui->LastItemData.ID==parent->GetID("Money Matters"));
                assert(launcher.Min.x>last.Rect.Max.x && launcher.Min.y==last.Rect.Min.y);
                assert(ImGui::GetItemRectMax().x==launcher.Max.x);
            }
        }else assert(buttonCalls==countBefore && gui->LastItemData.ID==last.ID);
        list->ChannelsMerge();
        ImGui::End();ImGui::Render();
        int count=0;
        for(auto list:ImGui::GetDrawData()->CmdLists)count+=int(list==paper);
        assert(count==int(paper!=nullptr));
    };
    auto point=[&](float x,float y){
        auto p=menu::sheet.point(x,y);
        io.AddMousePosEvent(p.x,p.y);frame();frame();
    };
    auto click=[&](float x,float y){
        point(x,y);
        io.AddMouseButtonEvent(0,true);frame();
        io.AddMouseButtonEvent(0,false);frame();
    };
    auto openClipboard=[&](){
        io.AddMousePosEvent(launcher.GetCenter().x,launcher.GetCenter().y);
        frame();frame();io.AddMouseButtonEvent(0,true);frame();
        io.AddMouseButtonEvent(0,false);frame();frame();assert(menu::visible);
    };
    frame();frame();assert(!menu::visible && !desk.enabled && desk.plan.number && !rowCalls);
    auto initialX=launcher.Min.x;
    extraButtons=3;frame();assert(launcher.Min.x>initialX);
    firstWidth+=80;frame();assert(launcher.Min.x>initialX+80);
    openClipboard();
    assert(!desk.enabled && rowCalls && enableId);
    auto draftBeforeClose=desk.plan.number;
    click(655,67);frame();assert(!menu::visible && !desk.enabled);
    extraButtons=0;firstWidth=117;frame();assert(launcher.Min.x==initialX);
    crowded=true;firstWidth+=io.DisplaySize.x-350-launcher.Min.x;
    frame();openClipboard();assert(!desk.enabled);
    click(655,67);assert(!menu::visible);
    crowded=false;firstWidth=117;
    menu::footerReady=false;frame();frame();
    click(91,24);frame();assert(menu::visible && !desk.enabled);
    click(655,67);assert(!menu::visible);
    frame();menu::footerReady=true;
    frame();frame(); // the normal row resumes once verified
    assert(!menu::visible);
    openClipboard();assert(!desk.enabled && desk.plan.number==draftBeforeClose);
    openClipboard();assert(!desk.enabled && desk.plan.number==draftBeforeClose);
    puts("PASS hidden disabled startup, native Money Matters after new buttons, red X, reopen and repeat open.");

    const auto draft=desk.plan.number;
    point(42,115);
    auto toggleId=enableId;
    for(int i=0;i<3000;++i){
        fake.ImGui=(i%5==0)?+[](MLImGui*)->int{return 0;}:originalFonts;
        frame();
        assert(gui->HoveredId==toggleId && gui->HoveredIdPreviousFrame==toggleId);
        assert(!gui->ActiveId && !enablePresses && !desk.enabled && desk.plan.number==draft);
    }
    fake.ImGui=originalFonts;
    // Interleave clicks with changing tick cadence, without moving or
    // settling the pointer between clicks. Observe the same hover IDs
    // as the game's sound logic and the actual mode in the ledger.
    assert(menu::sheet.enableBox().Contains({1150,152}));
    io.AddMousePosEvent(1150,152);
    for(int i=0;i<150;++i){
        if(i%5==1)io.AddMouseButtonEvent(0,true);
        if(i%5==2)io.AddMouseButtonEvent(0,false);
        frame();
        unsigned clicks=(i+3)/5;
        assert(gui->HoveredId==toggleId && gui->HoveredIdPreviousFrame==toggleId);
        assert(enablePresses==clicks && desk.enabled==bool(clicks%2));
        assert(desk.enabled==desk.editor.armed() && desk.enabled!=menu::sheet.muted);
    }
    assert(sessions==beforeSessions && enablePresses==30);
    puts("PASS 60 backdrop warmup ticks, 3000 idle frames, 30/30 clicks, zero hover changes or map sessions.");
    enablePresses=0;
    io.AddMouseButtonEvent(0,true);
    for(int i=0;i<240;++i){
        frame();
        assert(gui->ActiveId==toggleId && gui->HoveredId==toggleId && !enablePresses && !desk.enabled);
    }
    io.AddMouseButtonEvent(0,false);frame();
    assert(desk.enabled && !menu::sheet.muted && desk.editor.armed() && enablePresses==1);
    auto visible=tickets[0];
    for(int i=0;i<90;++i){frame();assert(desk.enabled && enablePresses==1);}
    assert(tickets[0]==visible && tickets[1]==visible && arrows==visible);
    menu::ticketReady=false;frame();assert(tickets[0]>visible);menu::ticketReady=true;
    click(151,115);assert(!desk.enabled && enablePresses==2 && menu::sheet.muted);
    visible=tickets[0];frame();
    assert(tickets[0]>visible && arrows==tickets[0] && tickets[1]==tickets[0]);
    puts("PASS rotating and active Job Ticket plus arrow omitted while enabled, restored when disabled, register and More Options preserved.");
    click(605,410);assert(desk.plan.jobs.empty());
    click(570,65);assert(!menu::view.admin);
    point(42,115);io.AddMouseButtonEvent(0,true);frame();
    point(339,115);io.AddMouseButtonEvent(0,false);frame();
    assert(!desk.enabled && enablePresses==2);
    point(42,115);io.AddMouseButtonEvent(0,true);frame();
    frame(false);io.AddMouseButtonEvent(0,false);frame(false);frame();frame();
    assert(!desk.enabled && enablePresses==2);
    point(339,115);io.AddMouseButtonEvent(0,true);frame();
    point(42,115);io.AddMouseButtonEvent(0,false);frame();assert(!desk.enabled && enablePresses==2);
    // A press from the inactive page cannot carry across the page boundary.
    frame(false);io.AddMouseButtonEvent(0,true);frame(false);
    frame();io.AddMouseButtonEvent(0,false);frame();assert(!desk.enabled && enablePresses==2);
    auto saveEnd=rows.end;
    --rows.end;
    click(42,115);assert(desk.enabled && menu::sites.size()==2 && enablePresses==3);
    assert(menu::sites[0].hasJobs && menu::sites[1].hasJobs);
    contract::Site none{"sites/empty","No jobs",{}};
    menu::JobCheck audit;audit.update(none);
    assert(!none.hasJobs && !desk.addSite(none,""));
    std::ofstream(temp/"sites"/"empty.edits.toml")<<"edit = [{tool='task_add', mission=1}]\n";
    audit.update(none);assert(none.hasJobs);std::filesystem::remove(temp/"sites"/"empty.edits.toml");
    audit.update(none);assert(!none.hasJobs);
    puts("PASS no-job sites hidden, added and removed editor tasks detected.");
    rows.end=saveEnd;frame();
    click(300,450);frame();
    assert(!gui->OpenPopupStack.empty());
    auto picker=gui->OpenPopupStack.back().Window;
    assert(picker && picker->Active && !picker->Hidden);
    auto& lists=ImGui::GetDrawData()->CmdLists;
    auto paper=ImGui::FindWindowByName("start screen")->DC.ChildWindows.back();
    assert(lists.find_index(paper->DrawList)>=0 && lists.find_index(paper->DrawList)<lists.find_index(picker->DrawList));
    auto origin=menu::sheet.origin;
    click((picker->Pos.x+16-origin.x)/menu::sheet.s,(picker->Pos.y+10-origin.y)/menu::sheet.s);
    frame();
    assert(gui->OpenPopupStack.empty() && desk.picks.at("sites/two").empty());
    click(605,410);assert(desk.plan.jobs.size()==1);
    click(655,67);frame();assert(!menu::visible && desk.enabled && !menu::hideTicket());
    auto present=tickets[0];frame();assert(tickets[0]>present);
    openClipboard();
    assert(desk.enabled && menu::hideTicket() && desk.plan.jobs.size()==1 && desk.plan.number==draft);
    point(640,410);io.AddMouseButtonEvent(0,true);frame();
    point(480,409);io.AddMouseButtonEvent(0,false);frame();assert(desk.plan.jobs.size()==1);
    click(640,410);assert(desk.plan.jobs.empty());
    click(42,115);assert(!desk.enabled);
    point(142,115);
    io.AddMouseButtonEvent(0,true);io.AddMouseButtonEvent(0,false);
    frame();frame();frame();
    assert(desk.enabled && enablePresses==5);
    io.DisplaySize=savedSize;ImGui::GetStyle().FontScaleMain=savedScale;frame();frame();
    puts("PASS stable native row ID through 3000 hover frames and 240 held frames, one release, label, canceled drag, page exit, queued click, list refresh and +/-.");
    auto& book=*desk.editor.book;
    bool savedRescues=book.rescues;
    book.rescues=true;book.rescueUnlockAt=desk.editor.now()+120;
    click(40,115);assert(!desk.enabled && desk.editor.armed());
    click(40,115);assert(desk.enabled && desk.editor.armed());
    book.rescueUnlockAt=0;book.rescues=savedRescues;
    puts("PASS rescue lock preserves enabled state.");
    click(570,65);frame();assert(!menu::view.admin && !desk.created);
    // Drive the picker via actual input. Select a save before +, then
    // change it for an already queued site, including across a refresh.
    auto choose=[&](int n){
        click(300,450);frame();
        assert(!gui->OpenPopupStack.empty());
        auto popup=gui->OpenPopupStack.back().Window;
        auto origin=menu::sheet.origin;
        const auto scale=menu::sheet.s;
        float y=popup->Pos.y+5*scale+std::ceil(30*scale)*(n+.5f);
        click((popup->Pos.x+popup->Size.x*.75f-origin.x)/scale,(y-origin.y)/scale);
        assert(gui->OpenPopupStack.empty());
    };
    choose(1);
    assert(desk.picks.at("sites/two")==files[0]);
    assert(contract::Sheet::pickLabel(menu::sites[1],files[0],true)=="TEST");
    click(605,450);assert(desk.plan.jobs[0].save==files[0]);
    choose(2);
    assert(desk.picks.at("sites/two")==files[1] && desk.plan.jobs[0].save==files[1]);
    for(int n=0;n<60;++n)frame();
    assert(desk.choice(menu::sites[1],0)==files[1]);
    assert(contract::Sheet::pickLabel(menu::sites[1],files[1],true)=="TEST");
    choose(0);assert(desk.plan.jobs[0].save.empty());
    choose(2);assert(desk.plan.jobs[0].save==files[1]);
    puts("PASS save selection by mouse before and after +, register refresh, New map and re-selection.");
    click(570,65);frame();assert(!menu::view.admin && !desk.created);
    click(330,805);
    assert(desk.created && desk.plan.jobs.size()==1);
    menuPics.clear();looseCalls=0;
    click(570,65);frame();
    assert(menu::view.admin && desk.editor.host && desk.editor.ready() && desk.editor.items.count("truck"));
    assert(ImGui::FindWindowByName("DirtTownMoneyMatters##dmm")->Active);
    for(int n=0;n<60;++n){frame();assert(menu::view.admin && sessions==beforeSessions);}
    assert(!rt.playing && !rt.site && !rt.renderer);
    assert(menuPics.size()>=6 && menuPics.count("excavator") && looseCalls>0);
    assert(rt.images.at("cz_580_paver").report==2 && rt.images.at("excavator").report==1);
    auto active=menu::view.selected;
    menuPics.clear();frame();
    assert(menuPics.at(active)==2);
    // Never borrow a renderer from another frame, even on the same thread.
    supplyLogo=false;menuPics.clear();frame();assert(menuPics.empty());
    supplyLogo=true;frame();assert(menuPics.at(active)==2);
    puts("PASS menu grid and detail shop pictures, per-item pack fallback, missing frame and renderer isolation.");
    auto panelClick=[&](float x,float y){
        io.AddMousePosEvent(x,y);frame();frame();
        io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();frame();
    };
    panelClick(646,223);assert(menu::view.players);
    panelClick(854,222);assert(menu::view.rules && menu::view.admin);
    auto guestRules=ImGui::FindWindowByName("Shop Rules##dtmm");
    assert((!guestRules || !guestRules->Active) && ImGui::FindWindowByName("DirtTownMoneyMatters##dmm")->Active);
    assert(menu::view.launchMap==desk.plan.jobs[0].title);
    panelClick(646,223);assert(menu::view.players && !menu::view.rules);
    assert(desk.editor.activeForwarding() && !desk.editor.liveObjectives);
    panelClick(925,395);frame();assert(!desk.editor.book->contractForward);
    panelClick(925,395);frame();assert(desk.editor.book->contractForward);
    puts("PASS main-menu Funding checkbox toggles and saves before the first map.");
    pictures=looseCalls=0;
    assert(desk.editor.edit(Spawner,1));frame();frame();
    assert(desk.editor.book->disableSpawner);
    io.AddKeyEvent(ImGuiKey_Escape,true);frame();
    io.AddKeyEvent(ImGuiKey_Escape,false);frame();frame();
    assert(!menu::view.admin);
    puts("PASS Configure locked until Create Contract succeeds and edits written to the saved contract.");
    click(640,450);assert(desk.plan.jobs.size()==1);
    click(605,410);assert(desk.plan.jobs.size()==2 && desk.plan.jobs[1].addedSlot);
    click(640,231);assert(desk.plan.jobs.size()==1);
    click(605,410);click(640,410);assert(desk.plan.jobs.size()==1);
    click(605,410);assert(desk.plan.jobs.size()==2 && desk.plan.originals()==1);
    puts("PASS native clipboard locks original, appends after creation and removes only additions from both lists.");
    auto contractNumber=desk.plan.number;
    click(42,115);frame();assert(!desk.enabled && !desk.busy());
    assert(desk.parked && desk.editor.armed() && desk.editor.book->spawnerLockLeft(desk.editor.now())>0);
    click(42,115);frame();assert(desk.enabled && desk.editor.armed());
    desk.editor.wallTime=[](){return int64_t(std::time(nullptr))+ruleLockSeconds;};
    click(42,115);frame();assert(!desk.enabled && !desk.busy());
    assert(desk.open(contractNumber) && !desk.editor.armed());
    click(115,805);assert(!menu::pending);
    string privateName=desk.worldName(0);
    assert(contract::leaf(privateName)=="test_old.mm.save");
    auto tryLoad=[&](U action,size_t slot,bool onSaves){
        alignas(8) uint8_t request[64]{};
        auto p=Ptr(request);
        store(p,action);store(p+8,size_t(1));store(p+16,slot);store(p+24,Id(7044));
        ImGui::NewFrame();ImGui::Begin("start screen",nullptr,0x20bb);
        if(onSaves)assert(menu::savesPage(p,Ptr(&rows))==p);
        else menu::protectSave(p,Ptr(&rows),Ptr(&ids));
        assert(read<Id>(p+24)==7044 && read<size_t>(p+16)==slot);
        if(menu::blocked){
            assert(menu::blocked==contractNumber);
            if(!onSaves){MLImGui ctx{};assert(menu::context(ctx));menu::showNotice(ctx);}
            assert(ImGui::IsPopupOpen("Money Matters##saveNotice"));
            ImGui::ClosePopupToLevel(0,false);menu::blocked=0;
        }
        ImGui::End();ImGui::Render();
        return read<U>(p);
    };
    assert(tryLoad(8,1,true)==8 && tryLoad(2,1,true)==2);
    store(saves.start+168,Str{privateName.data(),privateName.size(),{}});
    for(U op:{8u,2u}){
        assert(!tryLoad(op,1,true));
        assert(tryLoad(op,0,true)==op);
    }
    std::swap_ranges(rawFiles,rawFiles+168,rawFiles+168);
    assert(!tryLoad(4,0,false) && !tryLoad(2,0,false));
    assert(tryLoad(1,0,false)==1 && tryLoad(3,0,false)==3);
    std::swap_ranges(rawFiles,rawFiles+168,rawFiles+168);
    store(saves.start+168,Str{files[1].data(),files[1].size(),{}});
    puts("PASS Continue, Load and Host blocked for this save only, modal opens, new games allowed.");
    click(155,115);frame();assert(desk.enabled && !desk.busy());
    assert(desk.open(contractNumber) && desk.editor.armed());
    assert(desk.plan.jobs[0].save==files[1] && desk.picks.at("sites/two")==files[1]);
    puts("PASS Configure, Create Contract, disable, reload, disabled launch blocked, re-enable and reload.");
    desk.cache["sites/two"]={files[1],contract::Tasks::counts(2,2)};
    desk.cache["sites/one"]={"",contract::Tasks::counts(0,8)};
    frame();assert(desk.launchIndex()==1 && desk.totalProgress().label()=="20%");
    click(110,197);assert(desk.launchIndex()==0);
    click(550,231);assert(desk.launchIndex()==1);
    click(110,197);assert(desk.launchIndex()==0);
    puts("PASS real register row selection for a completed save and the next unfinished map.");
    click(115,805);assert(menu::pending && read<U>(Ptr(out))==8 && read<Ptr>(Ptr(out)+8)==1 && read<Ptr>(Ptr(out)+16)==SIZE_MAX);
    frame();assert(!menu::pending);
    click(492,805);assert(menu::pending && read<U>(Ptr(out))==2 && read<Ptr>(Ptr(out)+8)==1 && read<Ptr>(Ptr(out)+16)==SIZE_MAX);
    // A pending launch survives callbacks until real gameplay startup.
    for(int n=0;n<60;++n)tick(w);
    assert(!ensure(w) && menu::pending && sessions==beforeSessions && !rt.site);
    const string current="sites/two";
    Str pathInput{current.data(),current.size(),{}},result{};
    assert(menu::worldPath<1>(&result,&pathInput)==&result && constructedPath==privateName);
    path=constructedPath;
    assert(path!=files[1] && menu::loadingCopy);
    store(w+menu::binding.siteField,Str{current.data(),current.size(),{}});
    store(w+layout.steam,Id(1));
    expectedSet=w+layout.owners;
    worldClasses=R"("hauler", "truck", "other_mod")";
    saveProfile(expectedSet,120.5);
    auto ordinaryShop=savedProfile();
    int priorWrites=profileWrites;
    worldClasses=R"("truck", "contract_only")";
    assert(start(0,0x5510,1920,1080));
    moneySave<0>(expectedSet,20400.);
    assert(profileWrites==priorWrites && savedProfile()==ordinaryShop);
    assert(ensure(w) && rt.g.headerBytes && rt.g.path==desk.editor.path);
    moneySave<0>(expectedSet,20400.);
    assert(profileWrites==priorWrites && savedProfile()==ordinaryShop);
    assert(rt.playing && !menu::pending && sessions==beforeSessions+1);
    for(int j=0;j<10;j++)rt.g.advance(deliver);
    assert(rt.g.ready() && rt.g.book->stage==1 && rt.g.book->disableSpawner);
    assert(rt.g.contractNumber==contractNumber && rt.g.edit(FundingMultiplier,23));
    rt.g.advance(deliver);rt.g.advance(deliver);assert(rt.g.book->fundingTenths==23);
    equipmentFixture(w);rentalFixture();
    auto base=rt.g.book->balance(rt.g.self);
    auto income=read<double>(w+layout.jobIncome),sale=read<double>(w+layout.salesIncome);
    for(int k=0;k<5;k++)tick(w);
    store(w+layout.jobIncome,income+1.00);store(w+layout.salesIncome,sale+2.00);
    for(int k=0;k<6;k++)tick(w);
    assert(rt.g.book->balance(rt.g.self)==base+713);
    for(int k=1;k<=10;k++){
        store(w+layout.salesIncome,sale+2.+k/100.);
        tick(w);tick(w);
    }
    assert(rt.g.book->balance(rt.g.self)==base+736);
    const double hostCash=(base+736)/100.;
    assert(rt.wallet.active && rt.wallet.ordinary==120.5 && read<double>(w+layout.credits)==hostCash);
    expectedSet=w+layout.owners;
    moneySave<0>(expectedSet,hostCash);
    assert(profileWrites==priorWrites && savedProfile()==ordinaryShop && read<double>(w+layout.credits)==hostCash);
    store(w+layout.credits,10.00);tick(w);
    assert(read<double>(w+layout.credits)==hostCash);
    store(w+layout.jobIncome,income);store(w+layout.salesIncome,sale);
    puts("PASS 2.30x job plus 10%, simultaneous material sales, fractional sale cents and contract number.");
    auto defs=read<Vec>(w+layout.taskDefs),states=read<Vec>(w+layout.taskStates);
    store(w+layout.taskDefs,Vec{});store(w+layout.taskStates,Vec{});
    auto observe=[&](Id elapsed){
        rt.g.current=nowMs+=elapsed;updateObjectives(w);
        rt.g.advance(deliver);rt.g.advance(deliver);
    };
    observe(250);assert(!rt.g.book->tasks()); // Clear the prior live gameplay sample.
    observe(250);observe(7750);assert(!rt.g.book->noGoals);
    observe(250);assert(rt.g.book->noGoals);
    store(w+layout.taskDefs,defs);store(w+layout.taskStates,states);
    observe(250);assert(!rt.g.book->noGoals && !rt.g.book->complete());
    Record progress;progress.kind=Objectives;progress.money=Book::progress(2,2);
    assert(rt.g.enqueue(progress));rt.g.advance(deliver);rt.g.advance(deliver);
    assert(rt.g.book->complete());
    moneySave<1>(expectedSet,read<double>(w+layout.credits));
    assert(read<double>(w+layout.credits)==120.5 && profileValue==120.5 && !rt.wallet.active);
    moneySave<0>(expectedSet,999.);
    assert(profileWrites==priorWrites && savedProfile()==ordinaryShop && normalShop());
    assert(lookup<1>(expectedSet,"hauler",6)==expectedSet+24);
    puts("PASS host keeps pre-contract hauler, modded unlocks and cash through launch, autosaves and exit.");
    // Simulate the last Windows write still outstanding when returning
    // to the register. The backdrop must leave it alone, even before draw.
    vector<uint8_t> backdrop(0x40000);
    tick(Ptr(backdrop.data()));
    assert(rt.site==w && sessions==beforeSessions+1);
    auto writing=rt.g.io=std::make_shared<Job>();
    frame();
    assert(!rt.playing && !rt.site && menu::closing==writing);
    click(42,115);assert(desk.enabled);
    writing->done.store(true);frame();frame();
    assert(!menu::closing && sessions==beforeSessions+1);
    puts("PASS single gameplay session, launch retained through backdrop ticks, delayed save and clean register return.");
    assert(!rt.initialized && desk.next()==1);
    click(490,804);assert(menu::pending && read<U>(Ptr(out))==3 && read<Ptr>(Ptr(out)+8)==0);
    const string nextSite="sites/one";pathInput=Str{nextSite.data(),nextSite.size(),{}};
    assert(menu::worldPath<0>(&result,&pathInput)==&result && constructedPath==desk.worldName(1));
    frame();click(130,804);assert(menu::pending && read<U>(Ptr(out))==1);
    frame();assert(!menu::pending);
    assert(menu::worldPath<0>(&result,&pathInput)==&result && string(result.data)=="ordinary.save");
    assert(desk.removable(1)); // Both native launch requests were canceled.
    assert(desk.enter(nextSite,desk.worldName(1),desk.owner));
    assert(desk.open(contractNumber) && !desk.removable(1));
    frame();click(640,231);click(640,410);frame();
    assert(desk.open(contractNumber) && desk.plan.jobs.size()==2 && desk.editor.book->played(1));
    puts("PASS both minus buttons disabled after entering an added map. Canceled launches leave it editable.");
    auto confirmDeletion=[&](bool confirm){
        click(320,154);frame();frame();
        assert(!gui->OpenPopupStack.empty());
        auto popup=gui->OpenPopupStack.back().Window;
        assert(popup && menu::sheet.deleteNumber==contractNumber);
        auto origin=menu::sheet.origin;auto scale=popup->Size.x/550;
        click((popup->Pos.x+popup->Size.x*(confirm?.75f:.25f)-origin.x)/menu::sheet.s,
            (popup->Pos.y+popup->Size.y-33*scale-origin.y)/menu::sheet.s);
        frame();assert(gui->OpenPopupStack.empty());
    };
    confirmDeletion(false);assert(desk.created && desk.open(contractNumber));
    confirmDeletion(true);assert(!desk.created && !desk.open(contractNumber));
    assert(!std::filesystem::exists(contract::path8(privateName)) && std::filesystem::exists(desk.sourceFile(files[1])));
    puts("PASS native Delete Contract button, modal cancellation and confirmed private save deletion.");
    U site=menu::binding.call.at;auto old=image.u8(site);
    store(Ptr(fake.game+site),uint8_t(0x90));
    menu::Binding bad;assert(!bad.resolve(image,layout));store(Ptr(fake.game+site),old);
    for(auto piece:{menu::binding.ticket[0],menu::binding.ticket[1],menu::binding.arrow}){
        assert(piece.at && seen.count(piece.at));
        store(Ptr(fake.game+piece.at),uint8_t(0x90));
        assert(bad.resolve(image,layout) && !bad.ticket[0].at && !bad.ticket[1].at && !bad.arrow.at && bad.rowHit);
        store(Ptr(fake.game+piece.at),uint8_t(0xe8));
    }
    auto logo=menu::binding.logo;
    store(Ptr(fake.game+logo.at),uint8_t(0x90));
    assert(bad.resolve(image,layout) && !bad.logo.at && bad.rowHit);
    store(Ptr(fake.game+logo.at),uint8_t(0xe8));
    auto mismatch=layout;mismatch.texture=layout.picture;
    assert(bad.resolve(image,mismatch) && !bad.logo.at);
    U native=menu::binding.rowHit;
    auto input=image.find(image.function(native),"c4e1f96ec24c89c641c6000080bb");
    assert(input);
    store(Ptr(fake.game+input),uint8_t(0x90));
    assert(bad.resolve(image,layout) && !bad.rowHit && bad.beginChild && bad.endChild);
    store(Ptr(fake.game+input),uint8_t(0xc4));
    // Change only copies of the mapped test image. Simulate a new build
    // with larger vectors, a moved world field and different stack slots.
    auto& binding=menu::binding;
    auto parent=image.function(binding.call.at);
    auto q=image.find(parent,"4889da488d8c24........|e8........4c8d8424........4889da488d8c24........e8");
    auto reg=image.function(binding.call.to),savesPage=image.function(image.target(q));
    auto saveCode=image.function(layout.saveName);
    std::vector<std::pair<U,U>> undo;
    auto change=[&](U offset,U value){
        assert(offset && image.text.contains(offset,4));
        undo.emplace_back(offset,image.u32(offset));
        store(Ptr(fake.game+offset),value);
    };
    auto row=image.find(reg,"4969f4|........480333b80200000080be");
    auto otherRow=image.find(savesPage,"4869f8|........48898424");
    auto vec=image.find(reg,"488b86|........488d3d........483b86........74");
    auto otherVec=image.find(savesPage,"4c8baf|........488b9f........4c89e94829d94939dd");
    auto elem=image.find(savesPage,"4869c9|........c5fa7ec0c5fa7eff");
    auto step=image.find(savesPage,"4805|........4939c574");
    auto key=image.find(reg,"baffffffff4883f9|..0f87");
    change(row,240);
    assert(!bad.resolve(image,layout)); // Mismatched page sizes
    change(otherRow,240);
    change(vec,176);change(vec+14,184);change(otherVec,184);change(otherVec+7,176);
    change(elem,192);change(step,192);
    change(key,(image.u32(key)&~255u)|48u);
    change(image.find(saveCode,"4881c2|........48894c24..e8"),0x6100);
    change(image.find(saveCode,"4883ba|........0075"),0x6108);
    change(site-4,0x268);change(site+9,0x268);
    auto finish=image.find(image.text,"4889c1ff5018|e8........e8........4989c7");
    change(finish-21,0x780);
    change(logo.at-7,0x1a8);
    menu::Binding shifted;assert(shifted.resolve(image,layout));
    assert(shifted.logo.at==logo.at && shifted.rowHit==native && shifted.keySize==48 && shifted.rowSize==240 && shifted.savesAt==176 && shifted.saveSize==192 && shifted.siteField==0x6100);
    auto real=binding;binding=shifted;
    uint8_t k2[96]{},r2[480]{},f2[384]{};
    Vec newIds{Ptr(k2),Ptr(k2)+96,Ptr(k2)+96},newRows{Ptr(r2),Ptr(r2)+480,Ptr(r2)+480},newFiles{Ptr(f2),Ptr(f2)+384,Ptr(f2)+384};
    for(int i=0;i<2;++i){
        store(newIds.start+i*48,read<Str>(ids.start+i*40));
        store(newRows.start+i*240,read<Str>(rows.start+i*208));
        store(newFiles.start+i*192,read<Str>(saves.start+i*168));
    }
    store(newRows.start+240+176,newFiles);
    assert(menu::capture(newIds,newRows,captured) && captured.size()==2 && captured[1].saves[1]==files[1]);
    binding=real;
    for(auto [offset,value]:undo)store(Ptr(fake.game+offset),value);
    assert(bad.resolve(image,layout));
    puts("PASS dynamic key/site/save strides, save vector position, world field, register and render stack slots, mismatched-layout rejection.");
    store(contextField,savedContext);
    menu::original=callback;menu::desk={};menu::view={};
    store(w+menu::binding.siteField,Str{});store(w+layout.steam,Id(42));
    path=savedPath;reset();std::filesystem::remove_all(folder);
    puts("PASS one register child per frame, page transition, duplicate callback suppression, site/save spans, cancelled launch, all four native choices, F2 Configure, world attachment, job advance, modified-code refusal.");
}

// A future build check uses discovery on PE data only. No assumptions
// about the bundled catalog, current slot count or specific game IDs.
static bool checkBuild(const char* filename){
    std::ifstream f(filename,std::ios::binary|std::ios::ate);
    if(!f || f.tellg()<4096 || f.tellg()>0x40000000)return false;
    vector<uint8_t> bytes(size_t(f.tellg()));f.seekg(0);
    if(!f.read((char*)bytes.data(),bytes.size()))return false;
    U pe=0;memcpy(&pe,bytes.data()+60,4);
    if(pe>bytes.size()-264)return false;
    uint64_t preferred=0;memcpy(&preferred,bytes.data()+pe+48,8);
    Image image;Layout l;menu::Binding m;
    if(!image.init(bytes.data(),bytes.size(),preferred) || !l.resolve(image)){
        std::cerr<<"Unsupported "<<l.area<<" (check "<<l.problem<<")\n";return false;
    }
    bool ui=m.rendering(image),pages=ui && m.resolvePages(image,l);
    bool saves=pages && m.worldPath[0].at && m.worldPath[1].at && m.stringInit;
    bool wallet=l.moneySave[0].at && l.moneySave[1].at;
    unsigned positions=0,poses=0,rotating=0;
    for(auto& b:l.bases){
        positions+=b.position!=0;poses+=b.up!=0;rotating+=b.rotating;
    }
    bool rescue=l.orderAction.at && l.resetAction[0].at && l.resetAction[1].at && l.occupied && poses;
    bool full=pages && saves && wallet && l.taskStates && l.coreVerified(image);
    std::cout<<filename<<" | Shop rows "<<l.registryStride<<", roster "<<l.playerSlots<<", task rows "<<l.definitionStride<<"/"<<l.stateStride
             <<", rental popup "<<bool(l.rental.deliverySettings.to)<<", rental tools "<<l.rental.tools()<<", hauler tailgate "<<l.rental.gate()
             <<", Steam "<<l.steamUserVersion<<"/"<<l.steamFriendsVersion<<", saved task row "<<m.ledgerStride<<", core targets "<<l.coreVerified(image)<<", ImGui "<<ui<<", register "<<pages<<", private paths "<<saves<<", wallet "<<wallet
             <<", task decoder "<<bool(m.decodeSave)<<", native rows "<<bool(m.rowHit)<<", menu art "<<bool(m.logo.at)<<", footer "<<bool(m.footer.at)
             <<", site equipment "<<bool(l.fleet)<<", rescue actions "<<rescue<<", drive inputs "<<l.inputStride
             <<", chassis "<<poses<<", world positions "<<positions<<", rotating "<<rotating
             <<", final view "<<l.finalView.verified(image)<<", projection "<<bool(l.camera && l.project)<<", carrier "<<bool(l.tools && l.carrier)
             <<", tool return "<<l.rental.detaches<<", network send "<<l.sendSlot<<", host kick "<<bool(l.kickPlayer)
             <<", attachment wheel "<<bool(l.attachments)<<", record transfer "<<bool(l.peerRecords)<<", player frames "<<bool(l.playerFrames)<<", job amounts "<<bool(l.jobAmount.at && m.stringInit)<<", Jobs overview "<<l.jobOverview.verified(image)<<", job hint "<<bool(l.jobHint.at && l.jobHintHeight && m.position)<<"\n";
    std::cout<<(full?"PASS":"INCOMPLETE")<<" static launch checks. Optional signals use 1 for present and 0 for unavailable.\n";
    return full;
}

// The following drift cases are only for the two known fixture families.
// Each alteration is local to a disposable data buffer. No game code runs.
static void drift(const Image& original,const Layout& clean){
    vector<uint8_t> bytes(original.bytes,original.bytes+original.size);
    Image im;
    auto initImage=[&](){return im.init(bytes.data(),bytes.size(),original.base);};
    assert(initImage());
    auto u32=[&](U pos,U value){assert(pos && pos<bytes.size()-4);memcpy(bytes.data()+pos,&value,4);};
    auto find=[&](Span f,const Pattern& p){auto a=im.find(f,p);assert(a);return a;};
    {
        auto c=clean.finalView;assert(c.at && c.to && c.verified(im) && !c.shared);
        auto start=c.at-37;auto caller=im.function(c.at);
        U eye=im.u32(start+4),matrix=im.u32(start+27);
        auto fresh=[&](){return Layout::findFinalView(im);};
        bytes[start+34]^=8;assert(!fresh().at);bytes[start+34]^=8;
        u32(c.at+1,clean.board.to-c.at-5);assert(!fresh().at);
        u32(c.at+1,c.to-c.at-5);
        auto load=find(im.function(c.to),"c5fe6f4520c5fe6f4d00");
        bytes[load]^=1;assert(!fresh().at);bytes[load]^=1;
        auto extra=caller.end-80;
        memcpy(bytes.data()+extra,bytes.data()+start,42);
        assert(!fresh().at);memcpy(bytes.data()+extra,original.bytes+extra,42);
        // Relocate locals independently and corrupt only one producer.
        for(U p=caller.begin;p+8<start;++p){
            auto ins=im.u32(p);
            if((ins==0x248c894c || ins==0x24948b48) && im.u32(p+4)==eye)u32(p+4,eye+64);
            if(ins==0x248c8d48 && im.u32(p+4)==matrix)u32(p+4,matrix+32);
        }
        assert(!fresh().at);
        u32(start+4,eye+64);u32(start+19,eye+72);u32(start+27,matrix+32);
        assert(fresh().at==c.at && fresh().to==c.to);
        memcpy(bytes.data()+caller.begin,original.bytes+caller.begin,caller.end-caller.begin);
        bytes[c.at]=0x90;Layout partial;
        assert(partial.resolve(im) && !partial.finalView.at && partial.camera && partial.project && partial.coreVerified(im));
        bytes[c.at]=0xe8;
        puts("PASS final view discovery, moved stack fields, invalid arguments, wrong target, ambiguous and missing view fallback.");
    }
    assert(clean.fleet);
    auto returnHead=find(im.function(clean.fleet.sendBack),"48833cc2000f84........4889c2|e8........84c00f84........488b9424........4889d9");
    Layout noRemoval;
    bytes[returnHead]=0x90;assert(noRemoval.resolve(im) && !noRemoval.fleet);bytes[returnHead]=0xe8;
    auto loop=im.function(clean.board.at);
    menu::Binding before;assert(before.resolve(im,clean));
    assert(clean.coreVerified(im) && clean.attachments && clean.ledgerStride==20);
    assert(clean.steamUserVersion==23 && clean.steamFriendsVersion==17);
    auto changeVersion=[&](const char* name,char c){
        auto p=std::search(bytes.begin()+im.imports.begin,bytes.begin()+im.imports.end,name,name+strlen(name));
        assert(p!=bytes.begin()+im.imports.end);p[strlen(name)-1]=c;
    };
    changeVersion("SteamAPI_SteamUser_v023",'6');changeVersion("SteamAPI_SteamFriends_v017",'8');
    assert(im.steamVersion("SteamAPI_SteamUser_v")==26 && im.steamVersion("SteamAPI_SteamFriends_v")==18);
    changeVersion("SteamAPI_SteamFriends_v018",'x');
    assert(!im.steamVersion("SteamAPI_SteamFriends_v"));
    changeVersion("SteamAPI_SteamFriends_v01x",'7');
    puts("PASS Steam version discovery and refusal of invalid interface suffixes.");
    auto invalid=clean;
    invalid.lookup[0]=invalid.lookup[1];assert(!invalid.coreVerified(im));
    invalid=clean;invalid.buy.to++;assert(!invalid.coreVerified(im));
    // Move the captured world. One changed use must fail discovery.
    auto builder=im.function(clean.attachments.open[0].to);
    auto guardAt=find(builder,"4889cb80380075..488b49|..8b81........85c078");
    auto listAt=find(builder,"e8........488b73|..85c00f88");
    auto messageAt=find(builder,"c64424..00488b5b|..48894424..48c7");
    auto receiver=im.function(clean.rx[0].to);
    bytes[guardAt]+=8;
    assert(!clean.findAttachments(im,loop,receiver));
    bytes[listAt]+=8;bytes[messageAt]+=8;
    auto shiftedWheel=clean.findAttachments(im,loop,receiver);
    assert(shiftedWheel && shiftedWheel.world==clean.attachments.world+8);
    // The compiler may schedule a neighboring instruction differently.
    auto following=clean.attachments.open[0].at+5;
    bytes[following]^=1;assert(clean.findAttachments(im,loop,receiver));bytes[following]^=1;
    // A larger articulated pose shifts the two corroborating accessors.
    auto face=find(im.text,"4c8b82........4889c831c94180b8........00740e496388........4869c9........488b92........c5f810440a40");
    auto methods=Layout::vehicleMethods(im);assert(methods);
    U pos=0;
    for(auto& b:clean.bases)if(b.bodies && im.ptr(b.table+methods.facing)==face)
        pos=im.ptr(b.table+methods.position);
    assert(pos);
    bytes[face+48]+=16;
    Layout noBasis;assert(noBasis.resolve(im) && noBasis.baseCount<clean.baseCount);
    bytes[pos+11]+=16;
    assert(noBasis.resolve(im) && noBasis.baseCount==clean.baseCount);
    bool shiftedBasis=false;
    for(auto& b:noBasis.bases)if(b.bodies && im.ptr(b.table+methods.facing)==face){
        assert(b.position==112 && b.up==64);shiftedBasis=true;
    }
    assert(shiftedBasis);
    // Relocate the rotating chassis, including the three independently
    // decoded rows and both accessors. A half-updated method must fail.
    Layout::Basis rotary{};
    for(auto& b:clean.bases)if(b.rotating)rotary=b;
    assert(rotary.table && clean.tools && clean.carrier && clean.rental.detaches);
    U rows=0;
    for(U i=methods.facing+8;i<methods.pose;i+=8)
        if(auto a=Layout::rotationRows(im,im.ptr(rotary.table+i)))rows=a;
    assert(rows);
    u32(rows,im.u32(rows)+64);
    Layout changedTools;
    assert(changedTools.resolve(im) && changedTools.baseCount==clean.baseCount);
    assert(std::any_of(changedTools.bases.begin(),changedTools.bases.end(),[&](auto& b){
        return b.table==rotary.table && b.position==rotary.position && !b.up && !b.rotating;
    }));
    for(U field:{rows+9,rows+18,im.ptr(rotary.table+methods.facing)+4,im.ptr(rotary.table+methods.position)+4})
        u32(field,im.u32(field)+64);
    auto carry=find(im.text,"4c8b45004939b0|........75..488b9424........488d8c24........e8........48c744242001000000");
    u32(carry,clean.carrier+16);
    assert(changedTools.resolve(im) && !changedTools.carrier && !changedTools.rental.detaches);
    auto mounted=find(im.text,"410fb686|........ba........4c8da424........4d8b86........4c89e1");
    auto relation=find(im.function(clean.fleet.sendBack),"4c8b82|........4d85c00f84........4c8b8c24........488b8424........4939c10f84");
    auto detach=find(im.function(clean.fleet.sendBack),"4889d9c5f877|e8........c5fe6f1d........c5fe6f25........e9");
    for(U v:{mounted,mounted+20,relation,im.target(detach)+10})u32(v,im.u32(v)+16);
    assert(changedTools.resolve(im) && changedTools.carrier==clean.carrier+16 && changedTools.rental.detaches);
    assert(std::any_of(changedTools.bases.begin(),changedTools.bases.end(),[&](auto& b){
        return b.table==rotary.table && b.rotating && b.position==rotary.position+64 && b.up==rotary.up+64;
    }));
    puts("PASS rotating chassis and attachment carrier offset changes and rejection of inconsistent reads.");
    auto header=im.u32(60),sections=header+24+im.read<uint16_t>(header+20);
    auto section=sections;
    for(;section<sections+im.read<uint16_t>(header+6)*40;section+=40)
        if(im.u32(section+12)==im.pdata.begin)break;
    assert(section<sections+im.read<uint16_t>(header+6)*40);
    for(unsigned i=0;i<im.read<uint16_t>(header+6);++i)
        memset(bytes.data()+sections+i*40,0,8);
    auto len=im.u32(header+164);
    u32(header+164,len-1);assert(!initImage());
    u32(header+164,len);assert(initImage());
    assert(!im.find({im.size-1,im.size+1},"90"));
    assert(im.text.begin==original.text.begin && im.rodata.begin==original.rodata.begin);
    // Simulate a larger button stack frame and reordered temporary slots.
    auto measure=find(im.function(clean.button),"488b8424........48894424..|e8........48894424..4883bc24........00");
    auto arg=find(im.function(clean.button),"4889cb4189d744888424|........c4c1797edd");
    for(auto j:{clean.button+15,measure+14,arg})u32(j,im.u32(j)+16);
    auto shop=find(im.function(clean.buy.to),"4c8b6b084889c5488b0348894424..|e8........488b4424..4c8b7424..");
    for(auto j:{shop-1,shop+9,shop+14})bytes[j]+=8;
    auto reader=clean.readCredits;
    bytes[reader+9]+=8;bytes[reader+19]+=8;
    // New native menu controls ahead of the channel switch must not
    // affect discovery. Damaged boundaries must select the tab fallback.
    assert(before.footer.at);
    auto switchAt=before.footer.at;
    auto boundary=bytes[switchAt-7];bytes[switchAt-7]=0x90;
    assert(!before.buttonStrip(im,clean).at);bytes[switchAt-7]=boundary;
    auto extraControl=switchAt-20;
    bytes[extraControl]=0xe8;u32(extraControl+1,clean.button-extraControl-5);
    assert(before.buttonStrip(im,clean).at==switchAt);
    // Shift a connection interface. A single moved witness is unsafe.
    auto reply=find(im.function(clean.rx[0].to),"498b0e4c8b8424........31d2448b8c24........488b014529c1ff50|..");
    auto packet=find(im.text,"488b0b4c8b4424..31d2448b4c24..488b014529c1ff50|..");
    auto network=im.function(clean.pump[0].to);
    auto status=find(network,"488b0b488b01ff50|..89c584c0");
    auto receive=find(network,"488b0b488d9424........488b01ff50|..84c0");
    bytes[reply]+=8;
    Layout unsafe;assert(!unsafe.resolve(im) && !strcmp(unsafe.area,"network transport"));
    bytes[packet]+=8;bytes[status]+=8;bytes[receive]+=8;
    // Insert a virtual method before the pose readers. Move every supported
    // model and the game's own dispatchers in the disposable image.
    auto slots=Layout::vehicleMethods(im);assert(slots);
    for(size_t k=0;k<clean.baseCount;++k){
        auto start=bytes.data()+clean.bases[k].table+slots.position;
        memmove(start+8,start,slots.pose-slots.position+8);
        memset(start,0,8);
    }
    for(U j=im.pdata.begin;j<im.pdata.end;j+=12){
        auto a=im.u32(j);
        if(im.at(im.text,a,"4883ec..4889c8488b0a4c8b81........488d0d........4939c874..488d0d........4939c8"))
            u32(a+13,im.u32(a+13)+8);
    }
    auto shifted=Layout::vehicleMethods(im);
    assert(shifted && shifted.facing==slots.facing+8 && shifted.position==slots.position+8 && shifted.pose==slots.pose+8);
    auto flood=find(im.text,"80ba........0075..80ba........007e..c5f857c0c5f82f82........72..488d15........");
    auto diag=find(im.text,"0fb686........c5fa5ac0c5ca5a8e........84c075..80be........007e..c5e857d2c5f82f96........410f93c1");
    u32(flood+26,clean.engineWarm+8);u32(diag+40,clean.engineWarm+8);
    auto driver=find(im.function(flood),"4989ca83b9........|..75..8b81........85c078..488b89........498b92........4829ca");
    auto machine=find(im.function(diag),"4183bf........|..0f85........41399f........0f94c0");
    bytes[driver]=bytes[machine]=5;
    Layout updated;
    assert(updated.resolve(im) && updated.sendSlot==clean.sendSlot+8 && updated.baseCount==clean.baseCount &&
           updated.engineWarm==clean.engineWarm+8 && updated.vehicleKind==5 && updated.button==clean.button &&
           updated.readCredits==clean.readCredits && updated.registry==clean.registry);
    puts("PASS renamed sections, shifted native buttons and profile stack, extra footer action, changed network methods, chassis slots, control kind and flood telemetry.");
    // Alternate board spill and register argument ordering.
    bytes[clean.board.at-10]^=8;
    std::rotate(bytes.begin()+before.call.at-14,bytes.begin()+before.call.at-11,bytes.begin()+before.call.at-8);
    auto category=im.function(clean.classify[0].to);
    auto rowStep=find(category,"4883c3|..4839dd74..498b3c1c4889f9");
    auto rowShift=find(category,"8d68ff31db4883c50148c1e5|..eb");
    auto rowCount=find(im.function(clean.registry),"4829d048c1f8|..488947084889f8");
    bytes[rowStep]=64;bytes[rowShift]=6;
    Layout inconsistent;assert(!inconsistent.resolve(im)); // registry still returns 32-byte rows
    bytes[rowCount]=6;
    auto job=find(im.text,"4883c2014805|........4983c0144881c1........4c39f273..393075..4584d274..803900410f95c2");
    auto mission=im.function(job);
    auto scan=find(mission,"488b83........4c8b7424..31d231ff448b9b........4c8b83........488b8b........4805|........");
    auto shift=find(mission,"48b8................48c1fa|..4889d7480faff8488b81........482b81");
    auto stateShift=find(mission,"488b81........482b81........48c1f8|..480fafc648897c24..48898424........4839c70f85........80bb........00");
    u32(job,clean.definitionStride*2);u32(scan,clean.definitionStride*2-8);
    u32(job+11,clean.stateStride*2);
    Layout moved;
    assert(moved.resolve(im) && !moved.taskStates); // count disagrees with loop
    ++bytes[shift];++bytes[stateShift];
    auto income=find(loop,"c4c17b108424........c4c17b109424|........803d........00");
    auto sale=find(im.text,"c5fb5883........c5fb1183........c5fb1083|........c4c17b584424..c5fb1183........c5fb1083");
    u32(income,clean.salesIncome+24);
    assert(!moved.resolve(im)); // sale writer still uses the old field
    u32(sale,clean.salesIncome+24);u32(sale+15,clean.salesIncome+24);
    auto roster=find(im.text,"8b033987........74..83f8|..77..89c6488d53484c8d3436498d043648c1e0044c8da407........4939d4");
    bytes[roster]=11;assert(!moved.resolve(im)); // no default slot count
    u32(roster+25,clean.steam+12*8);
    auto poll=im.function(clean.pump[0].to),handler=im.function(clean.rx[0].to);
    auto peer=find(poll,"448b53|..4585d20f88........807b..000f85");
    bytes[peer]=16;bytes[peer+12]=21;
    bytes[find(handler,"496346|..4c89e94989bcc5........4889c2e8")]=16;
    bytes[find(handler,"448b4a|..4585c978..4b3bbccd........4c0f44fa")]=16;
    bytes[find(handler,"41807e|..000f85........41807e..000f84")]=21;
    assert(bytes[clean.attachments.request.at-7]==clean.peerSlot);
    bytes[clean.attachments.request.at-7]=16;
    auto inputs=find(im.text,"4d8baf........498b87........48ba................4c29e848c1f8|..480fafc24839c30f82");
    auto step=find(im.text,"4869c3|........488d15........4901c5c4c14a5a4504c4c1f97ec1c4c14a5a4500");
    ++bytes[inputs];u32(step,clean.inputStride*2);
    assert(moved.resolve(im) && moved.registryStride==64 && moved.definitionStride==2*clean.definitionStride && moved.stateStride==2*clean.stateStride &&
           moved.jobIncome==clean.jobIncome && moved.salesIncome==clean.salesIncome+24 && moved.playerSlots==12 &&
           moved.peerSlot==16 && moved.peerClosed==21 && moved.inputStride && moved.inputStride==clean.inputStride*2);
    assert(moved.attachments && moved.attachments.world==shiftedWheel.world);
    // Save and live job loops must agree before interpreting any tick.
    auto savedStep=find(im.function(before.decodeSave),"c5fa1140104883c0|..4939c2");
    bytes[savedStep]=24;
    menu::Binding probe;assert(probe.resolve(im,moved) && !probe.decodeSave);
    bytes[job+7]=24;
    assert(moved.resolve(im) && moved.ledgerStride==24);
    assert(probe.resolve(im,moved) && probe.decodeSave && probe.ledgerStride==24);
    puts("PASS independent wheel, peer, articulated pose and saved job row changes, rejecting inconsistent fields.");
    auto saved=layout;layout=moved;
    vector<uint8_t> world(0x40000),defs(moved.definitionStride*5),states(moved.stateStride*5);
    auto w=Ptr(world.data());store(w+moved.missionActive,uint8_t(1));
    store(w+moved.taskDefs,Vec{Ptr(defs.data()),Ptr(defs.data())+defs.size(),Ptr(defs.data())+defs.size()});
    store(w+moved.taskStates,Vec{Ptr(states.data()),Ptr(states.data())+states.size(),Ptr(states.data())+states.size()});
    states[2*moved.stateStride]=states[4*moved.stateStride]=1;
    assert(readObjectives(w)==Book::progress(2,5));layout=saved;
    // Larger task object and independently moved saved ledger.
    auto body=im.function(before.decodeSave),drop=im.function(before.dropSave);
    auto reset=find(body,"498b8d|........c5f9efc0498b95........41c785........ffffffff41c785........0000000049c785........00000000c4c17a7f85........");
    auto fill=find(body,"498d8d|........e8........498b85........4d8b95........4939c20f84");
    auto size=find(body,"41b8|........31d2488d8c24........e8");
    auto release=find(drop,"488b8f|........4885c974..488b97........4829cae8........488bb7........488b9f........4839de7440");
    assert(im.u32(release)==before.ledgerOffset);
    for(auto offset:{reset,reset+11,reset+40,reset+53,fill,fill+12,fill+19,release,release+12})
        u32(offset,im.u32(offset)+8);
    u32(size,before.saveObjectSize+8);
    menu::Binding changed;assert(changed.resolve(im,moved) && !changed.decodeSave && !changed.dropSave);
    for(auto offset:{drop.begin+18,drop.begin+30,drop.begin+45})u32(offset,im.u32(offset)+8);
    auto files=im.function(before.worldPath[0].at);
    auto indexing=find(files,"488b4d00488b450849b8................488b9424........4829c848c1f8..490fafc04839c2|0f83........4869d2");
    auto saves=im.function(before.savesCall.to);
    for(auto offset:{find(saves,"4869c9|........c5fa7ec0c5fa7eff"),find(saves,"4805|........4939c574"),indexing+9})
        u32(offset,before.saveSize*2);
    assert(changed.resolve(im,moved) && changed.decodeSave && changed.ledgerOffset==before.ledgerOffset+8 &&
           changed.saveObjectSize==before.saveObjectSize+8 && !changed.worldPath[0].at);
    ++bytes[indexing-8];
    assert(changed.resolve(im,moved) && changed.saveSize==before.saveSize*2 && changed.worldPath[0].at &&
           changed.worldPath[1].at && changed.call.at==before.call.at);
    // An unknown third profile writer must suspend wallet support.
    U extra=clean.board.at+17,originalTarget=im.u32(extra+1);
    assert(im.u8(extra)==0xe8);u32(extra+1,clean.writeOwned-extra-5);
    assert(moved.resolve(im) && !moved.writeOwned);
    u32(extra+1,originalTarget);
    assert(moved.resolve(im) && moved.writeOwned);
    U version=0;
    for(U i=im.pdata.begin;i<im.pdata.end;i+=12){
        U address=im.u32(i);
        if(im.u32(i+4)==address+8 && im.at(im.text,address,"488d05........c3") &&
           im.stringAt(im.rodata,address+7+im.u32(address+3),IMGUI_VERSION))version=address+7+im.u32(address+3);
    }
    assert(version);bytes[version]='9';
    assert(!changed.resolve(im,moved));
    // Go through the real loader entry as well. No gameplay hooks may
    // be installed if the shared interface layout cannot be verified.
    auto game=fake.game;auto loader=fake.loader_version;
    fake.game=bytes.data();fake.loader_version="4.0.5";
    bind();assert(!hooks && !running && !menu::enabled && !walletReady);
    fake.game=game;fake.loader_version=loader;layout={};
    puts("PASS alternate register and shop instructions, moved payouts, 12 slots, changed peers, doubled task, input and save rows, shifted save ledger, rejects conflicting counts, unknown writer and UI version.");
}

// Insert a gap ahead of the entire loaded image in a disposable buffer.
// Relative branches stay intact. Update the section map, exception table
// and absolute data pointers. The full loader fixture runs at the new RVAs.
static void shiftImage(vector<uint8_t>& bytes,U gap){
    Image original;
    U pe=read<U>(Ptr(bytes.data()+60));
    const auto preferred=read<Ptr>(Ptr(bytes.data()+pe+48));
    assert(original.init(bytes.data(),bytes.size(),preferred));
    U table=pe+24+original.read<uint16_t>(pe+20);
    for(U i=0;i<original.read<uint16_t>(pe+6);++i){
        U r=table+i*40+12;
        assert(original.u32(r)>=original.text.begin);
        store(Ptr(bytes.data()+r),original.u32(r)+gap);
    }
    for(U dir=original.u32(pe+144);original.imports.contains(dir,20) && original.u32(dir+12);dir+=20){
        for(U r=original.u32(dir);original.imports.contains(r,8) && original.read<Ptr>(r);r+=8){
            auto symbol=original.read<Ptr>(r);
            if(symbol<original.size)store(Ptr(bytes.data()+r),symbol+gap);
        }
        for(U offset:{0,12,16})if(original.u32(dir+offset))
            store(Ptr(bytes.data()+dir+offset),original.u32(dir+offset)+gap);
    }
    for(U r:{pe+40,pe+44,pe+80})store(Ptr(bytes.data()+r),original.u32(r)+gap);
    for(U r=pe+136;r<pe+136+16*8;r+=8)
        if(original.u32(r))store(Ptr(bytes.data()+r),original.u32(r)+gap);
    for(U r=original.pdata.begin;r<original.pdata.end;r+=4)
        store(Ptr(bytes.data()+r),original.u32(r)+gap);
    for(U r=original.rodata.begin;r+8<=original.rodata.end;r+=8){
        auto v=original.read<Ptr>(r);
        if(v>=preferred+original.text.begin && v<preferred+original.size)
            store(Ptr(bytes.data()+r),v+gap);
    }
    bytes.insert(bytes.begin()+original.text.begin,gap,0);
}
void run(const char* filename,bool chain){
    std::ifstream f(filename,std::ios::binary|std::ios::ate);
    assert(f);vector<uint8_t> bytes(f.tellg());f.seekg(0);f.read((char*)bytes.data(),bytes.size());
    auto expected=hookedTargets;hookedTargets.clear();
    const U shift=0x3000;
    if(chain)shiftImage(bytes,shift);
    path=(temp/(std::to_string(std::random_device{}())+".save")).string();
    for(int version:{17,18}){
        layout.steamFriendsVersion=version;
        Steam local;steamVersion=version;myLabel="[unknown]";local.load();
        assert(local.mine.empty() && local.name(63)=="Jordan" && local.name(328)=="Player 0328");
        myLabel="Zoë";local.refresh();assert(local.mine==myLabel);
    }
    assert(friendly(string(62,'q')+"é")==string(62,'q'));
    steamVersion=0;myLabel="";
    fake.version=5;fake.game=bytes.data();fake.game_id="sim";fake.loader_version="4.0.0";
    fake.Log=logStub;
    fake.Subscribe=[](const char*,int ev,void* fn){
        if(ev==ML_FRAME)callback=(void(*)(Ptr))fn;
        return 1;
    };fake.HookCall=attach;
    fake.KeyName=[](const char*,const char* key,char* out,int n){
        assert(!strcmp(key,"host controls"));
        return snprintf(out,n,"F2");
    };
    fake.KeyPressed=[](const char*,const char* key){
        assert(!strcmp(key,"host controls") || !strcmp(key,"host menu"));
        return int(!strcmp(!strcmp(key,"host controls")?"F2":"Ctrl+F1",pressedKey));};
    fake.Session=getSession;fake.Toast=[](const char* s){toast=s;};fake.FreeMouse=[](const char*,int on){mouse=on;};
    fake.ImGui=context;
    fake.Controlled=[](Ptr){return controlledCar;};
    running=false;hooks=0;seen.clear();layout={};pictures=deliveries=boardDraw=role=0;
    sharedSite=registeredTarget=0;priorCalls=0;callback=nullptr;
    Image image;assert(image.init(bytes.data(),bytes.size(),Ptr(bytes.data())));
    // Relocate virtual code and context pointers as a Windows image load would.
    const Ptr preferred=image.read<uint64_t>(image.u32(60)+48);
    for(U j=image.rodata.begin;j+8<=image.rodata.end;j+=8){
        auto x=image.read<uint64_t>(j);
        if((x>=preferred+image.text.begin && x<preferred+image.text.end) || (x>=preferred+image.rodata.end && x<preferred+image.size))
            store(Ptr(bytes.data()+j),Ptr(bytes.data())+(x-preferred));
    }
    Layout clean;assert(clean.resolve(image));assert(clean.baseCount>=14 && clean.occupied && clean.spawnSteam);assert(clean.playerSlots==8 && clean.profileDir && clean.writeOwned && clean.readCredits);if(!chain)drift(image,clean);
    populate(image,clean);
    if(chain){
        sharedSite=clean.lookup[3].at;
        registeredTarget=clean.lookup[3].to;
        registeredView=clean.finalView.to;
        store(Ptr(bytes.data()+clean.finalView.at+1),int32_t(bytes.size()+65536-clean.finalView.at-5));
        // Simulate the loader redirecting the call outside the game image.
        store(Ptr(bytes.data()+sharedSite+1),int32_t(bytes.size()+65536-sharedSite-5));
    }
    bind();assert(!running && !hooks);
    fake.loader_version=chain?"4.0.5":"4.0.1";bind();assert(running && recoveryActions && hooks==71 && overviewSpacing && seen.count(layout.jobOverview.at) && tagView::installed && layout.finalView.shared==chain && layout.camera && layout.project && rentalNative && layout.jobHint.at && layout.jobHintHeight && seen.count(layout.jobHint.at) && layout.jobAmount.at && seen.count(layout.jobAmount.at) && attachmentActions && menu::footerReady && walletReady && menu::pathsReady && menu::enabled && menu::ticketReady && pollDialog && seen.count(layout.respawnDialog.at) && seen.count(0x8eb689)==0);
    assert(seen.count(layout.rental.grid.at) && seen.count(layout.rental.fill.at) && seen.count(layout.rental.caption.at));
    fake.Setting=+[](const char* owner,const char* key,char* out,int n){
        assert(!strcmp(owner,mod));
        if(!strcmp(key,"vehicle_numbers"))return snprintf(out,n,"true");
        if(!strcmp(key,"rental_tag_distance"))return snprintf(out,n,"  42.5 ");
        if(!strcmp(key,"rental_period"))return snprintf(out,n,"1.75");
        if(!strcmp(key,"starting_money_max"))return snprintf(out,n," 12500 ");
        if(!strcmp(key,"max_allowed_pricing"))return snprintf(out,n," 2400000 ");
        if(!strcmp(key,"ironhorn_color"))return snprintf(out,n,"  [0.3, 0.4, 0.5]  ");
        if(!strcmp(key,"blackridge_color"))return snprintf(out,n,"[1.00,2,0]");
        if(!strcmp(key,"redstone_color"))return snprintf(out,n,"[0.9, 0.01992,0.1]");
        if(!strcmp(key,"gravel_creek_color"))return snprintf(out,n,".4, .25, .2");
        if(!strcmp(key,"hired_gun_color"))return snprintf(out,n,"[0,0,1]");
        assert(!strcmp(key,"restriction_hours"));
        return snprintf(out,n,"invalid");
    };
    readSettings();
    assert(localFleet.rgb[0]==(FleetColor{.3f,.4f,.5f}) && localFleet.rgb[1]==rentalCompanies[1].paint);
    assert(localFleet.rgb[2]==(FleetColor{.9f,.01992f,.1f}) && localFleet.rgb[3]==(FleetColor{.4f,.25f,.2f}));
    assert(localFleet.rgb[4]==(FleetColor{0,0,1}));
    assert(localNumbers && rentalTagDistance==42.5 && localSettings.rentalSeconds==6300 && localSettings.startMax==1250000 && localSettings.priceMax==240000000 && localSettings.lockSeconds==86400);
    fake.Setting=+[](const char*,const char* key,char* out,int n){
        return snprintf(out,n,"%s",!strcmp(key,"rental_tag_distance")?"-80":"");
    };
    readSettings();assert(rentalTagDistance==25 && localFleet==FleetPalette{});
    fake.Setting=nullptr;readSettings();assert(!localNumbers && rentalTagDistance==25 && localSettings==Settings{});
    testTagView();
    puts("PASS loader INI values and independent missing or invalid setting defaults.");
    if(chain){
        assert(expected.size()==hookedTargets.size());
        for(auto [site,target]:expected)assert(hookedTargets.at(site+shift)==target+shift);
        printf("PASS all %zu hook sites and targets rediscovered after moving every image section.\n",expected.size());
    }
    assert(layout.steamUserVersion==23 && layout.steamFriendsVersion==17);
    auto& menuBinding=menu::binding;
    assert(menuBinding.logo.at && menuBinding.logo.to && seen.count(menuBinding.logo.at));
    printf("Menu renderer source %x. Shop texture lookup %x.\n",menuBinding.logo.at,layout.texture);
    printf("Register %x row %x cursor %x child %x / %x\n",menuBinding.call.at,menuBinding.rowHit,menuBinding.position,menuBinding.beginChild,menuBinding.endChild);
    assert(menuBinding.rowHit && menuBinding.position && menuBinding.beginChild && menuBinding.endChild);
    assert(menu::sheet.controls.row==registerRow);
    assert(layout.lookup[3].shared==chain && stock.size()==34 && stock.count("large_loader"));
    assert(!rt.playing);
    vector<uint8_t> storage(0x40000),net(0x4000),peer(0x500);
    auto w=Ptr(storage.data()),n=Ptr(net.data()),p=Ptr(peer.data());
    store(w+layout.netActive,uint8_t(1));store(w+layout.netHost,uint8_t(1));
    store(w+layout.steam,Id(42));store(w+layout.steam+8,Id(63));
    store(w+layout.credits,120.5);
    assert(layout.missionActive && layout.taskDefs && layout.taskStates);
    vector<uint8_t> defs(3*layout.definitionStride),states(3*layout.stateStride);
    Ptr df=Ptr(defs.data()),st=Ptr(states.data());
    store(w+layout.taskDefs,Vec{df,df+defs.size(),df+defs.size()});
    store(w+layout.taskStates,Vec{st,st+states.size(),st+states.size()});
    assert(!readObjectives(w));store(w+layout.missionActive,uint8_t(1));
    states[0]=states[layout.stateStride]=1;
    assert(readObjectives(w)==Book::progress(2,3));
    states[2*layout.stateStride]=2;assert(!readObjectives(w));
    states[2*layout.stateStride]=0;
    store(w+layout.taskStates+8,st+states.size()-1);assert(!readObjectives(w));
    store(w+layout.taskStates+8,st+states.size());
    store(n+layout.host,uint8_t(1));
    Ptr vtable[]={0,0,Ptr(sent)},conn=Ptr(vtable),peers[]={p};
    store(n+layout.peerList,Ptr(peers));store(n+layout.peerList+8,Ptr(peers+1));
    store(p,Ptr(&conn));store(p+8,int(1));
    assert(!mouse);
    registerFixture(w,image);
    auto pointer=temp/"DirtTownMoneyMatters-42.last";
    std::filesystem::remove(pointer);
    assert(start(0,0x5510,1920,1080));
    loading=true;picturesSeen.clear();
    next(w,"F2",0);next(w,"",0);
    assert(mouse && rt.view.admin && !rt.initialized && ImGui::GetDrawData()->TotalVtxCount>100);
    auto file=path;path.clear();loading=false;nowMs+=800;
    next(w,"");assert(rt.waiting && strstr(rt.waiting,"save path") && !rt.initialized && mouse);
    path=file;nowMs+=800;next(w,"");next(w,"");
    assert(rt.initialized && rt.view.admin && pictures && mouse);
    assert(buttonCalls>0 && layout.button && layout.measureButton);
    assert(layout.decode && layout.texture && layout.packImage && looseCalls>0);
    assert(rt.images.at("cz_580_paver").report==2 && rt.images.at("excavator").report==1);
    assert(!art::safeKey("../x") && !art::safeKey("C:/test") && art::safeKey("bucket-1"));
    assert(picturesSeen.size()>=6 && rt.g.items.size()==38);
    auto &items=rt.g.items;
    assert(items.at("truck").group==Category::Vehicles && !items.at("truck").modded);
    assert(items.at("excavator").title=="Excavator" && !items.at("excavator").gamePrice);
    assert(items.at("pipe").supply() && !rt.g.automatic.count("pipe") && items.at("pipe").base==5000);
    assert(!items.at("truck").modded && items.at("truck").base==387525);
    assert(!rt.g.automatic.count("truck") && !rt.g.automatic.count("excavator") && rt.g.automatic.count("cz_580_paver"));
    for(auto& [id,q]:rt.g.automatic)assert(items.at(id).modded && items.at(id).group==Category::Vehicles && q.price>=9000000 && q.price<=maxPrice);
    assert(items.at("mod_trailer").modded && !items.at("unavailable").available);
    ui::View filters;
    assert(!rt.g.automatic.count("unavailable") && !picturesSeen.count("unavailable"));
    const auto totals=filters.categoryCounts(items);
    for(auto [group,count]:std::map<Category,size_t>{{Category::Vehicles,13},{Category::Attachments,17},
      {Category::Trailers,5},{Category::Materials,2},{Category::Mods,4},{Category::All,37}}){
        filters.page=group;assert(filters.matches(items).size()==count && totals[int(group)]==int(count));
    }
    assert(!items.count("matdisp"));
    registry.push_back({"matdisp","Material Dispenser",0,0,{}});
    nowMs+=1600;next(w,"");
    assert(items.at("matdisp").modded && items.size()==39);
    filters.page=Category::Mods;assert(filters.matches(items).size()==5);
    // Empty price list still gives a usable equipment catalog.
    Catalog extra;
    auto known=stock;stock.clear();assert(catalog(extra));
    assert(!extra.at("truck").autoPriced() && extra.at("truck").base==387525);
    stock=known;
    auto backup=catalogData;catalogData={};assert(catalog(extra) && extra.size()==39);catalogData=backup;
    for(int i=0;i<6;i++)tick(w);
    assert(rt.g.ready() && !rt.g.armed() && !rt.g.blockSpawner());
    auto stockRun=[&](){
        auto prior=normalBuys;
        auto funds=rt.g.book->balance(rt.g.self);
        auto cash=read<double>(w+layout.credits);
        Str loader{"loader",6,{}};auto key=Ptr(&loader);
        auto nativeCatalogBefore=catalogData;
        auto oldDesc=entries[0].label;
        auto previousOffer=entries[2];
        assert(stock.count("hauler"));
        entries[2]={{"hauler",6,{}},{"Articulated hauler",18,{}},12789.5f,0};
        entries[0].label={"Native description",18,{}};
        catalogData.end=catalogData.cap=Ptr(entries+4); // priced but unregistered
        assert(board(0x5510,w,0,1)==98 && !rt.atBoard && rt.shown.empty() && !nativeFrame);
        assert(catalogData.end==Ptr(entries+4) && entries[3].cost==75);
        loading=true;assert(board(0x5510,w,0,1)==98 && !nativeFrame);loading=false;
        registry.push_back({"orphan_id","Late native item",0,2,{}});
        assert(board(0x5510,w,0,1)==98 && !nativeFrame);
        registry.pop_back();
        entries[2]=previousOffer;
        entries[0].label=oldDesc;
        catalogData=nativeCatalogBefore;
        assert(buy(w,key) && normalBuys==prior+1 && !rt.g.sent && !check(w,1,key));
        assert(listed<0>(w,key) && listed<1>(w,key));
        assert(lookup<1>(w+layout.owners,"loader",6)==w+layout.owners+24);
        assert(rt.g.book->balance(rt.g.self)==funds && read<double>(w+layout.credits)==cash);
    };
    stockRun();
    assert(!rt.wallet.privateShop && savedProfile().find("hauler")!=string::npos);
    worldClasses=R"("hauler", "truck", "other_mod", "normal_unlock")";
    int ordinaryWrites=profileWrites;
    moneySave<0>(w+layout.owners,314.25);
    assert(profileWrites==ordinaryWrites+1 && profileValue==314.25 && savedProfile().find("normal_unlock")!=string::npos);
    puts("PASS next ordinary world accepts new unlocks and retains native hauler offer, price and category.");
    auto clickEnable=[&](){
        auto window=ImGui::FindWindowByName("DirtTownMoneyMatters##dmm");
        ImGui::NewFrame();
        ImGui::PushFont(rt.view.bold,22);
        float stationWidth=ImGui::CalcTextSize("FORWARD STATION").x;
        ImGui::PopFont();ImGui::PushFont(rt.view.bold,19);
        int x=int(window->Pos.x+17+18+18+19+12+stationWidth+ImGui::CalcTextSize("MONEY MATTERS").x);
        ImGui::PopFont();ImGui::Render();
        ImGui::GetIO().AddMousePosEvent(x,window->Pos.y+32);next(w,"");next(w,"");
        ImGui::GetIO().AddMouseButtonEvent(0,true);next(w,"");
        ImGui::GetIO().AddMouseButtonEvent(0,false);next(w,"");next(w,"");
        for(int i=0;i<6;i++)tick(w);
    };
    clickEnable();assert(!rt.g.armed() && rt.view.admin && !rt.g.configurable());
    assert(!rt.g.edit(FundingMultiplier,20));
    assert(rt.g.ordinary && !rt.g.edit(SystemMode,1));
    assert(!std::filesystem::exists(rt.g.path) && !std::filesystem::exists(pointer));
    puts("PASS native SHOP, F2, late mod pricing and ordinary gameplay leave sidecar and .last absent.");
    // The rest of this scenario models a pre-contract ledger made by an
    // earlier release. Normal gameplay no longer creates this fixture.
    rt.g.automatic.clear();
    rt.g.io=Job::launch(rt.g.path,{},pricingInputs(rt.g),SIZE_MAX,rt.g.self,temp,0,0,MapOpen::CreateLegacy);
    tick(w);tick(w);tick(w);
    assert(!rt.g.ordinary && rt.g.ready() && std::filesystem::exists(rt.g.path));
    assert(rt.g.edit(SystemMode,1));tick(w);tick(w);
    next(w,"F2");next(w,"");assert(!mouse && !rt.view.admin);
    for(int i=0;i<6;i++)tick(w);
    assert(rt.g.ready() && !rt.g.edit(Price,1000,0,"unavailable"));next(w,"Ctrl+F1");assert(!rt.view.admin && !mouse);
    {
        Prices stockPrices;assert(stockPrices.set(w));
        checkStationOrder(*shopOffers());
        assert(rt.shown.at("truck")==387525 && rt.shown.at("excavator")==2000000 && rt.shown.at("pipe")==5000);
        assert(rt.shown.at("tipper")==500000 && rt.shown.at("dozer")==1200000 && rt.shown.at("hauler")==1000000 && rt.shown.at("large_loader")==800000);
        for(const char* key:{"dozer","hauler","large_loader","excavator","tipper"}){
            assert(!rt.g.automatic.count(key) && !items.at(key).autoPriced());
            assert(!rt.g.book->useGameAccess(items.at(key),42));
        }
        assert(!rt.g.book->hasPrice(items.at("truck")) && !rt.g.book->hasPrice(items.at("excavator")));
    }
    rt.g.contractNumber=12345; // Simulate attached contract UI for the focus tests.
    // Close with text entry active. Never leave the mod mouse owner active.
    auto &io=ImGui::GetIO();
    auto clickUI=[&](int x,int y){
        io.AddMousePosEvent(x,y);next(w,"");next(w,"");
        io.AddMouseButtonEvent(0,true);next(w,"");io.AddMouseButtonEvent(0,false);next(w,"");
    };
    for(int method=0;method<3;method++){
        next(w,"F2");next(w,"");assert(mouse && rt.view.admin);
        clickUI(1280,697);
        auto gui=ImGui::GetCurrentContext();
        assert(gui->ActiveId && gui->ActiveId==gui->InputTextState.ID);
        if(method==0)next(w,"F2");
        if(method==1){io.AddKeyEvent(ImGuiKey_Escape,true);next(w,"");io.AddKeyEvent(ImGuiKey_Escape,false);}
        if(method==2)clickUI(1529,169);
        assert(!rt.view.admin && !mouse && !gui->ActiveId);
        next(w,"");assert(!mouse && !io.WantTextInput);
    }
    next(w,"F2");next(w,"");clickUI(854,222);clickUI(417,377);
    assert(rt.view.ruleWarning && rt.view.rules && mouse && !rt.g.book->rescues);
    next(w,"F2");next(w,"");
    assert(!mouse && !rt.view.ruleWarning && !rt.view.admin && !rt.view.rules && !rt.g.book->rescues);
    assert(!rt.g.pendingSetting(RescueRule) && ImGui::GetCurrentContext()->OpenPopupStack.empty());
    next(w,"F2");next(w,"");clickUI(854,222);clickUI(417,377);
    assert(rt.view.ruleWarning && mouse);
    rt.g.contractNumber=0;
    next(0,"");assert(!mouse && !rt.view.ruleWarning && !rt.view.rules);
    assert(!rt.g.pendingSetting(RescueRule) && ImGui::GetCurrentContext()->OpenPopupStack.empty());
    next(w,"",1);
    assert(rt.g.edit(Spawner,1));tick(w);tick(w);
    int initialClosures=closeCount;
    next(w,"",0);next(w,"",0);next(w,"",0);next(w,"");assert(!mouse && closeCount==initialClosures+1);
    assert(!rt.g.edit(Spawner,0) && !rt.g.edit(SystemMode,0));
    rt.g.wallTime=[](){return int64_t(std::time(nullptr))+ruleLockSeconds;};
    assert(rt.g.edit(Spawner,0));tick(w);tick(w);
    next(w,"",1);
    assert(rt.g.edit(Spawner,1));tick(w);tick(w);
    next(w,"",0);next(w,"F2",0);next(w,"",0);
    assert(rt.view.admin && mouse && pictures>0);
    next(w,"F2");assert(!rt.view.admin && !mouse);
    for(auto [key,cost]:std::map<string,Cash>{{"loader",30000},{"excavator",35000},{"cz_580_paver",12500},{"pipe",5000}}){
        assert(rt.g.edit(Price,cost,0,key));tick(w);tick(w);
    }
    catalogData.end=catalogData.cap=Ptr(entries+4);
    {
        // Verify the exact offer getter used by the native grid. The
        // ordinary purchase register must return to full prices afterwards.
        RentalPass pass;stationRental=&pass;
        Prices rentals;assert(rentals.set(w));
        auto rows=*shopOffers();bool found=false;
        for(auto p=rows.start;p<rows.end;p+=sizeof(NativeOffer)){
            auto id=keyOf(p);
            assert(rentalModel(id) || rentalPart("excavator",id) || rentalPart("large_loader",id));
            assert(rt.shown.at(id)==rt.g.book->rentalPrice(rt.g.items.at(id),rt.g.rentalPlayers()));
            if(id=="excavator"){found=true;assert(classify<0>("excavator",9)==1);}
        }
        assert(found);
        for(auto k:{"excavator_bucket","large_bucket","loader_planing_bucket","rock_bucket","rock_claw","breaker","tiltrotator","forks","jib"})
            assert(rt.shown.count(k) && classify<0>(k,strlen(k))==0);
        assert(!rt.shown.count("bucket") && !rt.shown.count("tipper"));
        rt.view.selectCompany(rentalCompanies[4]);
        {
            Prices empty;assert(empty.set(w) && rt.shown.empty());
            auto none=*shopOffers();assert(none.start==none.end);
        }
        rt.view.selectCompany(rentalCompanies[0]);
        stationRental=nullptr;
    }
    for(int j=0;j<6;++j)assert(board(0x5510,w,0,1)==42 && boardDraw==j+1);
    {
        // The native catalog starts with loader then pipe. Check stable ties
        // and cent differences too small for a native float to represent.
        auto& quotes=rt.g.book->prices;
        const auto saved=quotes;
        quotes["pipe"]=maxPrice-1;
        for(auto price:{maxPrice-1,maxPrice}){
            quotes["loader"]=price;
            Prices snapshot;assert(snapshot.set(w));
            auto ids=checkStationOrder(*shopOffers());
            assert((std::find(ids.begin(),ids.end(),"loader")<std::find(ids.begin(),ids.end(),"pipe"))==(price==maxPrice-1));
        }
        quotes=saved;
    }
    assert(rt.g.edit(Price,0,0,"loader"));tick(w);tick(w);
    {
        Prices restricted;
        assert(restricted.set(w) && shopOffers()->start && !rt.shown.count("loader"));
        checkStationOrder(*shopOffers());
        assert(classify<0>("loader",6)==255 && items.count("loader"));
        Record stale;stale.user=42;stale.request=917;put(stale.key,"loader");
        assert(order(*rt.g.book,items,stale)==Missing);
    }
    assert(rt.g.edit(Price,30000,0,"loader"));tick(w);tick(w);
    assert(!items.at("orphan_id").available && rt.skipped.count("orphan_id"));
    filters.page=Category::All;put(filters.search,"orphan_id");
    assert(filters.matches(items).empty() && !filters.categoryCounts(items)[int(Category::Other)]);
    registry.push_back({"orphan_id","Late item",0,2,{}});
    BoardData late;assert(catalog(extra,&late) && extra.at("orphan_id").available && late.groups.at("orphan_id")==1);
    assert(filters.matches(extra).size()==1);
    registry.pop_back();catalogData=backup;
    // IDs reported by the forward station in the 25c710534b58 crash log.
    const auto countBefore=registry.size();
    const char* pack[]={"bagger288","bulldozer_d11","cat995_native","cat995_bigbucket","cz_580_paver","dragline",
        "liebherr_r9350","paver_6908_v1","scraper_627f","scraper_657e","strip_miner","tracked_stacker","tracked_stacker_long"};
    for(auto id:pack)registry.push_back({id,id,0,0,{}});
    assert(catalog(items));tick(w);tick(w);
    assert(rt.g.automatic.at("bagger288").price==maxPrice);
    for(auto id:{"bulldozer_d11","scraper_627f","scraper_657e","tracked_stacker_long"})
        assert(rt.g.automatic.at(id).price<100000000);
    {
        Prices full;
        assert(full.set(w) && shopOffers()->start);
        checkStationOrder(*shopOffers());
        assert(rt.shown.at("bagger288")==maxPrice);
        for(const auto& [id,price]:rt.shown)assert(price>0 && price<=maxPrice);
        for(auto id:pack)assert(items.at(id).modded && rt.shown.count(id) && classify<0>(id,strlen(id))==1);
        // Validate both art hooks, and the native grey-fill branch.
        ImGui::NewFrame();auto list=ImGui::GetBackgroundDrawList();
        auto before=looseCalls;
        preview<0>(0x5510,list,"cz_580_paver",{0,0},{180,100},4,ImDrawFlags_RoundCornersTop);
        preview<1>(0x5510,list,"cz_580_paver",{0,0},{330,180},0,0);
        assert(looseCalls==before+2);
        for(auto id:pack)ui::noPicture(items.at(id),list,{0,0},{180,100});
        ImGui::Render();
        loading=true;assert(shopOffers()==&noOffers && rt.shown.empty());loading=false;
    }
    registry.resize(countBefore);
    assert(board(0x5510,w,0,1)==42);
    assert(entries[0].cost==3875 && read<double>(w+layout.credits)==20400 && shopOffers()==&noOffers && !boardGroups);
    auto k=Ptr(&entries[0].key);
    assert(check(w,0,k));assert(!listed<0>(w,k));assert(lookup<1>(w+layout.owners,"loader",6)==w+layout.owners+8);
    if(chain){
        assert(lookup<3>(w+layout.owners,"loader",6)==w+layout.owners+8 && priorCalls==1);
        assert(lookup<3>(w+layout.owners,"other",5)==w+layout.owners+16 && priorCalls==2);
    }
    assert(!rt.g.startingFundsLocked(42));
    assert(!buy(w,k));tick(w);tick(w);assert(rt.g.book->balance(42)==2010000);
    assert(rt.g.startingFundsLocked(42) && !rt.g.edit(Start,100,42));
    assert(listed<0>(w,k) && listed<1>(w,k) && !check(w,0,k) && check(w,1,k));
    assert(lookup<1>(w+layout.owners,"loader",6)==w+layout.owners);
    if(chain)assert(lookup<3>(w+layout.owners,"loader",6)==w+layout.owners && priorCalls==3);
    pump<0>(n,w);tick(w);tick(w);
    Session remote;remote.begin(false,63,117,"Player 0063",1,{});
    remote.current=nowMs;
    auto send=[&](Message &m){
        Vec pkt{Ptr(&m),Ptr(&m)+m.size(),Ptr(&m)+m.size()};
        nowMs+=100;rx<0>(n,w,p,&pkt);tick(w);tick(w);tick(w);tick(w);
        for(int j=0;j<64;j++){
            msg=Message{};pump<1>(n,w);
            if(msg.type!=State)break;
            remote.current=nowMs;remote.fromHost(msg);
        }
    };
    Message m;assert(remote.forHost(m));send(m);
    assert(remote.ready() && !remote.book->owns(63,"loader"));
    assert(remote.blockSpawner() && !remote.edit(Spawner,0) && !rt.g.confirmed(1));
    // Run the guest's real frame callback and return its Hello through
    // the simulated connection. The host must not acknowledge TX alone.
    std::swap(rt.g,remote);
    role=1;store(w+layout.local,1);store(w+layout.netHost,uint8_t(0));
    store(n+layout.host,uint8_t(0));store(p+8,int(0));
    assert(rt.g.book->people.at(63).name=="Player 0063");
    steamVersion=17;myLabel="Jamie";rt.nextPersona=0;
    next(w,"",0);assert(rt.g.appliedRule==rt.g.book->spawnerSerial && !mouse);
    assert(rt.g.name=="Jamie");
    rt.g.lastTry=0;msg=Message{};pump<0>(n,w);
    assert(msg.type==Hello && !strcmp(msg.key,"F10.blocked"));
    assert(!strcmp(msg.name,"Jamie"));
    steamVersion=0;steam=Steam{};m=msg;std::swap(rt.g,remote);
    role=0;store(w+layout.local,0);store(w+layout.netHost,uint8_t(1));
    store(n+layout.host,uint8_t(1));store(p+8,int(1));
    send(m);assert(rt.g.confirmed(1));
    assert(rt.g.book->people.at(63).name=="Jamie" && remote.book->people.at(63).name=="Jamie");
    // Exercise the same connection and the shop's actual price table on the
    // simulated guest. One price is changed, hidden, then restored.
    auto resync=[&](){
        remote.lastTry=0;assert(remote.forHost(m));send(m);assert(remote.ready());
    };
    for(Cash quote:{32500,1000,0,30000}){
        assert(rt.g.edit(Price,quote,0,"loader"));tick(w);tick(w);resync();
        std::swap(rt.g,remote);
        {
            Prices offered;assert(offered.set(w));
            assert(quote?rt.shown.at("loader")==quote:!rt.shown.count("loader"));
            bool found=false;
            auto rows=*shopOffers();
            auto order=checkStationOrder(rows);
            if(quote==1000)assert(order.front()=="loader");
            for(Ptr row=rows.start;row<rows.end;row+=sizeof(NativeOffer)){
                if(keyOf(row)!="loader")continue;
                found=true;assert(read<NativeOffer>(row).cost==float(quote/100.));
            }
            assert(found==bool(quote));
        }
        std::swap(rt.g,remote);
        printf("Simulated guest SHOP loader: %.2f %s\n",quote/100.,quote?"visible":"hidden");
    }
    puts("PASS Forward Station prices low to high, stable ties, exact cents, mod prices, hidden rows and guest price changes.");
    expectedSet=w+layout.owners;
    assert(rt.g.edit(Forward,1));tick(w);tick(w);resync();
    assert(remote.book->forward);
    auto guestProfile=[&](double want){
        auto hostWallet=rt.wallet;
        double beforeHost=read<double>(w+layout.credits);
        std::swap(rt.g,remote);
        role=1;store(w+layout.local,1);store(w+layout.netHost,uint8_t(0));
        rt.g.profileSupported=true;rt.wallet={};
        const double ordinary=7859.8125;
        store(w+layout.credits,ordinary);
        worldClasses=R"("hauler", "dozer", "guest_mod")";
        saveProfile(expectedSet,ordinary);
        auto priorShop=savedProfile();
        worldClasses=R"("loader", "guest_contract_item")";
        int previous=profileWrites;
        accountUpdates(w);accountUpdates(w);
        assert(profileWrites==previous && read<double>(w+layout.credits)==want);
        moneySave<0>(expectedSet,want);
        assert(profileWrites==previous && savedProfile()==priorShop && read<double>(w+layout.credits)==want);
        moneySave<1>(expectedSet,want);
        assert(read<double>(w+layout.credits)==ordinary && profileWrites==previous && savedProfile()==priorShop);
        printf("PASS guest ID 63 displays %.2f, ordinary credits and unlocks preserved through autosave and exit.\n",want);
        std::swap(rt.g,remote);role=0;store(w+layout.local,0);store(w+layout.netHost,uint8_t(1));
        rt.wallet=hostWallet;store(w+layout.credits,beforeHost);accountUpdates(w);
    };
    guestProfile(20400.);
    remote.buy("loader",30000);assert(remote.forHost(m));send(m);
    assert(remote.book->owns(63,"loader") && !check(w,1,k) && rt.g.book->balance(63)==2010000);
    guestProfile(20100.);
    assert(rt.g.edit(Forward,0));tick(w);tick(w);resync();assert(!remote.book->forward);
    assert(check(w,1,Ptr(&entries[1].key)));
    remote.buy("pipe",5000);assert(remote.forHost(m));send(m);
    assert(deliveries==1 && remote.book->history.size()==3);
    {
        auto label=[](double amount){
            Str out{};assert(jobAmount(&out,amount)==&out);
            return string(out.data,out.len);
        };
        auto hint=[](const char* explanation,float size){
            hintSize=size;
            hintLines.clear();hintPoints.clear();
            ImGui::NewFrame();
            ImGui::SetNextWindowSize({750,480});
            ImGui::Begin("esc card");
            auto point=ImGui::GetCursorScreenPos();
            jobHint(519,4,point,"tick a job to keep it on screen",0,0xFFA37442);
            assert(hintLines.size()==(explanation?2:1));
            assert(hintLines[0]=="tick a job to keep it on screen");
            assert(hintPoints[0].x==point.x && hintPoints[0].y==point.y);
            if(explanation){
                assert(hintLines[1]==explanation && hintLines[1].find('\n')==string::npos);
                assert(hintPoints[1].x==point.x && hintPoints[1].y==point.y+size*1.2f);
            }
            auto after=ImGui::GetCursorScreenPos();
            assert(after.x==point.x && after.y==hintPoints.back().y);
            ImGui::Dummy({600,1.3f*size});
            assert(ImGui::GetCursorScreenPos().y>=hintPoints.back().y+size);
            ImGui::End();ImGui::Render();
        };
        assert(label(0)=="native");
        assert(label(250000)=="$137,500");
        hint("Payout per player = (job reward / 2 players) + 10%",15);
        assert(remote.hostPlayerCount==2);
        std::swap(remote,rt.g);
        assert(label(250000)=="$137,500" && rt.g.refreshRoster);
        rt.g.refreshRoster=false;
        assert(label(250000)=="$137,500" && !rt.g.refreshRoster);
        // A pinned job drew this tick. Reopen Escape after another frame.
        ImGui::NewFrame();ImGui::Render();
        hint("Payout per player = (job reward / 2 players) + 10%",30);
        assert(rt.g.refreshRoster);
        rt.g.hostPlayerCount=4;
        hint("Payout per player = (job reward / 4 players) + 10%",15);
        for(int row=0;row<6;row++)assert(label(250000)=="$68,750");
        assert(hintLines.size()==2);
        rt.g.hostPlayerCount=0;hint("Updating player count...",15);assert(label(250000)=="...");
        rt.g.hostPlayerCount=2;
        rt.g.advertisedMode=-1;assert(label(250000)=="native");hint(nullptr,15);rt.g.advertisedMode=1;
        std::swap(remote,rt.g);
        rt.g.ordinary=true;assert(label(250000)=="native");hint(nullptr,15);rt.g.ordinary=false;
        rt.g.online[1]=0;assert(label(250000)=="$275,000");
        hint("Solo payout = job reward + 10%",15);
        rt.g.online[1]=63;
        puts("PASS one Jobs hint, matching text style, scaled spacing, amount-only tasks, refresh and vanilla fallback.");
    }
    store(w+layout.jobIncome,17.25);
    for(int i=0;i<5;i++)tick(w);
    assert(rt.g.book->balance(63)==2005949 && rt.g.book->balance(42)==2010949);
    Str vehicle{"excavator",9,{}},paver{"cz_580_paver",12,{}};
    assert(!listed<0>(w,Ptr(&vehicle)) && check(w,0,Ptr(&vehicle)));
    assert(!buy(w,Ptr(&vehicle)));tick(w);tick(w);
    assert(listed<1>(w,Ptr(&vehicle)) && !check(w,0,Ptr(&vehicle)) && check(w,1,Ptr(&vehicle)));
    remote.buy("cz_580_paver",12500);assert(remote.forHost(m));send(m);
    assert(remote.book->owns(63,"cz_580_paver") && !check(w,1,Ptr(&paver)) && check(w,0,Ptr(&paver)));
    assert(rt.g.book->balance(63)==1993449 && rt.g.book->balance(42)==1975949);
    assert(!rt.g.edit(SystemMode,0));
    rt.g.wallTime=[](){return int64_t(std::time(nullptr))+2*ruleLockSeconds;};
    assert(rt.g.edit(SystemMode,0));tick(w);tick(w);resync();
    assert(!remote.armed() && !rt.g.armed() && !remote.blockSpawner() && !rt.g.blockSpawner());
    assert(!rt.wallet.active && read<double>(w+layout.credits)==120.5);
    // Turning off a legacy ledger cannot make its mixed ownership set safe to save.
    auto beforeDisable=profileWrites;
    moneySave<0>(w+layout.owners,314.25);assert(profileWrites==beforeDisable);
    stockRun();
    int writesBefore=profileWrites;store(w+layout.jobIncome,117.25);
    for(int i=0;i<5;i++)tick(w);
    assert(profileWrites==writesBefore && rt.g.book->balance(42)==1975949);
    remote.appliedFrame(false);resync();
    assert(rt.g.peers[1].modeAck==rt.g.book->modeRevision);
    assert(rt.g.edit(SystemMode,1));tick(w);tick(w);resync();tick(w);
    assert(rt.g.armed() && remote.armed() && remote.blockSpawner() && rt.g.blockSpawner());
    assert(rt.g.book->balance(42)==1975949 && remote.book->owns(63,"cz_580_paver"));
    assert(!check(w,1,Ptr(&paver)) && check(w,0,Ptr(&paver)));
    printf("PASS: host Enable checkbox, stock catalog orphan and missing registry safety, native purchase, ownership, F10, guest off receipt, restored mod balances and rules.\n");
    assert(start(0,0x5510,1920,1080));role=1;store(w+layout.local,1);store(w+layout.netHost,uint8_t(0));
    next(w,"F2",1);assert(rt.g.unconfirmedGuest() && !rt.g.armed() && !rt.view.admin && rt.view.rules && mouse);
    rt.g=remote;next(w,"",0);assert(mouse && rt.view.rules && !rt.view.admin);
    assert(ImGui::FindWindowByName("Shop Rules##dtmm")->Active);
    next(w,"F2",0);assert(!rt.view.rules && !mouse);
    rt.g.book->disableSpawner=false;next(w,"",1);
    // A guest may lose the session before the engine flushes the world.
    // Exercise the real slot-change reset while the next catalog is unavailable.
    assert(rt.wallet.privateShop && rt.g.local==1);
    auto guestShop=savedProfile();
    auto guestCash=rt.wallet.ordinary;
    int guestWrites=profileWrites;
    role=0;store(w+layout.local,0);store(w+layout.netHost,uint8_t(1));
    loading=true;assert(!ensure(w));loading=false;
    assert(rt.g.local==0 && rt.wallet.privateShop && read<double>(w+layout.credits)==guestCash);
    moneySave<0>(expectedSet,0);moneySave<1>(expectedSet,0);
    assert(profileWrites==guestWrites && savedProfile()==guestShop);
    puts("PASS disconnected guest keeps the original shop through a slot change and late exit write.");
    assert(start(0,0x5510,1920,1080));role=0;store(w+layout.local,0);store(w+layout.netHost,uint8_t(1));
    for(int i=0;i<5;i++)tick(w);
    assert(rt.g.blockSpawner() && rt.g.ready() && rt.g.book->owns(63,"loader") && rt.g.book->history.size()==5);
    assert(rt.g.book->owns(63,"cz_580_paver") && rt.g.book->owns(42,"excavator") && rt.g.book->prices.at("excavator")==35000);
    expectedSet=w+layout.owners;
    assert(rt.g.book->tasks()==3 && rt.g.book->done()==2 && !rt.g.book->complete());
    states[2*layout.stateStride]=1;nowMs+=500;
    for(int j=0;j<5;++j)tick(w);
    assert(rt.g.book->complete() && !rt.g.book->eligible());
    int before=profileWrites;
    assert(rt.g.profileSupported && rt.g.edit(Forward,1));
    for(int j=0;j<5;++j)tick(w);
    assert(rt.g.book->eligible() && profileWrites==before && read<double>(w+layout.credits)==19759.49);
    store(w+layout.jobIncome,127.25); // $10 earned after rearming, above the normal-game $117.25 baseline.
    for(int j=0;j<5;++j)tick(w);
    assert(profileWrites==before && read<double>(w+layout.credits)==19770.49);
    assert(rt.g.edit(Forward,0));for(int j=0;j<5;++j)tick(w);
    assert(!rt.g.book->forward && profileWrites==before);
    assert(rt.g.edit(Forward,1));for(int j=0;j<5;++j)tick(w);
    assert(rt.g.activeForwarding());int activeWrites=profileWrites;
    store(w+layout.missionActive,uint8_t(0));nowMs+=500;
    tick(w);assert(!rt.g.verifiedObjectives() && !rt.g.edit(Forward,1));
    for(int j=0;j<5;++j)tick(w);
    assert(!rt.g.book->forward && !rt.g.book->eligible() && profileWrites==activeWrites);
    store(w+layout.missionActive,uint8_t(1));nowMs+=500;
    for(int j=0;j<5;++j)tick(w);
    assert(rt.g.verifiedObjectives() && !rt.g.book->forward && profileWrites==activeWrites);
    steamVersion=17;myLabel="Morgan";rt.nextPersona=0;
    for(int j=0;j<5;++j)tick(w);
    assert(rt.g.book->people.at(42).name=="Morgan" && rt.g.book->people.at(63).name=="Jamie");
    steamVersion=0;steam=Steam{};
    // Exercise game-to-mod contracts without executing code from a game image.
    {
        assert(rt.g.rescueSupported && rt.g.startingFundsLocked(42) && rt.g.startingFundsLocked(63));
        assert(!rt.g.edit(Start,100,63) && !rt.g.edit(Start,100,42));
        for(auto call:layout.spawnCalls)assert(!seen.count(call.at));
        assert(rt.g.edit(RescueRule,1));
        for(int i=0;i<6;i++)tick(w);
        assert(rt.g.book->people.at(63).purchased && rt.g.book->rescues);
        Layout::Basis data{},fixed{};
        for(auto& x:layout.bases)if(x.spec)data=x;else if(x.table)fixed=x;
        assert(data.up && fixed.up);
        vector<uint8_t> machine(0x8000),modded(0x8000),spec(0x5000),bodies(2*data.stride);
        Ptr car=Ptr(machine.data()),other=Ptr(modded.data()),cfg=Ptr(spec.data()),body=Ptr(bodies.data());
        store(car,Ptr(bytes.data()+fixed.table));store(car+8,Str{"loader_1",8,{}});
        store(other,Ptr(bytes.data()+data.table));store(other+8,Str{"cz_580_paver_2",14,{}});
        store(other+data.spec,cfg);store(cfg+data.articulated,uint8_t(1));store(cfg+data.index,1);
        store(other+data.bodies,Vec{body,body+bodies.size(),body+bodies.size()});
        Ptr axis=body+data.stride+data.up;
        double up=0;store(axis,Axis{0,1,0,0});store(car+fixed.up,Axis{0,1,0,0});
        assert(chassisUp(other,up) && up==1 && chassisUp(car,up) && up==1);
        store(cfg+data.index,2);assert(!chassisUp(other,up));store(cfg+data.index,1);
        store(car+fixed.up,Axis{});assert(!chassisUp(car,up));store(car+fixed.up,Axis{0,1,0,0});
        Ptr cars[]{car,other};int sims[]{0,1};uint8_t seats[]{1,0},state[]{2,2},owner[]{1,2};Id ids[]{42,63};
        auto setVec=[&](U at,auto& a){Ptr addr=Ptr(a);store(w+at,Vec{addr,addr+sizeof a,addr+sizeof a});};
        setVec(layout.machines,cars);setVec(layout.simulators,sims);setVec(layout.occupied,seats);
        setVec(layout.spawnState,state);setVec(layout.spawnOwner,owner);setVec(layout.spawnSteam,ids);
        rt.g.online[1]=63;controlledCar=car;rt.g.automatic["cz_580_paver"].spec.kg=200001;
        auto sample=[&](){nowMs+=1250;for(int i=0;i<7;i++)tick(w);};
        sample();assert(rt.g.startingFundsLocked(42) && rt.g.book->people.at(42).purchased);
        store(axis,Axis{0,-1,0,0});sample();assert(rt.g.book->incidents.empty()); // coupled only
        store(axis,Axis{0,1,0,0});seats[1]=1;sample();
        store(car+fixed.up,Axis{1,0,0,0});store(axis,Axis{0,-1,0,0});sample();
        const auto& cases=rt.g.book->incidents;
        assert(cases.size()==2 && cases.at("loader_1").user==42 && cases.at("loader_1").money==900);
        assert(cases.at("cz_580_paver_2").user==63 && cases.at("cz_580_paver_2").money==1800);
        controlledCar=0;sims[1]=0;seats[1]=0;sample();assert(cases.size()==2);
        next(w,"");assert(!mouse && ImGui::GetDrawData()->TotalVtxCount>50);
        store(axis,Axis{0,1,0,0});store(car+fixed.up,Axis{0,1,0,0});sample();assert(cases.empty());
        assert(!rt.g.edit(Start,0,42) && !rt.g.edit(Start,0,63));
        assert(layout.engine && layout.controlledIndex && layout.drivingInputs && layout.parkReleased && fixed.position);
        store(w+layout.controlledIndex,0);store(w+layout.controlledIndex+4,2);
        float inputs[2][0xe4/4]{};setVec(layout.drivingInputs,inputs);
        auto poll=[&](int samples=1){
            for(int i=0;i<samples;i++){nowMs+=250;for(int j=0;j<4;j++)tick(w);}
        };
        poll(2);
        store(car+layout.engineProbes,int8_t(1));store(car+layout.engineWarm,1.f);
        poll();assert(cases.empty());
        store(car+layout.engineWarm,0.f);poll();assert(cases.size()==1 && !strcmp(cases.at("loader_1").name,"flooded"));
        store(car+layout.engineProbes,int8_t(0));poll(2);assert(cases.empty());
        // No known orientation. Flooding still uses the native engine
        // state. A running engine and a warm stopped engine are safe.
        store(car+fixed.up,Axis{});
        rt.watch.vehicles.erase("loader_1");
        store(car+layout.engine,uint8_t(1));store(car+layout.engineProbes,int8_t(1));
        poll(2);assert(cases.empty());
        store(car+layout.engine,uint8_t(0));store(car+layout.engineWarm,1.f);poll();
        assert(cases.empty());
        store(car+layout.engineWarm,0.f);poll(2);
        assert(cases.size()==1 && !strcmp(cases.at("loader_1").name,"flooded"));
        auto floodId=cases.at("loader_1").serial;
        assert(cases.at("loader_1").user==42 && cases.at("loader_1").money==900);
        // Manual respawn remains gated even with no valid chassis angle.
        assert(!resetVehicle<0>(w,0,0,0) && rt.g.recovery.serial==floodId);
        rt.g.recovery={};rt.command={};
        store(w+layout.controlledKind,0);
        store(car+layout.engineWarm,std::numeric_limits<float>::quiet_NaN());
        poll(46);assert(cases.at("loader_1").serial==floodId);
        store(car+layout.engineWarm,0.f);poll(2);assert(cases.at("loader_1").serial==floodId);
        store(car+layout.engineProbes,int8_t(0));poll(2);assert(cases.empty());
        store(w+layout.controlledKind,layout.vehicleKind);
        store(car+fixed.up,Axis{0,1,0,0});poll(2);
        puts("PASS native flood detection and reset guard without a chassis angle, unknown engine, seat exit and dry recovery.");
        store(car+fixed.up,Axis{.9797959f,.2f,0,0});poll(3);assert(cases.empty());
        poll();assert(cases.size()==1 && !strcmp(cases.at("loader_1").name,"tipped"));
        store(car+fixed.up,Axis{0,1,0,0});poll(2);assert(cases.empty());
        assert(layout.treadSpeed && layout.wheelContacts);
        uint8_t grounded[6]={0,1,0,0,0,1};
        store(car+layout.wheelContacts,Vec{Ptr(grounded),Ptr(grounded)+6,Ptr(grounded)+6});
        store(car+layout.treadSpeed,6.070f);
        inputs[0][0]=.85f;poll(42);assert(cases.empty());
        store(car+layout.parkReleased,uint8_t(1));inputs[0][4]=1;poll(42);assert(cases.empty());
        inputs[0][4]=0;inputs[0][12]=1;inputs[0][13]=-1;poll(42);assert(cases.empty());
        inputs[0][12]=inputs[0][13]=0;
        for(int i=0;i<44;i++){store(car+fixed.position,double(i)*.05);poll();}
        assert(cases.empty());inputs[0][0]=0;poll();
        // Loader working against a pile. Hold the tread reading high
        // throughout, even while the driver lifts and releases the pedal.
        uint8_t loaderWheels[4]={1,1,1,1};
        store(car+layout.wheelContacts,Vec{Ptr(loaderWheels),Ptr(loaderWheels)+4,Ptr(loaderWheels)+4});
        inputs[0][0]=1;inputs[0][2]=.65f;poll(20);
        inputs[0][0]=0;inputs[0][3]=.75f;poll(20);
        assert(cases.empty() && !rt.watch.vehicles.at("loader_1").testingDrive);
        inputs[0][2]=inputs[0][3]=0;
        loaderWheels[2]=0;poll(12);assert(cases.empty());
        loaderWheels[2]=1;poll();loaderWheels[2]=0;poll(12);
        assert(cases.empty()); // two separate losses cannot accumulate
        loaderWheels[2]=2;poll(20);assert(cases.empty()); // invalid flags
        store(car+layout.wheelContacts,Vec{});poll(20);assert(cases.empty());
        store(car+layout.wheelContacts,Vec{Ptr(grounded),Ptr(grounded)+6,Ptr(grounded)+6});
        puts("PASS supported bucket work, brief unloading, contact reset and missing contact data.");
        // Use identical synthetic spin telemetry on every Ironhorn model.
        // This exercises the live vehicle monitor, including the instance suffix.
        for(auto& model:ironhornFleet){
            auto label=rentalLabel(string(model.key),12345,89);
            store(car+8,Str{label.c_str(),label.size(),{}});
            loaderWheels[2]=1;store(car+layout.wheelContacts,Vec{Ptr(loaderWheels),Ptr(loaderWheels)+4,Ptr(loaderWheels)+4});
            poll(14);assert(cases.empty());
            loaderWheels[2]=0;poll(12);assert(cases.empty());
            poll();assert(cases.size()==1 && !strncmp(cases.at(label).name,"stuck ",6));
            loaderWheels[2]=1;poll(3);assert(cases.empty());
        }
        store(car+8,Str{"loader_1",8,{}});
        store(car+layout.wheelContacts,Vec{Ptr(grounded),Ptr(grounded)+6,Ptr(grounded)+6});
        puts("PASS synthetic supported and stranded spin for all five Ironhorn model IDs.");
        // The supplied dump has two grounded wheels, spinning treads, no
        // throttle and no engine flooding. The existing contacts cannot clear it.
        store(car+fixed.position,2.0);rt.watch.vehicles.erase("loader_1");
        poll(12);assert(cases.empty());
        poll();assert(cases.size()==1 && !strncmp(cases.at("loader_1").name,"stuck ",6));
        inputs[0][12]=inputs[0][13]=0;store(w+layout.controlledIndex+4,0);poll(4);assert(cases.size()==1);
        assert(cases.at("loader_1").when>=rt.g.now()+14);
        store(car+fixed.position,4.9);poll(2);assert(cases.size()==1);
        store(car+fixed.position,5.0);poll(2);assert(cases.empty());
        store(w+layout.controlledKind,layout.vehicleKind);poll(14);assert(cases.size()==1);grounded[2]=1;poll(3);assert(cases.empty());
        store(car+layout.treadSpeed,0.f);
        puts("PASS wheelspin with two of six contacts, 3 s threshold, 15 s grace, 2.9 vs 3 m and restored grip.");
        store(w+layout.controlledIndex+4,2);poll(2);
        orders=resets=targetIndex=stockDialogs=0;
        auto dialog=[&](int mode=1){return pollDialog(mode,1,0,0,101.75);};
        assert(dialog()==2 && stockDialogs==1); // healthy vehicle
        assert(dialog(3)==2 && stockDialogs==2); // game over
        StationCommand cmd{{"loader",6,{}},{"bucket",6,{}},{0,0,0,0,0,1}};
        auto& g=rt.g;
        auto pressed=[](const char*,const char*,int,bool,Ptr,Ptr,bool,Ptr,int,uint16_t,Ptr){return true;};
        oldStationButton[0]=oldStationButton[1]=+pressed;
        auto button=[](StationButton f,const char* label){return f("button",label,1,false,0,0,false,0,0,0,0);};
        assert(!button(stationButton<0>,"RESPAWN") && !button(stationButton<1>,"RESPAWN"));
        assert(button(stationButton<0>,"SPAWN"));
        cmd.flags[0]=1;orderVehicle(w,Ptr(&cmd));
        assert(!orders && !resetVehicle<1>(w,0,0,0) && !resets);
        cmd.flags[0]=0;
        orderVehicle(w,Ptr(&cmd));assert(orders==1 && resetVehicle<0>(w,0,0,0) && resets==1);
        store(car+fixed.up,Axis{1,0,0,0});poll();
        auto balance=g.book->balance(42);
        store(w+layout.controlledIndex+4,0);assert(dialog(2)==2 && stockDialogs==3);
        store(w+layout.controlledIndex+4,2);
        // Poll the actual replacement registered with the loader. No native
        // message, button or reset can be called before consent.
        assert(!dialog() && !g.recovery.despawn && g.recovery.serial && resets==1);
        assert(!g.confirmRecovery());next(w,"");assert(!dialog());next(w,"");assert(mouse && rt.view.recoveryPopup);
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape,true);next(w,"");
        assert(dialog()==2 && stockDialogs==3);
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape,false);next(w,"");
        assert(!g.recovery.serial && !mouse && g.book->balance(42)==balance && resets==1);
        orderVehicle(w,Ptr(&cmd));assert(orders==1 && g.recovery.despawn && !g.recovery.checked);
        targetIndex=1;next(w,"");assert(!mouse && !g.recovery.serial && orders==1);
        targetIndex=0;orderVehicle(w,Ptr(&cmd));assert(orders==1 && g.recovery.despawn);
        g.recovery.checked=true;assert(g.confirmRecovery() && !g.confirmRecovery());
        cmd.flags[5]=0;cmd.part={};poll();next(w,"");next(w,"");
        assert(!mouse && orders==2 && !g.recovery.serial && g.book->balance(42)==balance-rescueFee);
        store(car+fixed.up,Axis{0,1,0,0});poll(3);assert(cases.empty());
        store(car+fixed.up,Axis{1,0,0,0});
        assert(!dialog(2) && rt.waitingVehicle=="loader_1" && resets==1);
        poll();next(w,"");assert(g.recovery.serial && rt.waitingVehicle.empty());
        assert(!dialog(2) && g.recovery.serial && resets==1);
        next(w,"");assert(!dialog(2) && stockDialogs==3);
        g.recovery.checked=true;assert(g.confirmRecovery());assert(!dialog(2));
        poll();next(w,"");assert(!mouse && resets==1 && !g.recovery.serial);
        assert(dialog(2)==1 && stockDialogs==3); // positive return runs the normal game reset
        assert(resetVehicle<0>(w,0,0,0));next(w,"");
        printf("PASS: stock in-cab dialog bypassed on first draw, cancel, pending save and paid normal game reset.\n");
        assert(!mouse && resets==2 && !g.recovery.serial && g.book->balance(42)==balance-2*rescueFee);
        store(car+fixed.up,Axis{0,1,0,0});poll(3);
        assert(cases.empty());
        // Interrupted by a successful manual recovery, or rule disabled.
        store(car+fixed.up,Axis{1,0,0,0});poll();
        assert(!dialog());next(w,"");assert(mouse);
        store(car+fixed.up,Axis{0,1,0,0});poll(2);next(w,"");assert(!mouse && !g.recovery.serial);
        assert(dialog()==2 && stockDialogs==3);
        assert(!g.edit(RescueRule,0) && g.book->rescueLockLeft(g.now())>0);
        g.wallTime=[](){return int64_t(std::time(nullptr))+ruleLockSeconds;};
        assert(g.edit(RescueRule,0));poll();assert(resetVehicle<0>(w,0,0,0) && resets==3);
        assert(button(stationButton<0>,"RESPAWN") && button(stationButton<1>,"RESPAWN"));
        assert(g.book->balance(42)==balance-2*rescueFee);
        store(w+layout.controlledIndex+4,0);
        printf("PASS: flooded, side resting, rolling, parked, pivoting, stuck, station, manual reset, cancellation, target change and mouse release.\n");
        for(auto field:{layout.drivingInputs,layout.machines,layout.simulators,layout.occupied,layout.spawnState,layout.spawnOwner,layout.spawnSteam})store(w+field,Vec{});
        printf("PASS: host and guest starting funds after purchase, occupied seat, two chassis types, timers and mouse release.\n");
    }
    {
        // Reuse the same world address across a solo contract, an ordinary
        // session, an incomplete guest replay and an ordinary guest session.
        int writes=profileWrites;
        auto before=savedProfile();
        assert(start(0,0x5510,1920,1080));
        rt.site=w;rt.initialized=true;rt.g.host=true;rt.g.contractNumber=12345;
        rt.g.failure=true;
        moneySave<0>(expectedSet,0);moneySave<1>(expectedSet,0);
        assert(profileWrites==writes && savedProfile()==before);
        // No existing file must stay that way for first-time players.
        std::filesystem::remove(temp/"owned.toml");
        assert(start(0,0x5510,1920,1080));
        rt.site=w;rt.initialized=true;rt.g.local=1;rt.g.advertisedMode=1;
        rt.g.total=100;rt.g.book->enabled=false;
        moneySave<0>(expectedSet,20400.0);
        rt.g.advertisedMode=-1;rt.g.failure=true;
        moneySave<1>(expectedSet,0);
        assert(profileWrites==writes && !std::filesystem::exists(temp/"owned.toml"));
        for(int slot:{0,1}){
            assert(start(0,0x5510,1920,1080));
            rt.site=w;rt.initialized=true;rt.g.host=!slot;rt.g.local=slot;
            rt.g.loaded=true;rt.g.book->enabled=false;rt.g.advertisedMode=0;
            worldClasses=R"("dozer", "hauler")";
            moneySave<0>(expectedSet,84.5);
            assert(profileWrites==writes+1 && savedProfile().find("hauler")!=string::npos);
            worldClasses=R"("dozer", "hauler", "new_unlock")";
            moneySave<1>(expectedSet,94.);
            assert(profileWrites==writes+2 && profileValue==94. && savedProfile().find("new_unlock")!=string::npos);
            writes+=2;
        }
        puts("PASS solo ledger failure, partial guest replay, no prior profile, normal host/guest autosave and exit.");
    }
    {
        // A vanilla host never sends a State. Exercise the actual shop,
        // network pump, spawner sheet, ownership and native save hooks.
        assert(start(0,0x5510,1920,1080));
        role=4;networkSession=true;
        store(w+layout.local,4);store(w+layout.steam+4*8,Id(177));
        store(w+layout.netActive,uint8_t(1));store(w+layout.netHost,uint8_t(0));
        store(n+layout.host,uint8_t(0));store(p+8,int(0));
        store(w+layout.credits,141950.);
        int writes=profileWrites;
        for(int elapsed:{0,100,5000,60000}){
            nowMs+=elapsed;
            assert(board(0x5510,w,0,1)==98 && !rt.atBoard);
            msg=Message{};pump<0>(n,w);
            if(elapsed!=100)assert(msg.type==Hello && msg.nonce==rt.g.nonce && !msg.key[0]);
            next(w,"",1);
            assert(rt.g.local==4 && rt.g.unconfirmedGuest() && !rt.g.armed() && !rt.g.ready());
            assert(!rt.g.blockSpawner() && !rt.wallet.active && !rt.wallet.privateShop);
            stockRun();
            assert(read<double>(w+layout.credits)==141950.);
        }
        moneySave<0>(expectedSet,141950.);
        assert(profileWrites==writes+1 && profileValue==141950. && savedProfile().find("hauler")!=string::npos);
        puts("PASS slot 4 unanswered Hello, native offers including hauler, purchase, ownership, F10, credits and profile save.");
        // A late affirmative reply must come from slot zero and match this
        // join. Take the latest ordinary cash, even between frame callbacks.
        Message answer;answer.type=State;answer.epoch=246;answer.nonce=msg.nonce;
        answer.user=177;answer.count=answer.total=1;put(answer.key,"MM.armed");
        Record& row=answer.rows[0];row.user=177;row.money=openingFunds;
        put(row.key,"opening");put(row.name,"Guest");row.seal(1);
        Vec packet{Ptr(&answer),Ptr(&answer)+answer.size(),Ptr(&answer)+answer.size()};
        store(p+8,int(2));rx<0>(n,w,p,&packet);
        assert(rt.g.unconfirmedGuest() && !rt.wallet.privateShop);
        store(p+8,int(0));++answer.nonce;rx<0>(n,w,p,&packet);
        assert(rt.g.unconfirmedGuest() && !rt.wallet.privateShop);
        store(w+layout.credits,140000.);moneySave<0>(expectedSet,140000.);
        auto nativeProfile=savedProfile();
        --answer.nonce;rx<0>(n,w,p,&packet);
        assert(rt.g.armed() && rt.g.ready() && rt.wallet.privateShop && rt.wallet.active);
        assert(read<double>(w+layout.credits)==20400.);
        moneySave<1>(expectedSet,20400.);
        assert(savedProfile()==nativeProfile && read<double>(w+layout.credits)==140000.);
        puts("PASS late slot-zero confirmation, wrong sender, stale join, pre-contract balance and profile restored.");
        role=0;
    }
    {
        // Use the actual receive and pump hooks in both directions. Only the
        // renderer, Steam connection and final game Kick call are substitutes.
        assert(layout.kickPlayer);
        expectedNet=n;expectedWorld=w;kicks=0;kickedSlots.clear();
        reset();networkSession=true;
        auto side=[&](int local){
            role=local;store(w+layout.local,local);
            store(w+layout.netHost,uint8_t(!local));store(n+layout.host,uint8_t(!local));
            store(w+layout.netActive,uint8_t(1));store(p+layout.peerSlot,1-local);
            store(w+layout.steam,Id(42));store(w+layout.steam+8,Id(63));
            nowMs+=100;
        };
        auto receiveOne=[&](Message m){
            nowMs+=100;
            Vec pkt{Ptr(&m),Ptr(&m)+m.size(),Ptr(&m)+m.size()};
            rx<0>(n,w,p,&pkt);
        };
        side(1);
        rt.site=w;rt.playing=rt.initialized=true;
        rt.g.begin(false,63,1001,"Visiting operator",1,{});
        rt.nextPersona=nowMs+300000;
        // Test the current guest with a host one patch behind it.
        auto cash=read<double>(w+layout.credits);
        msg=Message{};pump<0>(n,w);auto hello=msg;
        assert(hello.type==Hello && hello.version==rt.g.version && rt.g.askedHost);
        Runtime other;std::swap(other,rt);side(0);
        rt.site=w;rt.playing=rt.initialized=rt.multiplayerHost=true;
        rt.g.host=rt.g.loaded=true;rt.g.self=42;rt.g.epoch=450;rt.g.book->enabled=true;
        --rt.g.version.patch;
        receiveOne(hello);
        msg=Message{};pump<0>(n,w);auto notice=msg;
        assert(notice.type==VersionNotice && notice.request && !notice.count && !kicks);
        assert(rt.g.peers[1].noticeSent && !rt.g.online[1] && rt.g.todo.empty());
        std::swap(other,rt);side(1);
        auto& io=ImGui::GetIO();
        store(p+layout.peerSlot,2);receiveOne(notice);assert(!rt.g.mismatch());
        store(p+layout.peerSlot,0);receiveOne(notice);receiveOne(notice);
        assert(rt.g.mismatch() && !rt.g.loaded && !rt.g.armed() && !rt.g.ready());
        assert(rt.g.hostVersion==other.g.version && rt.g.version==buildVersion && !rt.g.versionAccepted);
        next(w,"F2");next(w,"");next(w,"");
        io.AddKeyEvent(ImGuiKey_Escape,true);next(w,"");
        io.AddKeyEvent(ImGuiKey_Escape,false);next(w,"");
        assert(mouse && rt.view.versionPopup && !rt.view.rules && !rt.g.versionAccepted);
        assert(!normalShop() && rt.g.blockSpawner() && read<double>(w+layout.credits)==cash);
        auto popup=ImGui::GetTopMostPopupModal();
        assert(popup && !strcmp(popup->Name,ui::View::versionId));
        nowMs+=30000;msg=Message{};pump<0>(n,w);
        assert(!msg.nonce && !kicks && !rt.g.versionAccepted);
        io.AddMousePosEvent(popup->Pos.x+popup->Size.x/2,popup->Pos.y+popup->Size.y-35*rt.view.s);
        next(w,"");next(w,"");
        io.AddMouseButtonEvent(0,true);next(w,"");assert(!rt.g.versionAccepted);
        io.AddMouseButtonEvent(0,false);next(w,"");assert(rt.g.versionAccepted);
        // The game can stay in this same world on its removal screen. Do
        // not call reset() to make a stale Money Matters modal disappear.
        assert(!rt.view.versionPopup && !mouse && !ImGui::GetTopMostPopupModal());
        pump<1>(n,w);auto ack=msg;
        assert(ack.type==VersionOK && ack.request==notice.request && ack.version==hello.version);
        receiveOne(notice);next(w,"F2");next(w,"");
        assert(!mouse && !rt.view.rules && !rt.view.versionPopup && !ImGui::GetTopMostPopupModal());
        assert(rt.g.mismatch() && !rt.g.ready() && !normalShop() && rt.g.blockSpawner());
        nowMs+=900;msg=Message{};pump<0>(n,w);
        assert(msg.type==VersionOK && msg.request==ack.request && msg.nonce==ack.nonce);
        // A delayed host response or disconnect does not require a second
        // Money Matters click. Exercise a separate game button in this context.
        ImVec2 target{};
        auto removedFrame=[&](){
            nowMs+=100;pressedKey="";
            ImGui::NewFrame();
            ImGui::SetNextWindowPos({600,400});
            ImGui::SetNextWindowSize({480,200});
            ImGui::Begin("REMOVED FROM THE GAME",nullptr,ImGuiWindowFlags_NoSavedSettings);
            bool clicked=ImGui::Button("Back to menu",{220,40});
            target=ImGui::GetItemRectMin();target.x+=100;target.y+=20;
            ImGui::End();
            callback(w);ImGui::Render();
            assert(!mouse && !rt.view.versionPopup && !ImGui::GetTopMostPopupModal());
            return clicked;
        };
        for(int i=0;i<12;++i)assert(!removedFrame());
        io.AddMousePosEvent(target.x,target.y);assert(!removedFrame());assert(!removedFrame());
        io.AddMouseButtonEvent(0,true);assert(!removedFrame());
        io.AddMouseButtonEvent(0,false);assert(removedFrame());
        assert(rt.wallet.privateShop && read<double>(w+layout.credits)==cash);
        puts("PASS guest releases mouse on OK, retries ACK and allows Back to menu before world reset.");
        reset();next(w,"");assert(!mouse && !ImGui::GetTopMostPopupModal());
        std::swap(other,rt);side(0);pump<0>(n,w);assert(!kicks);
        auto wrong=ack;wrong.nonce++;receiveOne(wrong);
        wrong=ack;wrong.user=42;receiveOne(wrong);
        wrong=ack;wrong.request++;receiveOne(wrong);
        wrong=ack;wrong.epoch++;receiveOne(wrong);
        wrong=ack;wrong.version=rt.g.version;receiveOne(wrong);
        pump<0>(n,w);assert(!kicks && !rt.g.peers[1].acknowledged);
        receiveOne(ack);assert(!kicks && rt.g.peers[1].acknowledged);
        // Check each protection immediately before the native call.
        store(w+layout.steam+8,Id(95));removeAcknowledged(n,w,1);
        store(w+layout.steam+8,Id(63));store(p+layout.peerClosed,uint8_t(1));removeAcknowledged(n,w,1);
        store(p+layout.peerClosed,uint8_t(0));store(p,Ptr(&vtable));removeAcknowledged(n,w,1);
        store(p,Ptr(&conn));networkSession=false;removeAcknowledged(n,w,1);networkSession=true;
        assert(!kicks);pump<1>(n,w);assert(kicks==1 && kickedSlots==vector<int>{1});
        receiveOne(ack);pump<0>(n,w);assert(kicks==1);
        hello.nonce++;receiveOne(hello);pump<0>(n,w);
        assert(msg.type==VersionNotice && msg.request!=notice.request);
        receiveOne(ack);pump<1>(n,w);assert(kicks==1 && !rt.g.peers[1].acknowledged);
        puts("PASS version mismatch, real modal click, no timeout kick, slot and connection checks, one host kick without ban.");
        assert(rt.view.kickNotices.empty() && layout.peerRecords && layout.playerFrames && layout.occupied);
        // Simulate the native receiver's per-machine history at discovered
        // offsets. Position a vehicle before the walkers and a second one after.
        const auto frameLayout=layout.playerFrames;
        const size_t first=1, guest=first+1, secondGuest=first+2, count=first+layout.playerSlots+1;
        vector<Ptr> actors(count);
        vector<int> owners(count,-1);
        vector<uint8_t> seats(count);
        vector<Vec> histories(count);
        vector<uint8_t> frameBytes(2*count*frameLayout.stride);
        auto bindVector=[&](U field,auto& items){
            auto addr=Ptr(items.data()),end=addr+items.size()*sizeof(items[0]);
            store(w+field,Vec{addr,end,end});
        };
        store(w+frameLayout.firstWalker,Ptr(first));
        bindVector(layout.machines,actors);bindVector(layout.simulators,owners);
        bindVector(layout.occupied,seats);bindVector(frameLayout.histories,histories);
        for(size_t i=0;i<count;++i)actors[i]=Ptr(&actors[i]);
        auto pose=[&](size_t i,U tick,double x,double z=0,double y=10){
            auto start=Ptr(frameBytes.data())+i*frameLayout.stride*2;
            auto row=start+frameLayout.stride;
            histories[i]={start,row+frameLayout.stride,row+frameLayout.stride};
            store(row,tick);
            store(row+frameLayout.position,std::array<double,3>{x,y,z});
        };
        auto silentHost=[&](){
            reset();side(0);kicks=0;kickedSlots.clear();toast.clear();
            store(p,Ptr(&conn));store(p+layout.peerClosed,uint8_t(0));
            store(p+layout.peerRecords,Id(0));
            std::fill(histories.begin(),histories.end(),Vec{});
            std::fill(seats.begin(),seats.end(),0);
            owners[0]=owners[guest]=1;owners[secondGuest]=2;
            rt.site=w;rt.playing=rt.initialized=rt.multiplayerHost=true;
            auto& g=rt.g;
            g.host=g.loaded=true;g.self=42;g.epoch=rt.logEpoch=460;
            g.contractNumber=12345;g.book->enabled=true;g.book->people[42].name="Tim";
            rt.nextObjectives=rt.nextPersona=nowMs+500000;
        };
        auto pollAfter=[&](Id ms){nowMs+=ms;pump<0>(n,w);};
        silentHost();
        // The default Book starts enabled, including during a vanilla load.
        rt.g.loaded=false;pollAfter(0);pollAfter(60000);
        rt.g.loaded=true;rt.g.ordinary=true;pollAfter(0);pollAfter(60000);
        rt.g.ordinary=false;rt.g.book->enabled=false;pollAfter(0);pollAfter(60000);
        rt.g.book->enabled=true;rt.multiplayerHost=false;pollAfter(0);pollAfter(60000);
        rt.multiplayerHost=true;store(p+layout.peerRecords,Id(789));pollAfter(0);pollAfter(60000);
        assert(!kicks && !rt.waitingForMod[1].id);
        store(p+layout.peerRecords,Id(0));msg=Message{};pollAfter(0);pollAfter(3600000);
        assert(!kicks && !msg.nonce && rt.g.todo.empty() && rt.waitingForMod[1].id==63);
        // A walker slot exists but no native simulation has arrived. Other
        // players, loose machines and time alone must never expire this join.
        pose(secondGuest,10,0);pose(0,10,0);pollAfter(100);
        pose(secondGuest,100,50);pose(0,100,50);pollAfter(86400000);
        assert(!kicks && !rt.waitingForMod[1].origin.valid && rt.view.kickNotices.empty() && toast.empty());
        pose(guest,100,-40,30);pollAfter(100);
        pose(guest,101,-40,30,120);pollAfter(86400000);
        pose(guest,102,-30.001,30);pollAfter(100);
        pose(guest,102,20,30);pollAfter(100);
        pose(guest,103,-40,30);pollAfter(100);
        assert(!kicks && rt.waitingForMod[1].origin.valid);
        pose(guest,104,-34,38);pollAfter(100);pollAfter(60000);
        assert(kicks==1 && kickedSlots==vector<int>{1} && rt.g.todo.empty() && !msg.nonce);
        assert(rt.view.kickNotices.size()==1 && rt.view.kickNotices.front().text.find("Guest in slot 1 was kicked")==0);
        puts("PASS unlimited terrain load and idle, unrelated actors, vertical drop, 9.999 m, duplicate tick, return to origin, exact 6-8-10 m.");
        silentHost();pollAfter(0);pollAfter(86400000);
        hello.version=buildVersion;receiveOne(hello);pollAfter(0);
        pose(guest,1,10);pollAfter(100);pose(guest,2,100);pollAfter(120000);
        assert(!kicks && !rt.waitingForMod[1].id && rt.g.peers[1].source==p);
        silentHost();pollAfter(0);pose(guest,10,20);pollAfter(100);
        pose(guest,11,30);hello.nonce++;receiveOne(hello);pollAfter(100);
        assert(!kicks && rt.g.peers[1].source==p);
        silentHost();pollAfter(0);pose(guest,2,50);pollAfter(100);
        auto invalid=hello;invalid.user=777;receiveOne(invalid);pollAfter(100);
        assert(!kicks && !rt.g.peers[1].source);
        pose(guest,5,60);pollAfter(100);assert(kicks==1);
        silentHost();pollAfter(0);pose(guest,2,10);pollAfter(100);
        store(w+layout.steam+8,Id(64));pollAfter(1000);
        pose(guest,3,100);pollAfter(100);
        assert(!kicks && rt.waitingForMod[1].origin.x==100);
        Ptr otherConn=Ptr(vtable);store(p,Ptr(&otherConn));pollAfter(100);
        pose(guest,4,-100);pollAfter(100);
        assert(!kicks && rt.waitingForMod[1].origin.x==-100);
        store(p+layout.peerClosed,uint8_t(1));pollAfter(30000);
        store(p+layout.peerClosed,uint8_t(0));pollAfter(1000);
        rt.g.book->enabled=false;pollAfter(30000);rt.g.book->enabled=true;pollAfter(0);
        pose(guest,10,1);pollAfter(100);
        networkSession=false;pose(guest,11,11);pollAfter(100);assert(!kicks);networkSession=true;
        store(w+layout.steam+8,Id(63));removeMissingMod(n,w,1);assert(!kicks);
        silentHost();pollAfter(0);pose(guest,20,0);pollAfter(100);
        store(p+layout.peerRecords,Id(7));pose(guest,21,80);pollAfter(100);
        store(p+layout.peerRecords,Id(0));pollAfter(100);
        pose(guest,22,100);pollAfter(100);assert(!kicks);
        pose(guest,23,NAN);pollAfter(100);assert(!rt.waitingForMod[1].origin.valid);
        pose(guest,24,-200);pollAfter(100);
        owners[guest]=2;pose(guest,25,-100);pollAfter(100);assert(!kicks);
        owners[guest]=1;pose(guest,26,100);pollAfter(100);
        seats[0]=1;pose(0,27,-10);pollAfter(100);
        pose(0,28,-10,9);pollAfter(100);assert(!kicks);
        pose(0,29,-10,10);pollAfter(100);assert(kicks==1);
        silentHost();layout.playerFrames={};pollAfter(0);
        pose(guest,1,0);pollAfter(100);pose(guest,2,100);pollAfter(86400000);
        layout.playerFrames=frameLayout;auto pending=layout.peerRecords;layout.peerRecords=0;
        pollAfter(100);pose(guest,3,200);pollAfter(86400000);
        assert(!kicks && !rt.waitingForMod[1].id && toast.empty());
        layout.peerRecords=pending;
        silentHost();
        auto action=layout.kickPlayer;layout.kickPlayer=0;
        pollAfter(0);pose(guest,100,4);pollAfter(100);pose(guest,101,14);pollAfter(100);
        assert(!kicks && toast.find("manually")!=string::npos && rt.view.kickNotices.empty());
        layout.kickPlayer=action;
        puts("PASS late valid Hello, bad identity, slot reuse, transfer restart, invalid pose, seat switch, unavailable fields, manual fallback.");
        silentHost();steamVersion=17;steam.load();
        vector<uint8_t> second(0x500);auto q=Ptr(second.data());
        store(q,Ptr(&otherConn));store(q+layout.peerSlot,2);store(w+layout.steam+16,Id(64));
        Ptr pair[]={p,q};
        store(n+layout.peerList,Ptr(pair));store(n+layout.peerList+8,Ptr(pair+2));
        pollAfter(0);
        pose(guest,101,300);pose(secondGuest,10,120);pollAfter(100);
        pose(guest,102,309);pose(secondGuest,11,128);pollAfter(100);assert(!kicks);
        pose(guest,103,310);pose(secondGuest,12,130);pollAfter(100);pollAfter(100);
        assert((kickedSlots==vector<int>{1,2}) && rt.view.kickNotices.size()==1);
        auto& banner=rt.view.kickNotices.front();
        assert(banner.text=="Jordan and Casey were kicked because the Money Matters mod was not detected.");
        rt.refreshed=nowMs;next(w,"");assert(!mouse && banner.until==nowMs+5000);
        nowMs+=4899;rt.refreshed=nowMs;next(w,"");assert(!mouse && rt.view.kickNotices.size()==1);
        nowMs-=99;next(w,"");assert(!mouse && rt.view.kickNotices.empty());
        store(n+layout.peerList,Ptr(peers));store(n+layout.peerList+8,Ptr(peers+1));
        steamVersion=0;steam=Steam{};
        for(auto field:{layout.machines,layout.simulators,layout.occupied,frameLayout.histories})store(w+field,Vec{});
        store(w+frameLayout.firstWalker,Ptr(0));
        puts("PASS simultaneous missing guests kicked once each, both names on one host HUD notice, no mouse capture, hidden at 5000 ms.");
    }
    {
        reset();rt.playing=rt.initialized=true;rt.site=w;
        auto& g=rt.g;g.host=g.loaded=true;g.self=42;g.book->enabled=true;
        g.attachmentSupported=attachmentActions;
        auto check=[&](Ptr world,bool blockLocal,bool blockRequest){
            Ptr capture[]={0,world};
            auto a=menuOpens[0],b=menuOpens[1],c=selectionCalls,d=switchRequests;
            openAttachments<0>(Ptr(capture),1);openAttachments<1>(Ptr(capture),2);
            auto result=chooseAttachment(world,123);
            requestAttachment(world,1,2,123);
            assert(menuOpens[0]==a+!blockLocal && menuOpens[1]==b+!blockLocal);
            assert(selectionCalls==c+!blockLocal && switchRequests==d+!blockRequest);
            assert(blockLocal ? result==nullptr : result && !strcmp(result,"native"));
        };
        check(w,false,false);
        g.book->attached=true;check(w,true,true);
        check(w+16,false,false);
        rt.wallet.ending=true;check(w,false,false);rt.wallet.ending=false;
        g.ordinary=true;check(w,false,false);g.ordinary=false;
        g.book->enabled=false;check(w,false,false);g.book->enabled=true;
        attachmentActions=false;check(w,false,false);attachmentActions=true;
        g.host=false;g.local=1;g.advertisedMode=-1;check(w,false,false);
        g.advertisedMode=1;check(w,true,false);
        g.book->attached=false;check(w,false,false);
        puts("PASS both wheel inputs, pending selection, host request, guest, ordinary, unconfirmed, exit and other world.");
    }
    std::ifstream log(auditFile);
    string lines((std::istreambuf_iterator<char>(log)),{});
    for(auto term:{"PURCHASE revision=","SYNC_TX","SYNC_ACK","SYSTEM_TX","SYSTEM_ACK","F10 ACK","LOCAL_BALANCE_RESTORED","PRICE revision=","RESCUE_START","unlock_utc_seconds=","cause=flooded","cause=stuck","grounded=2/6","cause=tipped","RESCUE_WATCH","RECOVERY_PROMPT","result=replaced","result=confirmed","result=canceled","RESCUE_CHARGE","RECOVERY_SETTLED","RESCUE_CLEARED","PLAYER_NAME"})assert(lines.find(term)!=string::npos);
    assert(lines.find("LOCAL_PROFILE_PRESERVED save=exit")!=string::npos);
    assert(lines.find("MISSING_MOD slot=2 steam=64 kick=sent name=Casey")!=string::npos);
    assert(lines.find("LOCAL_PROFILE_PRESERVED save=autosave")!=string::npos);
    assert(lines.find("NATIVE_SHOP offers=loader,pipe,hauler")!=string::npos);
    printf("Audit log includes prices, purchases, sync receipts, native shop entries and profile protection.\n");
    static bool emitted=false;
    if(!emitted){
        emitted=true;
        std::cout<<"Begin simulated event log\n"<<lines<<"End simulated event log\n";
    }
    running=false;reset();
    if(!chain){
        for(auto pos:{layout.rental.grid.at,layout.rental.fill.at,layout.rental.caption.at,layout.rental.ticket.at,layout.rental.rail.at,layout.rental.footer.at,
                     layout.rental.catalogRows[0].at,layout.rental.catalogRows[1].at,layout.rental.candidates[0].at,
                     layout.rental.candidates[1].at,layout.rental.candidates[2].at,layout.rental.candidates[3].at}){
            auto orig=bytes[pos];bytes[pos]=0x90;
            Layout partial;assert(partial.resolve(image) && !partial.rental && partial.board.at==layout.board.at);
            bytes[pos]=orig;
        }
        puts("PASS missing Rental UI or personal inventory signatures leave the original board available.");
        for(auto pos:{layout.rental.toolArea.at,layout.rental.toolSurfaces[0].at,layout.rental.toolSurfaces[0].to}){
            assert(pos);auto orig=bytes[pos];bytes[pos]=0x90;
            Layout part;assert(part.resolve(image) && part.rental && part.rental.paint.at==layout.rental.paint.at);
            assert(!part.rental.toolSurfaces[0].to && !part.rental.toolSurfaces[1].to);
            if(pos!=layout.rental.toolSurfaces[0].at)assert(!part.rental.toolArea.to);
            bytes[pos]=orig;
        }
        puts("PASS changed bucket and material signatures retain native paint and the rest of the station.");
        auto form=image.function(layout.rental.deliverySettings.to);
        for(auto pos:{layout.rental.deliverySettings.at,image.stringRef(form,"##option"),
                      image.find(form,"8b46408943700fb74644c643780166894374")}){
            assert(pos);auto orig=bytes[pos];bytes[pos]=0x90;
            Layout partial;assert(partial.resolve(image) && partial.rental && !partial.rental.deliverySettings.to);
            assert(partial.rental.tools() && partial.board.at==layout.board.at);
            bytes[pos]=orig;
        }
        puts("PASS changed popup call, option ID or order layout leaves personal station and existing rentals intact.");
        for(auto target:{layout.rental.equip,layout.rental.compatible,layout.rental.requestTilt}){
            auto caller=image.referencing(target==layout.rental.requestTilt?"order: %s asked of the host at tick %d":"equip: %s %s %s asked of the host at tick %d");
            if(target==layout.rental.compatible)caller=image.function(image.target(image.find(caller,"4489c6448b81........4889cb4889d7|e8........4c8d15")));
            U pos=0;
            for(U at=caller.begin;at+5<=caller.end;at++)if(image.u8(at)==0xe8 && image.target(at)==target){pos=at;break;}
            assert(pos);
            auto orig=bytes[pos];bytes[pos]=0x90;
            Layout partial;assert(partial.resolve(image) && partial.rental && !partial.rental.tilt());
            assert(partial.rental.tools()==(target==layout.rental.requestTilt));
            bytes[pos]=orig;
        }
        puts("PASS missing tool signatures preserve other rentals and the native board.");
        auto& wheel=layout.attachments;
        for(auto pos:{wheel.open[0].at,wheel.open[1].at,wheel.choose.at,wheel.request.at}){
            auto orig=bytes[pos];bytes[pos]=0x90;
            Layout partial;assert(partial.resolve(image) && !partial.attachments && partial.kickPlayer);
            bytes[pos]=orig;
        }
        puts("PASS missing attachment signatures disable only the attachment rule.");
    }
    {
        auto overview=layout.jobOverview.at;
        assert(overview && layout.jobOverview.verified(image));
        bytes[overview]=0x90;
        Layout noHud;assert(noHud.resolve(image) && !noHud.jobOverview.at && noHud.jobHint.at && noHud.jobAmount.at && noHud.rental);
        bytes[overview]=0xe8;
        auto pos=layout.jobAmount.at;
        assert(pos && layout.jobAmount.verified(image));
        auto old=bytes[pos];bytes[pos]=0x90;
        Layout partial;assert(partial.resolve(image) && !partial.jobAmount.at && partial.jobIncome==layout.jobIncome);
        bytes[pos]=old;
        assert(!partial.jobHint.at && !partial.jobHintHeight);
        for(auto at:{layout.jobHint.at,layout.jobHint.at+10}){
            auto orig=bytes[at];bytes[at]=0x90;
            assert(partial.resolve(image) && !partial.jobHint.at && !partial.jobHintHeight &&
                   partial.jobAmount.at==layout.jobAmount.at && partial.jobIncome==layout.jobIncome);
            bytes[at]=orig;
        }
        puts("PASS lost Jobs hint, height or formatter preserves the original UI and ledger detection.");
    }
    {
        auto poll=image.function(layout.pump[0].to);
        auto read=image.find(poll,"488b93|........4885d274..488b0b4c8d05");
        auto clear=image.find(poll,"e8........48c783|........00000000c683........00");
        assert(read && clear && layout.peerRecords);
        auto shifted=layout.peerRecords+16;
        store(Ptr(bytes.data()+read),shifted);
        Layout partial;assert(partial.resolve(image) && !partial.peerRecords && partial.kickPlayer);
        store(Ptr(bytes.data()+clear),shifted);
        assert(partial.resolve(image) && partial.peerRecords==shifted);
        for(auto pos:{read,clear})store(Ptr(bytes.data()+pos),layout.peerRecords);
    }
    {
        auto handler=image.function(layout.rx[0].to);
        auto field=image.find(handler,"486bc218490385|........40c0ed034c8b4008488b084989c1");
        auto body=image.find(handler,"488d8c24........41b8........488d9424........4c894c24..898424........488dbc24");
        assert(field && body && layout.playerFrames);
        for(auto pos:{field,body}){
            bytes[pos]^=8;
            Layout partial;assert(partial.resolve(image) && !partial.playerFrames && partial.peerRecords && partial.kickPlayer);
            bytes[pos]^=8;
        }
        puts("PASS unknown character history or pose leaves missing-mod enforcement inactive.");
    }
    {
        // A changed branch into the separate ban path must disable automatic removal.
        auto pos=image.find(image.function(layout.kickPlayer),"4584c90f84|........4d8b84c3........4d85c00f84");
        assert(pos);bytes[pos]^=1;
        Layout partial;assert(partial.resolve(image) && !partial.kickPlayer);
        bytes[pos]^=1;
    }
    for(auto pos:{layout.spawnCalls[0].at,layout.spawnCalls[1].at,layout.spawnCalls[2].at,layout.buy.at,layout.classify[0].at,layout.classify[1].at,layout.board.at,layout.offers.at,layout.check.at,layout.list[0].at,layout.rx[0].at,layout.lookup[3].at,layout.lookup[4].at}){
        auto orig=bytes[pos];bytes[pos]=0x90;Layout l;assert(!l.resolve(image));bytes[pos]=orig;
    }
    {
        auto pos=layout.respawnDialog.at;auto orig=bytes[pos];bytes[pos]=0x90;
        Layout withoutPrompt;assert(withoutPrompt.resolve(image) && !withoutPrompt.respawnDialog.at);
        bytes[pos]=orig;
    }
    if(chain){
        // A rejected chain on the final view preserves native projection.
        registeredView++;hooks=0;seen.clear();callback=nullptr;
        bind();assert(running && rentalNative && !tagView::installed && layout.project && layout.camera);
        puts("PASS refused final-view chain keeps native projection and ordinary rental integration.");
        // Wrong owner entry at an existing loader site must never activate the mod.
        registeredTarget++;hooks=0;seen.clear();callback=nullptr;toast.clear();
        bind();assert(!running && hooks<22);
        next(w,"F2");assert(!mouse && !rt.view.admin && toast.find("could not start")!=string::npos);
        store(Ptr(bytes.data()+sharedSite+1),int32_t(clean.buy.to-sharedSite-5));
        Layout wrong;assert(!wrong.resolve(image));
    }
    std::cout<<filename<<(chain?" shared":" direct")<<" PASS: stock price retention, size pricing for mod vehicles, F2/Escape/Close mouse release, spawner close, guest acknowledgment, F10 block and restore, guest sync, map reload, F2 host open/close, delayed catalog and save, old shortcut inactive, read-only guest F2 rules, objective counts, 65 loader sites, pack image fallback, stale SHOP rows and classification, 34 stock entries, late mod, mod purchase, vehicle purchase, board price restoration, account isolation, render, guest request, replicated receipts, server spawn check, earnings, delivery, save replay and changed-code refusal.\n";
}
}
int main(int argc,char**argv){
    ImGui::CreateContext();auto &io=ImGui::GetIO();io.Fonts->Build();io.DisplaySize={1920,1080};io.IniFilename=nullptr;
    if(argc>2 && std::string(argv[1])=="--check"){
        bool ok=true;
        for(int i=2;i<argc;i++)if(!money::checkBuild(argv[i]))ok=false;
        ImGui::DestroyContext();return ok?0:1;
    }
    money::temp=std::filesystem::temp_directory_path()/("bridge"+std::to_string(std::random_device{}()));
    assert(std::filesystem::create_directories(money::temp));money::auditFile=money::temp/"DirtTownMoneyMatters.log";
    std::filesystem::create_directories(money::temp/"mod"/"ui"/"machines");
    std::ofstream(money::temp/"mod"/"ui"/"machines"/"cz_580_paver.png")<<"fixture";
    for(int i=1;i<argc;i++){money::run(argv[i],false);money::run(argv[i],true);}
    std::filesystem::remove_all(money::temp);
    ImGui::DestroyContext();
}
