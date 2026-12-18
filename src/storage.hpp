#pragma once
#include "valuation.hpp"
#include <filesystem>
#include <cerrno>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <share.h>
#else
#include <unistd.h>
#include <sys/file.h>
#endif
namespace money {
using Path=std::filesystem::path;
enum class MapOpen { Play, CreateLegacy };
// Only the worker touches the sidecar. One outstanding operation per map.
// Exclusive write access plus a size check prevents stale or concurrent appends.
struct Job {
    Path path,profile;
    size_t headerBytes=0;
    unsigned contractNumber=0;
    Id hostId=0;
    bool skippedPrior=false;
    static string mapLabel(Path p,size_t max){
        p=p.filename();p.replace_extension();
        auto u=p.u8string();string v((const char*)u.data(),u.size());
        for(auto& c:v)if((unsigned char)c<32 || c==127)c='_';
        if(v.size()>max){
            size_t end=max;while(end && (v[end]&0xc0)==0x80)--end;
            v.resize(end);
        }
        return v.empty()?"Map":v;
    }
    static bool syncFile(FILE* f){
        if(fflush(f))return false;
#ifdef _WIN32
        return _commit(_fileno(f))==0;
#else
        return fsync(fileno(f))==0;
#endif
    }
    static bool setLatest(Path target,const Path& current){
        auto u=current.u8string();
        Path tmp=target;tmp+=".tmp";
#ifdef _WIN32
        FILE* fp=_wfsopen(tmp.c_str(),L"wb",_SH_DENYWR);
#else
        FILE* fp=fopen(tmp.c_str(),"wb");
#endif
        if(!fp)return false;
        bool ok=fwrite(u.data(),1,u.size(),fp)==u.size() && syncFile(fp);
        if(fclose(fp) || !ok)return false;
#ifdef _WIN32
        return MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
        return std::rename(tmp.c_str(),target.c_str())==0;
#endif
    }
    // This host's last eligible job supplies an immutable opening snapshot.
    // MapInfo commits the complete prefix. A crash before that marker can
    // resume only if the saved prefix still matches the source exactly.
    bool startMap(FILE* f,Book& b){
        if(!hostId || profile.empty())return true;
        auto link=profile/("DirtTownMoneyMatters-"+std::to_string(hostId)+".last");
        auto current=std::filesystem::absolute(path).lexically_normal();
        if(b.mapHost && b.mapHost!=hostId)return false;
        size_t prefix=b.journal.size(),cursor=0;
        auto add=[&](Record r){
            if(!Book::inherited(r.kind))r.when=std::time(nullptr);
            if(cursor<prefix){
                auto& prior=b.journal[cursor++];
                if(r.kind==Carry)r.when=prior.when;
                r.seal(uint32_t(cursor));
                return !memcmp(&prior,&r,sizeof r);
            }
            r.seal(uint32_t(b.journal.size()+1));
            return b.apply(r) && fwrite(&r,sizeof r,1,f)==1;
        };
        if(!b.mapHost){
            if(fseek(f,0,SEEK_END))return false;
            string source;
            if(b.journal.size()==b.carried.size()+b.priorCount){
                std::ifstream prev(link,std::ios::binary|std::ios::ate);
                if(prev && prev.tellg()>0 && prev.tellg()<=4096){
                    string raw(size_t(prev.tellg()),0);prev.seekg(0);prev.read(raw.data(),raw.size());
                    auto prior=valuation::namePath(raw).lexically_normal();
                    if(prev && prior!=current && prior.is_absolute() && prior.extension()==".DirtTownMoneyMatters"
                       && raw.find(char(0))==string::npos){
                        std::ifstream old(prior,std::ios::binary);
                        if(old){
                            Book saved;Record entry{};
                            while(old.read((char*)&entry,sizeof entry))if(!saved.replay(entry))return false;
                            if(!old.eof())return false;
                            if(saved.mapHost==hostId && saved.eligible()){
                                source=mapLabel(prior,63);
                                // Include late joiners who sat out this job. Actual
                                // accounts override unopened incoming balances.
                                auto balances=saved.carried;
                                for(auto& [id,person]:saved.people)balances[id]=person.cash;
                                for(auto& [id,amount]:balances){
                                    Record funds;funds.kind=Carry;funds.user=id;funds.money=amount;
                                    if(!add(funds))return false;
                                }
                                // Preserve buyer ID, purchase time, price and item ID
                                // in order. Never replay Buy, Reserve or Delivered.
                                for(auto idx:saved.history){
                                    Record receipt=saved.journal[idx];
                                    if(receipt.kind==Buy)receipt.kind=InheritedItem;
                                    else if(receipt.kind==Delivered)receipt.kind=PriorDelivery;
                                    else if(!Book::inherited(receipt.kind))return false;
                                    if(!put(receipt.name,saved.buyerName(saved.journal[idx])) || !add(receipt))return false;
                                }
                            }
                        }else skippedPrior=true;
                    }
                }
            }
            // Old, already-played ledgers without MapInfo have no transfer
            // prefix. Keep them intact and never import into a played map.
            if((!b.carried.empty() || b.priorCount) && cursor<prefix)return false;
            prefix=0;
            Record map;map.kind=MapInfo;map.user=hostId;
            put(map.key,mapLabel(path,127));put(map.name,source);
            if(!add(map) || !syncFile(f))return false;
        }
        return setLatest(link,current);
    }
    std::shared_ptr<Book> loaded;
    Record row{};
    valuation::Inputs specs;
    Cash priceLimit=maxPrice;
    valuation::Quotes automatic;
    size_t expected=SIZE_MAX;
    bool good=false, recovered=false;
    bool resumeOnly=false,ordinary=false;
    std::atomic<bool> done{false};
    // Normal hosts still have to tell guests that the shop is off. Keep
    // that tiny state in memory, without importing the last standalone job.
    bool nativeShop(){
        auto state=std::make_shared<Book>();state->priceLimit=priceLimit;
        Record off;off.kind=SystemMode;off.when=std::time(nullptr);off.seal(1);
        if(!state->apply(off))return false;
        for(const auto& item:specs)
            if(item.modded && item.group==Category::Vehicles)
                automatic.emplace(item.id,valuation::evaluate(item,priceLimit));
        loaded=std::move(state);ordinary=true;
        return true;
    }
    void run(){
        const bool existing=headerBytes || resumeOnly;
#ifdef _WIN32
        FILE* f=_wfsopen(path.c_str(),existing?L"r+b":L"a+b",_SH_DENYWR);
#else
        FILE* f=fopen(path.c_str(),existing?"r+b":"a+b");
        if(f && flock(fileno(f),LOCK_EX|LOCK_NB)!=0){fclose(f);return;}
#endif
        if(!f){
            if(resumeOnly && errno==ENOENT){
                try{good=nativeShop();}catch(...){good=false;}
            }
            return;
        }
        auto process=[&](){
            if(headerBytes){
                uint32_t head[3]{};
                if(contractNumber<10000 || contractNumber>99999 ||
                   path.filename()!="contract_"+std::to_string(contractNumber)+".DirtTownMoneyMatters" ||
                   fread(head,1,sizeof head,f)!=sizeof head || (head[0]!=0x31434d4d && head[0]!=0x32434d4d && head[0]!=0x33434d4d) ||
                   head[1]!=headerBytes || head[2]!=contractNumber)return false;
            }else if(contractNumber)return false;
            if(fseek(f,0,SEEK_END))return false;
            long len=ftell(f);
            if(len<0 || size_t(len)<headerBytes || headerBytes>16*1024*1024)return false;
            len-=long(headerBytes);
            if(size_t(len)>size_t(capacity)*sizeof(Record))return false;
            if(row.serial){
                if(size_t(len)!=(row.serial-1ull)*sizeof(Record) || !row.intact(row.serial))return false;
                if(fwrite(&row,sizeof row,1,f)!=1 || fflush(f)!=0)return false;
#ifdef _WIN32
                return _commit(_fileno(f))==0;
#else
                return fsync(fileno(f))==0;
#endif
            }
            if(fseek(f,long(headerBytes),SEEK_SET))return false;
            auto book=std::make_shared<Book>();
            for(size_t j=0;j<size_t(len)/sizeof(Record);++j){
                Record r;
                if(fread(&r,sizeof r,1,f)!=1 || !book->replay(r))return false;
            }
            if(expected!=SIZE_MAX && expected!=book->journal.size())return false;
            auto valid=book->journal.size()*sizeof(Record);
            // Never append to an inactive sidecar, rewrite its .last pointer,
            // or repair an interrupted inactive file just for opening a map.
            auto noGameplay=[&]{
                return !book->modeRevision && book->journal.size()==
                    book->carried.size()+book->priorCount+(book->mapHost?1u:0u);
            };
            if(resumeOnly && (!book->enabled || noGameplay()))return nativeShop();
            if(size_t(len)!=valid){
                // A partial last write was never acknowledged. Never skip a damaged full record.
                if(fseek(f,0,SEEK_END))return false;
#ifdef _WIN32
                if(_chsize_s(_fileno(f),valid+headerBytes) || _commit(_fileno(f)))return false;
#else
                if(ftruncate(fileno(f),valid+headerBytes) || fsync(fileno(f)))return false;
#endif
                recovered=true;
            }
            if(headerBytes){
                if(!book->stage || !book->mapHost || (hostId && book->mapHost!=hostId))return false;
            }else if(!startMap(f,*book))return false;
            // MapInfo and the transfer prefix can already exist after a
            // crash. Only a map with no gameplay records starts unarmed.
            if(hostId && noGameplay()){
                Record mode;mode.kind=SystemMode;mode.when=std::time(nullptr);
                mode.seal(uint32_t(book->journal.size()+1));
                if(fseek(f,0,SEEK_END) || !book->apply(mode) ||
                   fwrite(&mode,sizeof mode,1,f)!=1 || !syncFile(f))return false;
            }
            // Generate and commit missing map prices in the same background
            // job. A partially written batch is resumed by ID on the next load.
            if(!specs.empty()){
                if(fseek(f,0,SEEK_END))return false;
                bool wrote=false;
                for(const auto& input:specs){
                    if(!input.modded || input.group!=Category::Vehicles)continue;
                    auto q=valuation::evaluate(input,priceLimit);
                    automatic.emplace(input.id,q);
                    if(book->prices.count(input.id) && (!book->generated.count(input.id) ||
                       book->prices.at(input.id)==q.price))continue; // preserve manual overrides, including zero
                    Record r;r.kind=Price;put(r.name,"auto");r.money=q.price;r.when=std::time(nullptr);
                    if(!put(r.key,input.id))return false;
                    r.seal(uint32_t(book->journal.size()+1));
                    if(!book->apply(r) || fwrite(&r,sizeof r,1,f)!=1)return false;
                    wrote=true;
                }
                if(wrote){
                    if(fflush(f)!=0)return false;
#ifdef _WIN32
                    if(_commit(_fileno(f)))return false;
#else
                    if(fsync(fileno(f)))return false;
#endif
                }
            }
            loaded=std::move(book);
            return true;
        };
        try{good=process();if(loaded)loaded->priceLimit=priceLimit;}catch(...){good=false;}
        if(fclose(f)!=0)good=false;
    }
#ifdef _WIN32
    static DWORD WINAPI work(void* p){
        std::unique_ptr<std::shared_ptr<Job>> hold(static_cast<std::shared_ptr<Job>*>(p));
        auto &j=**hold;j.run();j.done.store(true);return 0;
    }
#endif
    static std::shared_ptr<Job> launch(const Path& path,const Record& r={},valuation::Inputs inputs={},size_t expected=SIZE_MAX,Id hostId=0,const Path& profile={},size_t header=0,unsigned contract=0,MapOpen mode=MapOpen::Play,Cash limit=localSettings.priceMax){
        auto j=std::make_shared<Job>();j->priceLimit=limit;
        j->resumeOnly=mode==MapOpen::Play && hostId && !header && !contract && !r.serial;
        j->headerBytes=header;j->contractNumber=contract;j->path=path;j->profile=profile;j->hostId=hostId;j->row=r;j->specs=std::move(inputs);j->expected=expected;
#ifdef _WIN32
        auto owned=new std::shared_ptr<Job>(j);
        if(!QueueUserWorkItem(work,owned,WT_EXECUTEDEFAULT)){delete owned;j->done.store(true);}
#else
        j->run();j->done.store(true);
#endif
        return j;
    }
};
}
