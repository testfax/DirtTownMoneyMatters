// The board invokes Delivery Settings synchronously with two groups of
// captured references. Only the option state and order output are writable.
// All game-side strings that can change are constructed and freed by Dirt Town.
namespace rentalDelivery {
using V=ImVec2;
using Data=ui::View::Delivery;
struct Palette {ImU32 ink,quiet,accent,paper,mark;};
struct Label {const char *id,*name;};
struct Sheet {
    V *a,*b;
    Palette* colors;
    float *em,*heading;
    Label* machine;
    float *caption,*stroke;
};
struct Divider {float *em,*width; Palette* colors;};
struct Metrics {
    float *text,*em;
    Divider* divider;
    Palette* colors;
    float *caption,*stroke;
};
struct Row {
    const char *id,*title;
    Vec labels;
    int selected;
};
struct Selection {Str tool;uint8_t tilt,thumb,tailgate;};
struct Availability {int index;uint8_t pad[13],respawn,allInUse;};
struct Output {
    uint8_t reserved[48];
    StationCommand order;
    uint8_t submitted;
};
struct Options {
    Metrics* metrics;
    Vec* rows;
    Selection* selected;
    Vec* keys;
    const char** fieldMessage;
    Divider* divider;
    void* fieldCost;
    Availability* state;
    float* em;
    bool* blocked;
    Palette* colors;
    Output* output;
    StationCommand* request;
};
using Popup=void(*)(Sheet*,const char*,Options*);
static_assert(sizeof(Palette)==20 && sizeof(Sheet)==64 && sizeof(Metrics)==48);
static_assert(sizeof(Row)==48 && offsetof(Row,selected)==40 && offsetof(Selection,tilt)==32 && offsetof(Selection,tailgate)==34);
static_assert(offsetof(Availability,respawn)==17 && offsetof(Availability,allInUse)==18);
static_assert(offsetof(Output,order)==48 && offsetof(Output,submitted)==120);
static_assert(offsetof(Options,selected)==16 && offsetof(Options,output)==88 && sizeof(Options)==104);

template<class T>static Vec range(T* p,size_t n){
    Ptr first=Ptr(p),end=first+n*sizeof(T);
    return {first,end,end};
}
static const char* local(const char* label){
    auto result=translated(label);
    return result && *result?result:label;
}
static bool draw(Data& data,V a,V b){
    auto& r=layout.rental;
    if(!r.deliverySettings.to || !r.palette || !r.lineHeight || !r.ticketFraction)return false;
    // Extend the first gradient through the folded edge, as on the personal ticket.
    b.x=a.x+(b.x-a.x)/r.ticketFraction;
    float em=ImGui::GetFontSize();
    auto height=code<float(*)(int)>(r.lineHeight);
    float heading=height(1),caption=height(5),text=height(3);
    float stroke=std::max(1.f,.08f*em),thin=std::max(1.f,.10f*em);
    Palette colors{};
    code<Palette*(*)(Palette*,int)>(r.palette)(&colors,0);
    Label machine{data.machine.key.c_str(),data.machine.title.c_str()};
    Sheet sheet{&a,&b,&colors,&em,&heading,&machine,&caption,&stroke};
    Divider divider{&em,&thin,&colors};
    Metrics metrics{&text,&em,&divider,&colors,&caption,&stroke};

    std::vector<Str> keys;
    std::vector<const char*> labels;
    for(auto item:data.tools){
        keys.push_back({item->key.c_str(),item->key.size(),{}});
        if(item->key=="loader_planing_bucket")labels.push_back(local("Planing bucket"));
        else if(item->key=="loader_rock_bucket")labels.push_back(local("Rock bucket"));
        else labels.push_back(item->title.c_str());
    }
    Row rows[3]{};
    size_t count=0;
    if(!keys.empty())rows[count++]={"tool",local(data.machine.key=="excavator"?"bucket":"tool"),
                                     range(labels.data(),labels.size()),data.selected};
    const char* arms[]={local("Coupler"),local("Tiltrotator")};
    if(data.arm)rows[count++]={"stick",local("dipper arm"),range(arms,2),int(data.tilt)};
    const char* gates[]={local("Tailgate"),local("No tailgate")};
    bool gate=data.machine.key=="hauler" && r.gate() && data.gate>=0;
    if(gate)rows[count++]={"tailgate",local("tailgate"),range(gates,2),int(!data.gate)};
    Vec choices=range(rows,count),ids=range(keys.data(),keys.size());
    Selection selected{};
    selected.tilt=data.tilt;selected.tailgate=gate && data.gate==1;
    selected.tool.data=selected.tool.extra;
    if(data.selected>=0 && size_t(data.selected)<keys.size()){
        auto& key=keys[data.selected];
        code<void(*)(Str*,const char*,size_t)>(menu::binding.stringInit)(&selected.tool,key.data,key.len);
    }
    // This is a new delivery with no field recovery fee. The popup's
    // confirmation copies an empty request into private scratch space, never
    // the player's station menu. Only the host can dispatch the rental.
    const char* noFee=nullptr;
    bool blocked=!data.enabled;
    Availability available{};
    available.index=-1; // A ready copy is neither on site nor in use.
    Output output{};
    StationCommand request{{"",0,{}},{"",0,{}},{}};
    Options options{&metrics,&choices,&selected,&ids,&noFee,&divider,nullptr,
                    &available,&em,&blocked,&colors,&output,&request};
    code<Popup>(r.deliverySettings.to)(&sheet,local("DELIVERY SETTINGS"),&options);
    auto chosen=keyOf(Ptr(&selected.tool));
    auto destroy=code<void(*)(Str*)>(layout.destroy);
    destroy(&selected.tool);
    if(output.submitted){
        destroy(&output.order.part);
        destroy(&output.order.model);
    }
    data.selected=-1;
    for(size_t i=0;i<data.tools.size();++i)if(data.tools[i]->key==chosen)data.selected=int(i);
    data.tilt=data.arm && selected.tilt==1;
    data.gate=gate?int(selected.tailgate==1):-1;
    return output.submitted==1;
}
}
