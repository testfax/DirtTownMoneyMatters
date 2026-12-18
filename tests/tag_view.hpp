// Fixtures for the final-view chain and camera-relative projection.
// Use the same orientations, translations and aspect ratios as AutoDump's
// Tobii tests. Expected pixels come from a point placed along the eye axes.
static int viewCount=0;
static Ptr nextView(Ptr renderer,Ptr uniforms,Ptr camera,Ptr matrix,float time){
    assert(renderer==127 && uniforms==88 && camera && matrix && time==1.75f);
    ++viewCount;return 0x12345678;
}
struct Axes {
    double right[3],up[3],forward[3];
};
static tagView::View makeView(tagView::Eye eye,double roll,double aspect,Axes* axes=nullptr){
    double cy=cos(eye.yaw),sy=sin(eye.yaw),cp=cos(eye.pitch),sp=sin(eye.pitch);
    double r[]={cy,0,sy},u[]={-sy*sp,cp,cy*sp},d[]={sy*cp,sp,-cy*cp};
    tagView::View view;view.eye=eye;
    double f=1/tan(75.*3.141592653589793/360);
    for(int i=0;i<3;i++){
        double x=cos(roll)*r[i]+sin(roll)*u[i],y=cos(roll)*u[i]-sin(roll)*r[i];
        view.m[i*4]=float(f*x/aspect);view.m[i*4+1]=float(f*y);
        view.m[i*4+2]=float(-d[i]*.0001);view.m[i*4+3]=float(d[i]);
        if(axes){axes->right[i]=x;axes->up[i]=y;axes->forward[i]=d[i];}
    }
    view.m[14]=.05f;
    return view;
}
static void feedView(tagView::View view){
    auto saved=view;auto n=viewCount;
    auto value=tagView::observe(127,88,Ptr(&view.eye),Ptr(view.m),1.75f);
    assert(value==0x12345678 && viewCount==n+1 && !memcmp(&view,&saved,sizeof view));
}
static void testTagView(){
    using namespace tagView;
    assert(installed && previous==nextView);
    const Eye stock{123,55,11,0,0,0,75};
    vector<uint8_t> data(layout.camera+sizeof(Eye));
    memcpy(data.data()+layout.camera,&stock,sizeof stock);
    Ptr world=Ptr(data.data());
    View v;
    history.enable(false);
    feedView(makeView(stock,0,16./9));
    assert(!current(world,v));
    history.enable(true);assert(!current(world,v));
    struct Case {float yaw,pitch;double roll,shift,aspect;};
    for(auto c:{Case{0,0,0,.02,16./9},Case{.75f,-.25f,.3,.17,16./9},
                Case{-1.4f,.36f,-.37,-.2,21./9},Case{1.75f,-.6f,.42,.15,32./9},
                Case{-.28f,-.3f,0,-.1,4./3},Case{0,0,0,0,16./9}}){
        auto eye=stock;eye.yaw=c.yaw;eye.pitch=c.pitch;
        if(c.roll)eye.fov=95; // widened culling FOV, rendered zoom still 75
        eye.x+=c.shift;eye.y+=.03;eye.z+=.02;
        Axes axes;auto observed=makeView(eye,c.roll,c.aspect,&axes);
        feedView(observed);
        assert(current(world,v) && v.eye.x==eye.x && v.eye.yaw==eye.yaw);
        ImVec2 size(float(c.aspect*1080),1080),out;
        double p[]={eye.x,eye.y,eye.z};
        for(int i=0;i<3;i++)
            p[i]+=10*axes.forward[i]+2*axes.right[i]+1.5*axes.up[i];
        assert(v.pixel(p[0],p[1],p[2],size,out));
        double zoom=540/tan(75.*3.141592653589793/360);
        assert(std::abs(out.x-size.x/2-.2*zoom)<.001 && std::abs(out.y-540+.15*zoom)<.001);
        for(int i=0;i<3;i++)p[i]-=20*axes.forward[i];
        assert(!v.pixel(p[0],p[1],p[2],size,out));
    }
    // More recent exterior/mirror cameras must not displace the active view.
    for(int i=0;i<3;i++){
        auto wrong=stock;
        if(!i)wrong.x+=4.01;
        if(i==1)wrong.yaw=2.71f;
        if(i==2)wrong.pitch=1.56f;
        feedView(makeView(wrong,0,16./9));
        assert(current(world,v) && v.eye.y==55.03);
    }
    auto wrap=stock;wrap.yaw=3.13f;auto opposite=wrap;opposite.yaw=-3.13f;
    assert(makeView(opposite,.2,16./9).matches(wrap));
    auto time=Clock::now();auto token=history.generation.load();
    auto clean=makeView(stock,0,16./9);
    history.publish(clean,token,time);
    assert(history.select(stock,v,time+std::chrono::milliseconds(100)));
    assert(!history.select(stock,v,time+std::chrono::milliseconds(101)));
    history.enable(false);history.enable(true);
    history.publish(clean,token,time);
    assert(!current(world,v));
    for(float bad:{0.f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()}){
        auto corrupt=clean;corrupt.m[11]=bad;
        feedView(corrupt);assert(!current(world,v));
    }
    auto invalid=clean;invalid.eye.fov=180;feedView(invalid);assert(!current(world,v));
    history.enable(false);
    puts("PASS final-view chain, translation, yaw, pitch, roll, native zoom, aspect, recenter, wrapping and invalid/stale/other camera rejection.");
}
