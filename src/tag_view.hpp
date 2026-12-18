// Included in namespace money. This is a local display feature only. No
// render pointers survive the callback. Gameplay and the network use the
// player's world position, never the tracked location of their head.
namespace tagView {
struct Eye {
    double x,y,z,pad;
    float yaw,pitch,fov;
    bool valid()const{
        return std::abs(x)<1.e9 && std::abs(y)<1.e9 && std::abs(z)<1.e9 &&
               std::abs(yaw)<8 && std::abs(pitch)<8 && fov>.1f && fov<180;
    }
};
static_assert(offsetof(Eye,yaw)==32 && offsetof(Eye,fov)==40);
struct View {
    Eye eye{};
    float m[16]{};
    bool valid()const{
        if(!eye.valid())return false;
        for(float v:m)if(!std::isfinite(v))return false;
        // The world view uses a camera-relative, column-major perspective
        // matrix with unit forward axis. Exclude flat UI and invalid views.
        auto dot=[&](int i,int j){
            return double(m[i])*m[j]+double(m[i+4])*m[j+4]+double(m[i+8])*m[j+8];
        };
        double x=dot(0,0),y=dot(1,1);
        return x>1.e-8 && y>1.e-8 && x<1.e8 && y<1.e8 && std::abs(dot(3,3)-1)<.01 &&
               std::abs(dot(0,1))<.02*std::sqrt(x*y) && std::abs(dot(0,3))<.02*std::sqrt(x) &&
               std::abs(dot(1,3))<.02*std::sqrt(y) && !m[12] && !m[13] && m[14]>0 && !m[15];
    }
    bool matches(const Eye& base)const{
        // The same active-view limits as the Tobii route overlay. Wrap
        // around +/- pi rather than rejecting a turn through north.
        auto delta=[](float a,float b){return std::abs(std::remainder(a-b,6.28318530718f));};
        double x=eye.x-base.x,y=eye.y-base.y,z=eye.z-base.z;
        return x*x+y*y+z*z<=16. && delta(eye.yaw,base.yaw)<=2.7f &&
               delta(eye.pitch,base.pitch)<=1.55f;
    }
    bool pixel(double x,double y,double z,ImVec2 size,ImVec2& out)const{
        // Subtract in doubles. Rotation, roll, aspect and displayed zoom
        // are already in this matrix. The culling camera can be wider.
        x-=eye.x;y-=eye.y;z-=eye.z;
        auto clip=[&](int row){return m[row]*x+m[row+4]*y+m[row+8]*z+m[row+12];};
        double w=clip(3);
        if(!(w>0) || !std::isfinite(w))return false;
        double u=clip(0)/w,v=clip(1)/w;
        if(!(std::abs(u)<=1 && std::abs(v)<=1))return false;
        out={float((1+u)*.5*size.x),float((1-v)*.5*size.y)};
        return out.x>=0 && out.x<size.x && out.y>=0 && out.y<size.y;
    }
};
using Clock=std::chrono::steady_clock;
struct Sample {
    View view;
    Clock::time_point at{};
    uint64_t generation=0;
};
// The renderer may be on a different thread. Never hold a lock while
// forwarding a render call, reading game memory, projecting or drawing.
// An odd generation admits samples. Leaving the session invalidates all
// prior views, including a late callback from a previous map.
struct History {
    std::atomic<uint64_t> generation{0};
    std::atomic_flag busy=ATOMIC_FLAG_INIT;
    std::array<Sample,64> recent{};
    size_t next=0;
    void enable(bool active){
        if(bool(generation.load()&1)!=active)++generation;
    }
    void publish(const View& v,uint64_t token,Clock::time_point now){
        if(!(token&1) || !v.valid() || busy.test_and_set(std::memory_order_acquire))return;
        recent[next++%recent.size()]={v,now,token};
        busy.clear(std::memory_order_release);
    }
    bool select(const Eye& base,View& out,Clock::time_point now){
        auto token=generation.load();
        if(!(token&1) || !base.valid() || busy.test_and_set(std::memory_order_acquire))return false;
        const Sample* best=nullptr;
        for(size_t i=0;i<recent.size();++i){
            auto& p=recent[(next-1-i)%recent.size()];
            if(p.generation!=token || p.at>now || now-p.at>std::chrono::milliseconds(100) ||
               (best && p.at<=best->at) || !p.view.matches(base))continue;
            best=&p;
        }
        if(best)out=best->view;
        busy.clear(std::memory_order_release);
        return best && token==generation.load();
    }
};
static History history;
using Builder=Ptr(*)(Ptr,Ptr,Ptr,Ptr,float);
static Builder previous=nullptr;
static bool installed=false;
static Ptr observe(Ptr renderer,Ptr uniforms,Ptr camera,Ptr matrix,float time){
    auto token=history.generation.load();
    if((token&1) && camera && matrix){
        View v;
        if(copy(&v.eye,(const void*)camera,sizeof v.eye) && copy(v.m,(const void*)matrix,sizeof v.m))
            history.publish(v,token,Clock::now());
    }
    return previous(renderer,uniforms,camera,matrix,time);
}
static bool current(Ptr world,View& out){
    if(!installed || !layout.camera || !(history.generation.load()&1))return false;
    Eye base;
    return copy(&base,(const void*)(world+layout.camera),sizeof base) &&
           history.select(base,out,Clock::now());
}
}
