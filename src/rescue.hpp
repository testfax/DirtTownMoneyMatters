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
    bool flooded=false,spinning=false,engineKnown=true;
    int grounded=-1,wheels=0;
    bool contactsKnown()const{return wheels>0 && grounded>=0 && grounded<=wheels;}
};
struct RescueWatch {
    struct Sample {
        Id observed=0,driver=0,drivenAt=0,leanAt=0,driveAt=0;
        int slot=-1,driveWheels=0,initialContacts=-1,initialWheels=0;
        unsigned gripSamples=0;
        bool upright=false,dry=false,awaitingReport=false,leaning=false,testingDrive=false;
        // A rollover and a flood share the original deadline and driver.
        // Keep unresolved conditions when a sensor temporarily disappears.
        uint32_t incidentSerial=0;
        bool needsDry=false,needsRighting=false;
        void disarm(){upright=dry=false;}
        GroundPoint origin{};
        uint32_t locationSerial=0;
        GroundPoint location{};
        bool stalledMotion(const Condition& state,Id now,bool sameDriver){
            // Wheels can spin against a stockpile with the whole machine
            // supported. Require loss of contact throughout the same three
            // seconds as the lack of progress, including the first sample.
            if(!state.spinning || !state.point.valid || !state.contactsKnown() || state.grounded==state.wheels){
                testingDrive=false;
                return false;
            }
            if(!sameDriver || !testingDrive || state.wheels!=driveWheels || state.point.squaredDistance(origin)>=.35*.35){
                driveWheels=state.wheels;
                testingDrive=true;driveAt=now;origin=state.point;
                return false;
            }
            return now-driveAt>=3000;
        }
        // Stopped throttle and a driver exit do not prove the vehicle moved.
        // Store the host's original position in centimetres on the event so
        // recovery can be verified after a server restart as well.
        bool stillStuck(const Record& r,const Condition& state,bool& known){
            if(strncmp(r.name,"stuck ",6))return false;
            const auto& current=state.point;
            if(locationSerial!=r.serial){
                int x=0,z=0;locationSerial=r.serial;location={};
                initialContacts=-1;initialWheels=0;gripSamples=0;
                if(sscanf(r.name,"stuck %d %d %d %d",&x,&z,&initialContacts,&initialWheels)>=2)
                    location={x*.01,z*.01,true};
            }
            known=location.valid && current.valid;
            if(known && location.squaredDistance(current)>=9.)return false;
            // Movement alone can prove recovery. Missing contact data
            // cannot prove continued stranding or justify an expiry fee.
            if(!state.contactsKnown() || (initialWheels>0 && state.wheels!=initialWheels)){
                gripSamples=0;known=false;return false;
            }
            if(initialContacts>=0)initialContacts=std::min(initialContacts,state.grounded);
            // Also clear older warnings that started with every wheel down.
            // While confirming recovery, don't debit on the first good poll.
            if(state.grounded==state.wheels || (initialContacts>=0 && state.grounded>initialContacts)){
                known=++gripSamples>=2;
                return false;
            }
            gripSamples=0;
            return known;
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
    void observe(Session& g,const string& key,double up,int seat,Id driver,double kg,Condition state={},Id rentalOperator=0){
        auto& b=*g.book;
        if(!g.accepting() || !b.rescues || !g.ready() || g.pendingSetting(RescueRule) || key.empty() || key.size()>=128)return;
        const bool pose=std::isfinite(up) && std::abs(up)<=1.01;
        const bool flooded=state.engineKnown && state.flooded;
        auto& sample=vehicles[key];
        auto open=b.incidents.find(key);
        const bool seated=driver && seat>=0 && seat<slots && g.online[seat]==driver && b.people.count(driver);
        Id gap=g.current-sample.observed;
        if(gap>3000 && open==b.incidents.end())sample=Sample{};
        if(gap>750)sample.leaning=false;
        sample.observed=g.current;
        if(open!=b.incidents.end()){
            sample.disarm();sample.awaitingReport=false;sample.testingDrive=false;sample.leaning=false;
            if(!g.host)return;
            const auto& tip=open->second;
            if(sample.incidentSerial!=tip.serial){
                sample.incidentSerial=tip.serial;
                sample.needsDry=!strcmp(tip.name,"flooded");
                sample.needsRighting=!sample.needsDry && strncmp(tip.name,"stuck ",6);
            }
            const bool expired=g.now()>=tip.when+tip.money;
            if(state.engineKnown)sample.needsDry=flooded;
            if(pose){
                if(up<=sideUp)sample.needsRighting=true;
                else if(up>=recoveredUp || expired)sample.needsRighting=false;
            }
            bool known=true;
            bool stuck=sample.stillStuck(tip,state,known);
            Record r;r.user=tip.user;put(r.key,key);
            // Only a confirmed current fault can incur the fee. A missing
            // reading alone can neither charge the driver nor prove recovery.
            if(flooded || stuck || (pose && up<=sideUp)){
                if(tip.kind!=Overturn || !expired)return;
                r.kind=Penalty;r.money=rescueFee;
            }else{
                if(!known || sample.needsDry || sample.needsRighting)return;
                r.kind=Recovered;
            }
            if(!g.pendingEvent(Recovered,r.user,key) && !g.pendingEvent(Penalty,r.user,key))g.enqueue(r);
            return;
        }
        // Sample only the verified seat. A parked, braking, turning in place
        // or unattended vehicle cannot start the motion test.
        if(!seated || !pose)state.spinning=false;
        const bool stuck=sample.stalledMotion(state,g.current,seated && driver==sample.driver && gap<=750);
        if(!pose || up>sideUp)sample.leaning=false;
        else if(!sample.leaning){sample.leaning=true;sample.leanAt=g.current;}
        const bool tipped=pose && (up<=.00001 || (sample.leaning && g.current-sample.leanAt>=750));
        if(!flooded && !stuck && !tipped){
            if(!sample.leaning && seated && (pose || state.engineKnown)){
                if(driver!=sample.driver || seat!=sample.slot)sample.disarm();
                if(pose)sample.upright=true;
                if(state.engineKnown)sample.dry=true;
                sample.awaitingReport=false;
                sample.driver=driver;sample.slot=seat;sample.drivenAt=g.current;
            }
            return;
        }
        // Require evidence of a healthy state for this driver and this
        // specific fault. Entering an already flooded vehicle is free.
        // Shared rentals can roll or flood after everyone has left. The
        // server can observe those states directly, even after a restart.
        // Wheelspin still requires a verified driver and sustained motion.
        const bool pooled=g.host && rentalOperator && b.people.count(rentalOperator);
        const bool rollover=tipped && (sample.upright || pooled);
        const bool flood=flooded && (sample.dry || pooled);
        if(!(rollover || flood || (stuck && sample.upright)))return;
        if(pooled && !sample.driver)sample.driver=seated?driver:rentalOperator;
        if(!sample.driver)return;
        const bool lastSeat=!pooled && (!seated || sample.awaitingReport || sample.driver!=driver);
        if(lastSeat){
            sample.awaitingReport=true;
            Id age=g.current-sample.drivenAt;
            if(age>2500){sample.disarm();return;}
            if(sample.slot==g.local){
                if(age>1250 || (seated && driver!=sample.driver))return;
            }else{
                auto& report=g.reports[sample.slot];
                if(report.driver!=sample.driver || report.key!=key || g.current-report.at>2500)return;
            }
        }
        driver=sample.driver;
        if(!g.host){
            if(driver==g.self){g.reports[g.local]={key,driver,g.current};sample.disarm();}
            return;
        }
        if(!b.people.count(driver) || !std::isfinite(kg) || kg<=0)return;
        Record r;r.kind=Overturn;r.user=driver;r.money=rescueSeconds(kg);r.when=g.now();
        if(rollover)put(r.name,"tipped");
        else if(flood)put(r.name,"flooded");
        else {
            // Journal the grace period too. A reconnect or restart must not
            // start a fresh 15 seconds or charge it against the normal timer.
            r.when+=15;
            snprintf(r.name,sizeof r.name,"stuck %d %d %d %d",int(std::lround(state.point.x*100)),
                     int(std::lround(state.point.z*100)),state.grounded,state.wheels);
        }
        if(!put(r.key,key) || !clean(r.key))return;
        if(g.pendingEvent(Overturn,driver,key) || g.enqueue(r))sample.disarm();
    }
};
}
