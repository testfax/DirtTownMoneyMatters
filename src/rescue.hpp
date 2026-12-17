#pragma once
#include "session.hpp"
namespace money {
inline int rescueSeconds(double kg){return kg>200000. ? 1800 : 900;}

// A machine can be wedged against its bodywork before the cab reaches
// exactly 90 degrees. Brief contacts below the threshold are filtered.
constexpr double sideUp=.25881905;   // cos(75 degrees)
constexpr double recoveredUp=.50;    // cos(60 degrees)
struct GroundPoint {
    double x=0,z=0;
    bool valid=false;
    double squaredDistance(const GroundPoint& other)const{
        return (x-other.x)*(x-other.x)+(z-other.z)*(z-other.z);
    }
};
struct Condition {
    GroundPoint point{};
    bool flooded=false,driving=false,engineKnown=true;
};
struct RescueWatch {
    struct Sample {
        Id observed=0,driver=0,drivenAt=0,leanAt=0,driveAt=0;
        int slot=-1;
        bool upright=false,awaitingReport=false,leaning=false,testingDrive=false;
        GroundPoint origin{};
        uint32_t locationSerial=0;
        GroundPoint location{};
        bool stalledMotion(const Condition& state,Id now,bool sameDriver){
            if(!sameDriver || !state.driving || !state.point.valid)testingDrive=false;
            if(!state.driving || !state.point.valid)return false;
            if(!testingDrive || state.point.squaredDistance(origin)>=.35*.35){
                testingDrive=true;driveAt=now;origin=state.point;
                return false;
            }
            return now-driveAt>=10000;
        }
        // Stopped throttle and a driver exit do not prove the vehicle moved.
        // Store the host's original position in centimetres on the event so
        // recovery can be verified after a server restart as well.
        bool stillStuck(const Record& r,const GroundPoint& current,bool& known){
            if(strncmp(r.name,"stuck ",6))return false;
            if(locationSerial!=r.serial){
                int x=0,z=0;locationSerial=r.serial;location={};
                if(sscanf(r.name,"stuck %d %d",&x,&z)==2)location={x*.01,z*.01,true};
            }
            known=location.valid && current.valid;
            return known && location.squaredDistance(current)<1.;
        }
    };
    std::map<string,Sample> vehicles;
    Id epoch=0;
    uint32_t revision=0;
    void resetIfNeeded(Session& g){
        if(g.epoch==epoch && revision==g.book->rescueRevision)return;
        vehicles.clear();g.reports={};
        revision=g.book->rescueRevision;epoch=g.epoch;
    }
    void sweep(Session& g){
        for(auto i=vehicles.begin();i!=vehicles.end();){
            if(g.current-i->second.observed>3000 && !g.book->incidents.count(i->first))i=vehicles.erase(i);
            else ++i;
        }
    }
    void observe(Session& g,const string& key,double up,int seat,Id driver,double kg,Condition state={}){
        auto& b=*g.book;
        if(!g.accepting() || !b.rescues || !g.ready() || g.pendingSetting(RescueRule) || key.empty() || key.size()>=128 ||
           !std::isfinite(up) || std::abs(up)>1.01)return;
        auto& sample=vehicles[key];
        auto open=b.incidents.find(key);
        const bool seated=driver && seat>=0 && seat<slots && g.online[seat]==driver && b.people.count(driver);
        Id gap=g.current-sample.observed;
        if(gap>3000)sample=Sample{};
        if(gap>750)sample.leaning=false;
        sample.observed=g.current;
        if(open!=b.incidents.end()){
            sample.upright=false;sample.awaitingReport=false;sample.testingDrive=false;sample.leaning=false;
            if(!g.host)return;
            const auto& tip=open->second;
            bool known=true;
            bool stuck=sample.stillStuck(tip,state.point,known);
            if(!known || (!strcmp(tip.name,"flooded") && !state.engineKnown))return;
            bool disabled=state.flooded || stuck || up<=sideUp;
            Record r;r.user=tip.user;put(r.key,key);
            if(!disabled && (up>=recoveredUp || g.now()>=tip.when+tip.money)){
                r.kind=Recovered;
            }else if(tip.kind==Overturn && disabled && g.now()>=tip.when+tip.money){
                r.kind=Penalty;r.money=rescueFee;
            }else return;
            if(!g.pendingEvent(Recovered,r.user,key) && !g.pendingEvent(Penalty,r.user,key))g.enqueue(r);
            return;
        }
        // Sample only the verified seat. A parked, braking, turning in place
        // or unattended vehicle cannot start the motion test.
        if(!seated)state.driving=false;
        const bool stuck=sample.stalledMotion(state,g.current,seated && driver==sample.driver && gap<=750);
        if(up>sideUp)sample.leaning=false;
        else if(!sample.leaning){sample.leaning=true;sample.leanAt=g.current;}
        const bool tipped=up<=.00001 || (sample.leaning && g.current-sample.leanAt>=750);
        if(!state.flooded && !stuck && !tipped){
            if(up>sideUp){sample.upright=true;sample.awaitingReport=false;}
            if(!sample.leaning && seated){
                sample.driver=driver;sample.slot=seat;sample.drivenAt=g.current;
            }
            return;
        }
        // Do not attribute an already tipped vehicle to someone climbing in.
        if(!sample.upright || !sample.driver)return;
        const bool lastSeat=!seated || sample.awaitingReport || sample.driver!=driver;
        if(lastSeat){
            sample.awaitingReport=true;
            Id age=g.current-sample.drivenAt;
            if(age>2500){sample.upright=false;return;}
            if(sample.slot==g.local){
                if(age>1250 || (seated && driver!=sample.driver))return;
            }else{
                auto& report=g.reports[sample.slot];
                if(report.driver!=sample.driver || report.key!=key || g.current-report.at>2500)return;
            }
        }
        driver=sample.driver;
        if(!g.host){
            if(driver==g.self){g.reports[g.local]={key,driver,g.current};sample.upright=false;}
            return;
        }
        if(!b.people.count(driver) || !std::isfinite(kg) || kg<=0)return;
        Record r;r.kind=Overturn;r.user=driver;r.money=rescueSeconds(kg);r.when=g.now();
        if(tipped)put(r.name,"tipped");
        else if(state.flooded)put(r.name,"flooded");
        else snprintf(r.name,sizeof r.name,"stuck %d %d",int(std::lround(state.point.x*100)),int(std::lround(state.point.z*100)));
        if(!put(r.key,key) || !clean(r.key))return;
        if(g.pendingEvent(Overturn,driver,key) || g.enqueue(r))sample.upright=false;
    }
};
}
