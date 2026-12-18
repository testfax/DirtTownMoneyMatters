// Included by economy.hpp inside money. The loader owns mod_configs and the
// user's INI. The local values are read once and copied into each host session.
constexpr uint32_t rentalHz=60;
constexpr uint32_t defaultRentalSeconds=3*3600;
constexpr uint32_t maxRentalSeconds=INT32_MAX/rentalHz; // unambiguous tick wrap
inline bool whole(std::string_view text,uint64_t limit,uint64_t& n){
    if(text.empty())return false;
    n=0;
    for(char c:text){
        if(c<'0'||c>'9')return false;
        auto d=uint64_t(c-'0');
        if(d>limit || n>(limit-d)/10)return false;
        n=n*10+d;
    }
    return true;
}
inline bool hoursToSeconds(std::string_view text,uint32_t maxSeconds,uint32_t& seconds){
    auto dot=text.find('.');
    uint64_t hours=0,fraction=0,scale=1;
    if(!whole(text.substr(0,dot),maxSeconds/3600,hours))return false;
    if(dot!=text.npos){
        auto digits=text.substr(dot+1);
        if(digits.size()>6 || !whole(digits,999999,fraction))return false;
        for(size_t i=0;i<digits.size();++i)scale*=10;
    }
    uint64_t v=hours*3600+(fraction*3600+scale/2)/scale;
    if(v>maxSeconds || (!v && fraction))return false;
    seconds=uint32_t(v);return true;
}
inline string timeLabel(uint32_t seconds,const string& qualifier={}){
    if(seconds%3600==0)return std::to_string(seconds/3600)+qualifier+(seconds==3600?" hour":" hours");
    if(seconds%60==0)return std::to_string(seconds/60)+qualifier+(seconds==60?" minute":" minutes");
    return std::to_string(seconds)+qualifier+(seconds==1?" second":" seconds");
}
struct Settings {
    uint32_t rentalSeconds=defaultRentalSeconds,lockSeconds=ruleLockSeconds;
    Cash startMax=openingFunds,priceMax=maxPrice;
    bool operator==(const Settings&)const=default;
    string lockText()const{
        return lockSeconds?"Locked for "+timeLabel(lockSeconds," real-world")+".":"You can turn this off at any time.";
    }
    bool set(std::string_view key,std::string_view value){
        auto first=value.find_first_not_of(" \t\r\n");
        if(first==value.npos)return false;
        value=value.substr(first,value.find_last_not_of(" \t\r\n")-first+1);
        if(key=="max_allowed_pricing"){
            uint64_t dollars;
            if(!whole(value,sourcePriceLimit/100,dollars) || !dollars)return false;
            priceMax=Cash(dollars*100);return true;
        }
        if(key=="starting_money_max"){
            uint64_t dollars;
            if(!whole(value,ceiling/100,dollars))return false;
            startMax=Cash(dollars*100);return true;
        }
        if(key=="restriction_hours")return hoursToSeconds(value,UINT32_MAX,lockSeconds);
        uint32_t period;
        if(key!="rental_period" || !hoursToSeconds(value,maxRentalSeconds,period) || !period)return false;
        rentalSeconds=period;return true;
    }
    // Piggyback the host's policy on validated state replies, without
    // changing the handshake or length of a network packet.
    string wire()const{
        // Both limits are whole dollars. Even the maximum policy and a
        // full clock plus MM.attached fit together in the 64-byte field.
        return std::to_string(rentalSeconds)+","+std::to_string(startMax/100)+","+
               std::to_string(lockSeconds)+","+std::to_string(priceMax/100);
    }
    bool decode(std::string_view s){
        auto a=s.find(','),b=a==s.npos?s.npos:s.find(',',a+1);
        auto c=b==s.npos?s.npos:s.find(',',b+1);
        uint64_t period,cap,lock,price;
        if(c==s.npos || !whole(s.substr(0,a),maxRentalSeconds,period) || !period ||
           !whole(s.substr(a+1,b-a-1),ceiling/100,cap) || !whole(s.substr(b+1,c-b-1),UINT32_MAX,lock) ||
           !whole(s.substr(c+1),sourcePriceLimit/100,price) || !price)return false;
        rentalSeconds=uint32_t(period);startMax=Cash(cap*100);lockSeconds=uint32_t(lock);
        priceMax=Cash(price*100);return true;
    }
};
inline Settings localSettings;
// This display preference belongs to the local installation. Keep it out of
// the host policy packet, contract journal and rental pricing.
inline constexpr double defaultTagDistance=25.;
inline double rentalTagDistance=defaultTagDistance;
inline bool setTagDistance(std::string_view text){
    auto first=text.find_first_not_of(" \t\r\n");
    if(first==text.npos)return false;
    text=text.substr(first,text.find_last_not_of(" \t\r\n")-first+1);
    auto end=text.data()+text.size();
    double meters=0;
    auto result=std::from_chars(text.data(),end,meters,std::chars_format::fixed);
    if(result.ec!=std::errc{} || result.ptr!=end || !(meters>0) ||
       !std::isfinite(meters*meters) || meters*meters==0)return false;
    rentalTagDistance=meters;
    return true;
}
// Journal time terms are fixed when a rule is enabled or a rental bought.
// Blank historical hires were three hours. Untagged rules had no lock.
inline int64_t termSeconds(std::string_view tag,bool hire){
    if(tag.empty())return hire?defaultRentalSeconds:0;
    if(!hire && tag==ruleLockTag)return ruleLockSeconds;
    uint64_t value;
    if(!tag.starts_with("s") || !whole(tag.substr(1),hire?maxRentalSeconds:UINT32_MAX,value) || (hire && !value))return -1;
    return int64_t(value);
}
