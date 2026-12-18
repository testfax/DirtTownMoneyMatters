#pragma once
#include "progress.hpp"
#include <random>

// The private route header stays on the host. Only the normal journal after
// that header is replayed over the network. No absolute paths go to guests.
namespace money::contract {
struct Site {
    string key, title;
    vector<string> saves;
    bool hasJobs=true;
};
struct Stop {
    string key,title,save;
    // Zero marks a map selected at creation. Later maps have a permanent
    // private directory number independent of the current row number.
    uint32_t addedSlot=0;
};
struct Choice {uint32_t action=0;size_t site=0,save=0;};
inline string normal(string s){
    for(auto& c:s){
        if(c=='\\')c='/';
        if(c>='A' && c<='Z')c+=32;
    }
    while(s.starts_with("./"))s.erase(0,2);
    return s;
}
inline string leaf(const string& path){
    auto at=path.find_last_of("/\\");
    return at==string::npos?path:path.substr(at+1);
}
inline string stamp(const string& path){
    uint64_t v=14695981039346656037ull;
    for(unsigned char c:normal(path)){v^=c;v*=1099511628211ull;}
    char out[24];snprintf(out,sizeof out,"%016llx",(unsigned long long)v);
    return out;
}
inline string shortTitle(string s){
    for(auto& c:s)if((unsigned char)c<32 || c==127)c=' ';
    if(s.size()>127){size_t n=127;while(n && (s[n]&0xc0)==0x80)--n;s.resize(n);}
    return s;
}
inline Path path8(const string& name){return Path(std::u8string(name.begin(),name.end()));}
inline string utf8path(const Path& p){auto v=p.u8string();return string((const char*)v.data(),v.size());}
struct Plan {
    bool isolated=true;
    unsigned number=0;
    vector<Stop> jobs;
    string base()const{return "contract_"+std::to_string(number);}
    Path file(const Path& dir)const{return dir/(base()+".DirtTownMoneyMatters");}
    int index(const string& key)const{
        for(size_t i=0;i<jobs.size();++i)if(jobs[i].key==key)return int(i);
        return -1;
    }
    bool add(const Site& s,const string& save){
        if(!s.hasJobs || jobs.size()>=4096 || s.key.empty() || s.title.empty() || index(s.key)>=0 ||
           (!save.empty() && std::find(s.saves.begin(),s.saves.end(),save)==s.saves.end()))return false;
        jobs.push_back({s.key,s.title,save});return true;
    }
    bool privateSave(size_t i)const{return isolated || jobs[i].addedSlot!=0;}
    size_t originals()const{
        size_t n=0;while(n<jobs.size() && !jobs[n].addedSlot)++n;
        return n;
    }
    string selected(const Book& b,size_t i,const Site& site)const{
        if(i>=jobs.size())return {};
        if(!b.linked(i))return jobs[i].save;
        for(auto& path:site.saves)if(stamp(path)==b.maps[i].stamp)return path;
        return {};
    }
    // An index directory also separates maps that share a file stem.
    // The original name is provenance only. Never give it to the game.
    Path world(const Path& dir,size_t i)const{
        auto& job=jobs.at(i);
        auto name=leaf(job.save.empty()?job.key:job.save);
        auto low=normal(name);
        for(const auto& ext:{".mm.save",".save",".toml"})
            if(low.ends_with(ext)){name.resize(name.size()-strlen(ext));break;}
        if(name.empty() || name=="." || name==".." || name.find(':')!=string::npos)name="map";
        return dir/base()/std::to_string(job.addedSlot?job.addedSlot:i+1)/path8(name+".mm.save");
    }
    // Length-prefixed UTF-8 strings allow Unicode paths and punctuation.
    static constexpr unsigned legacy=0x31434d4d,magic=0x32434d4d,extended=0x33434d4d,limit=16*1024*1024;
    string encode()const{
        if(number<10000 || number>99999 || jobs.empty() || jobs.size()>4096)return {};
        string data;
        auto word=[&](uint32_t v){data.append((const char*)&v,4);};
        auto fixed=originals();
        if(!fixed)return {};
        bool extra=fixed<jobs.size();
        word(extra?extended:(isolated?magic:legacy));word(0);word(number);word(uint32_t(jobs.size()));
        if(extra){word(isolated);word(uint32_t(fixed));}
        uint32_t last=uint32_t(fixed);
        for(size_t i=0;i<jobs.size();++i){
            auto& row=jobs[i];
            if(i>=fixed){
                if(row.addedSlot<=last)return {};
                word(row.addedSlot);last=row.addedSlot;
            }
            if(row.key.empty() || row.title.empty())return {};
            for(auto p:{&row.key,&row.title,&row.save}){
                if(p->size()>4095 || p->find(char(0))!=string::npos)return {};
                word(uint32_t(p->size()));data+=*p;
            }
            if(data.size()>limit-4)return {};
        }
        uint32_t len=uint32_t(data.size()+4);
        memcpy(data.data()+4,&len,4);word(checksum(data.data(),data.size()));
        return data;
    }
    bool read(std::istream& file,unsigned id,size_t& offset){
        uint32_t head[4];
        if(!file.read((char*)head,sizeof head) || (head[0]!=magic && head[0]!=legacy && head[0]!=extended) || head[1]<20 ||
           head[1]>limit || head[2]!=id || id<10000 || id>99999 || !head[3] || head[3]>4096)return false;
        string data(head[1],0);memcpy(data.data(),head,16);
        if(!file.read(data.data()+16,head[1]-16))return false;
        auto word=[&](size_t p){uint32_t n;memcpy(&n,data.data()+p,4);return n;};
        size_t end=data.size()-4,at=16;
        if(word(end)!=checksum(data.data(),end))return false;
        Plan plan;plan.isolated=head[0]==magic;plan.number=id;std::set<string> seen;
        uint32_t fixed=head[3];
        if(head[0]==extended){
            if(end-at<8 || word(at)>1)return false;
            plan.isolated=word(at)!=0;fixed=word(at+4);at+=8;
            if(!fixed || fixed>=head[3])return false;
        }
        uint32_t last=fixed;
        for(uint32_t i=0;i<head[3];++i){
            Stop job;
            if(i>=fixed){
                if(end-at<4 || word(at)<=last)return false;
                job.addedSlot=last=word(at);at+=4;
            }
            for(auto p:{&job.key,&job.title,&job.save}){
                if(end-at<4)return false;
                size_t size=word(at);at+=4;
                if(size>4095 || size>end-at)return false;
                *p=data.substr(at,size);at+=size;
                if(p->find(char(0))!=string::npos)return false;
            }
            if(job.key.empty() || job.title.empty() || !seen.insert(job.key).second)return false;
            plan.jobs.push_back(std::move(job));
        }
        if(at!=end)return false;
        offset=head[1];*this=std::move(plan);return true;
    }
};
inline bool apply(Book& book,Record r){
    if(!r.when)r.when=std::time(nullptr);
    r.seal(uint32_t(book.journal.size()+1));
    return book.apply(r);
}
// A draft F2 session never opens the last played map. Use the same record
// validation as the in-game editor and commit it only on Create Contract.
struct Desk {
    Path dir;
    Plan plan;
    Session editor;
    vector<unsigned> numbers;
    std::map<string,string> picks;
    string note;
    bool created=false,enabled=false,parked=false;
    Id owner=0;
    string who;
    string worldName(size_t i)const{return utf8path(plan.world(dir,i));}
    Path sourceFile(const string& name)const{
        auto src=path8(name);
        if(!normal(name).ends_with(".save"))src+=".save";
        if(src.is_absolute())return src;
        auto profile=dir.parent_path().parent_path();
        return src.has_parent_path()?profile/src:profile/"saves"/src;
    }
    static bool regular(const Path& file){
        std::error_code ec;
        return std::filesystem::is_regular_file(file,ec) && !std::filesystem::is_symlink(file,ec);
    }
    static bool copyWorld(const Path& src,const Path& dest){
        std::error_code ec;
        if(!regular(src))return false;
        auto size=std::filesystem::file_size(src,ec);
        if(ec || !size)return false;
        // No replace. Only publish the contract once every copy is complete.
        if(!std::filesystem::copy_file(src,dest,std::filesystem::copy_options::none,ec))return false;
        if(std::filesystem::file_size(dest,ec)==size && !ec)return true;
        std::filesystem::remove(dest,ec);return false;
    }
    bool needsSave(size_t i)const{
        return !plan.jobs[i].save.empty() || editor.book->linked(i);
    }
    string mapFile(size_t i,const vector<Site>& rows)const{
        if(!created)return plan.jobs[i].save;
        if(!needsSave(i))return {};
        auto privatePath=plan.world(dir,i);
        if(plan.privateSave(i) || regular(privatePath))return utf8path(privatePath);
        for(auto& site:rows)if(site.key==plan.jobs[i].key)
            return plan.selected(*editor.book,i,site);
        return {};
    }
    bool prepareLaunch(const vector<Site>& rows,string& file){
        auto i=launchIndex();
        if(i>=plan.jobs.size() || !enabled || !created || busy())return false;
        auto dest=plan.world(dir,i);
        std::error_code ec;
        std::filesystem::create_directories(dest.parent_path(),ec);
        if(ec || std::filesystem::is_symlink(dest.parent_path(),ec) ||
           std::filesystem::is_symlink(dir/plan.base(),ec))return false;
        if(needsSave(i)){
            if(!regular(dest)){
                if(plan.privateSave(i))return false;
                // Older contracts linked original worlds. Make a private
                // copy once on first use, retaining their original journal.
                auto source=mapFile(i,rows);
                if(source.empty() || !copyWorld(sourceFile(source),dest))return false;
            }
            if(std::filesystem::hard_link_count(dest,ec)!=1 || ec)return false;
        }else if(std::filesystem::exists(dest,ec) || ec || std::filesystem::is_symlink(dest,ec))return false;
        file=utf8path(dest);
        return !file.empty() && file.size()<4050;
    }
    // A suggested first save is distinct from an explicit choice. Store
    // the actual key from the register so sorting cannot change the target.
    string choice(const Site& site,int pos)const{
        if(pos>=0){
            if(created && needsSave(size_t(pos)) && (plan.privateSave(pos) || regular(plan.world(dir,pos))))return worldName(pos);
            return plan.selected(*editor.book,size_t(pos),site);
        }
        auto it=picks.find(site.key);
        if(it!=picks.end())return it->second;
        return site.saves.empty()?string{}:site.saves.front();
    }
    bool choose(const Site& site,const string& file){
        if(!site.hasJobs || !canEdit() || (created && plan.index(site.key)>=0))return false;
        if(!file.empty() && std::find(site.saves.begin(),site.saves.end(),file)==site.saves.end())return false;
        picks[site.key]=file;
        int pos=plan.index(site.key);
        if(pos>=0)plan.jobs[pos].save=file;
        note.clear();
        return true;
    }
    using Probe=Tasks(*)(const string&,const string&);
    Probe probe=nullptr;
    // Inspect only selected maps. All renders after the first reuse the
    // reading, including while scrolling the other 100+ save choices.
    struct Reading {string save;Tasks tasks;};
    std::map<string,Reading> cache;
    Tasks progress(size_t i)const{
        const auto& b=*editor.book;
        if(i>=plan.jobs.size())return {};
        if(b.linked(i) && b.maps[i].progress>=0){
            auto v=b.maps[i].progress;
            return Tasks::counts(v>>16,v&65535);
        }
        auto& stop=plan.jobs[i];
        auto it=cache.find(stop.key);
        return it!=cache.end() && it->second.save==stop.save?it->second.tasks:Tasks{};
    }
    Tasks totalProgress()const{
        auto sum=Tasks::counts(0,0);
        for(size_t i=0;i<plan.jobs.size();++i)sum.add(progress(i));
        return sum;
    }
    void inspectNext(const vector<Site>& rows){
        if(!probe)return;
        auto& b=*editor.book;
        for(size_t i=0;i<plan.jobs.size();++i){
            auto& stop=plan.jobs[i];
            if(b.linked(i) && b.maps[i].progress>=0)continue;
            auto it=cache.find(stop.key);
            if(it!=cache.end() && it->second.save==stop.save)continue;
            auto file=mapFile(i,rows);
            if(needsSave(i) && file.empty())continue;
            cache[stop.key]={stop.save,probe(stop.key,file)};
            break;
        }
    }
    bool busy()const{return editor.io || !editor.todo.empty();}
    size_t selection=SIZE_MAX;
    bool complete(size_t i)const{
        auto t=progress(i);
        return t.known && t.total>0 && t.done==t.total;
    }
    size_t next()const{
        const auto& b=*editor.book;
        // A reservation or a rescue belongs to the active world.
        if(b.stage && b.restricted())return b.stage-1;
        size_t i=0;
        while(i<plan.jobs.size() && ((b.linked(i) && b.maps[i].signedOff) || complete(i)))++i;
        return i;
    }
    bool finished()const{return created && next()>=plan.jobs.size();}
    bool selectable(size_t i,size_t upcoming)const{
        const auto& b=*editor.book;
        return created && i<plan.jobs.size() && (i==upcoming || (!b.restricted() && complete(i)));
    }
    bool select(size_t i){
        if(!enabled || busy() || editor.failure || !selectable(i,next()))return false;
        selection=i;note.clear();return true;
    }
    size_t launchIndex()const{
        auto upcoming=next();
        if(selectable(selection,upcoming))return selection;
        if(upcoming<plan.jobs.size())return upcoming;
        // All tasks are done. Leave replay available after the last job.
        auto current=editor.book->stage;
        if(current && complete(current-1))return current-1;
        for(size_t i=0;i<plan.jobs.size();++i)if(complete(i))return i;
        return SIZE_MAX;
    }
    Choice resolve(const vector<Site>& rows,bool host)const{
        if(!enabled || !created || busy() || editor.failure)return {};
        auto i=launchIndex();
        if(i>=plan.jobs.size())return {};
        // Only enable a launch after the selected map has been inspected.
        // An attempted reading with no task data still permits play.
        if(probe && !progress(i).known){
            auto entry=cache.find(plan.jobs[i].key);
            if(entry==cache.end() || entry->second.save!=plan.jobs[i].save)return {};
        }
        for(size_t n=0;n<rows.size();++n)if(rows[n].key==plan.jobs[i].key){
            // The game checks the native slot before asking for a path.
            // Private worlds never have a slot in the normal Saves menu.
            if(needsSave(i))return {host?2u:8u,n,SIZE_MAX};
            return {host?3u:1u,n,0};
        }
        return {};
    }
    string launchLabel(bool host)const{
        auto i=launchIndex();
        if(i>=plan.jobs.size())return {};
        return string(host?"Multiplayer ":"Solo ")+plan.jobs[i].title;
    }
    void scan(){
        numbers.clear();std::error_code ec;
        for(std::filesystem::directory_iterator it(dir,ec),end;!ec && it!=end;it.increment(ec)){
            auto s=it->path().filename().u8string();
            if(s.size()<14 || !s.starts_with(u8"contract_") || s.substr(14)!=u8".DirtTownMoneyMatters")continue;
            unsigned n=0;
            for(int i=9;i<14;++i){
                if(s[i]<u8'0' || s[i]>u8'9'){n=0;break;}
                n=n*10+s[i]-u8'0';
            }
            if(n>=10000)numbers.push_back(n);
        }
        std::sort(numbers.begin(),numbers.end());
    }
    // Called on a native launch request only. An ordinary save may also
    // have a sidecar, so require a matching stop in a numbered contract.
    unsigned ownerOf(const string& key,const string& file){
        if(key.empty() || file.empty())return 0;
        scan();
        auto site=normal(key),name=normal(file),hash=stamp(file);
        unsigned match=0;
        for(auto n:numbers){
            Plan p;p.number=n;size_t bytes=0;
            std::ifstream f(p.file(dir),std::ios::binary);
            if(!p.read(f,n,bytes))continue;
            size_t at=0;
            while(at<p.jobs.size() && normal(p.jobs[at].key)!=site)++at;
            if(at==p.jobs.size())continue;
            const auto dest=p.world(dir,at);
            if(normal(utf8path(dest))==name)return n;
            if(p.privateSave(at) || regular(dest))continue;
            bool found=normal(p.jobs[at].save)==name;
            // New maps have no path in the original plan. Their permanent
            // association is recorded on entry, including completed stages.
            if(!found && p.jobs[at].save.empty()){
                Record r;uint32_t serial=1;
                while(f.read((char*)&r,sizeof r) && r.intact(serial++)){
                    if(r.kind!=ContractMap || r.money!=Cash(at+1))continue;
                    found=hash==r.name;break;
                }
            }
            if(found){
                if(n==plan.number)return n;
                match=n;
            }
        }
        return match;
    }
    void session(){
        selection=SIZE_MAX;cache.clear();editor=Session{};editor.host=true;editor.self=owner;editor.name=who;
        parked=false;editor.contractNumber=plan.number;editor.online[0]=owner;editor.epoch=plan.number;editor.loaded=true;
        editor.rescueSupported=true;
    }
    bool fresh(){
        if(busy())return false;
        const auto previous=plan.number;
        picks.clear();created=false;plan={};note.clear();scan();
        std::random_device random;
        std::uniform_int_distribution<unsigned> choose(10000,99999);
        auto n=choose(random);
        for(int k=0;k<90000;++k){
            if(n!=previous && !std::binary_search(numbers.begin(),numbers.end(),n)){
                std::error_code ec;
                if(!std::filesystem::exists(dir/("contract_"+std::to_string(n)),ec) && !ec){plan.number=n;break;}
            }
            if(++n>99999)n=10000;
        }
        session();
        Record join;join.kind=Join;join.user=owner;join.money=editor.settings.startMax;
        put(join.key,"opening");put(join.name,who);
        // A new desk defaults to off. New Contract keeps the user's
        // switch in both the checkbox and the new draft's first record.
        Record mode;mode.kind=SystemMode;mode.money=enabled;
        return plan.number && apply(*editor.book,mode) && apply(*editor.book,join);
    }
    bool open(unsigned number){
        if(busy())return false;
        Plan p;p.number=number;size_t bytes=0;
        Path path=p.file(dir);
        std::ifstream f(path,std::ios::binary);
        if(!p.read(f,number,bytes))return false;
        auto b=std::make_shared<Book>();Record r;
        while(f.read((char*)&r,sizeof r))if(!b->replay(r))return false;
        if(!f.eof() || f.gcount()!=0 || b->mapHost!=owner || !b->people.count(owner) ||
           !b->modeRevision || b->maps.size()>p.jobs.size())return false;
        for(size_t i=0;i<b->maps.size();++i)
            if(b->linked(i) && b->maps[i].stamp!=stamp(utf8path(p.world(dir,i))) &&
               (p.privateSave(i) || (!p.jobs[i].save.empty() && b->maps[i].stamp!=stamp(p.jobs[i].save))))return false;
        plan=std::move(p);session();editor.path=path;editor.headerBytes=bytes;
        editor.book=std::move(b);created=true;enabled=editor.armed();
        picks.clear();note.clear();
        for(auto& row:plan.jobs)picks[row.key]=row.save;
        return true;
    }
    bool init(Path where,Id user,string name){
        if(where.empty() || !user)return false;
        enabled=false;
        dir=std::move(where);owner=user;who=name.empty()?"Host":name;
        std::error_code ec;std::filesystem::create_directories(dir,ec);
        if(ec || !fresh())return false;
        unsigned latest=0;
        std::filesystem::file_time_type best=std::filesystem::file_time_type::min();
        for(auto n:numbers){
            Plan p;p.number=n;auto t=std::filesystem::last_write_time(p.file(dir),ec);
            if(!ec && t>best){best=t;latest=n;}
        }
        if(latest && !open(latest))note="Could not read the previous contract. Choose another.";
        // A saved contract may still be armed, including during a timed
        // rule lock. Start locally switched off without editing its ledger.
        parked=created && editor.armed();
        enabled=false;
        return true;
    }
    void advance(){
        if(created){
            if(busy())editor.advance([](int,const Record&){return false;});
            if(!editor.pendingSetting(SystemMode))enabled=!parked && editor.armed();
        }else{
            while(!editor.todo.empty()){
                auto r=editor.todo.front().row;editor.todo.pop_front();
                if(!apply(*editor.book,r)){editor.tell("Change refused");continue;}
                if(r.kind==SystemMode)enabled=editor.armed();
                editor.tell("Saved to draft");
            }
        }
        if(editor.failure)note="Could not save changes. Reload the contract.";
    }
    void enable(bool on){
        if(busy())return;
        // Leaving the clipboard must never remove this contract's locked
        // rules or prevent using a different contract or an unrelated save.
        if(editor.armed() && editor.now()<editor.book->rulesLockedUntil()){
            parked=!on;enabled=on;return;
        }
        parked=false;
        if(!created){
            // A draft has no running world or save job. Commit its mode
            // to the in-memory ledger before the other controls render.
            if(editor.armed()!=on){
                Record mode;mode.kind=SystemMode;mode.money=on;
                if(!apply(*editor.book,mode)){note="Unable to update this draft.";return;}
            }
            enabled=editor.armed();
            return;
        }
        if(on!=editor.armed() && !editor.edit(SystemMode,int(on)))return;
        enabled=on;advance();
    }
    bool finish(){
        if(!created || busy() || !enabled || !editor.book->noGoals || launchIndex()+1!=editor.book->stage)return false;
        Record done;done.kind=ContractStatus;done.money=2;
        if(!editor.enqueue(done))return false;
        selection=SIZE_MAX;
        advance();return true;
    }
    bool canEdit()const{
        return enabled && editor.armed() && !busy() && !editor.failure &&
               (!created || editor.book->mapHost==owner);
    }
    bool removable(size_t i)const{
        if(i>=plan.jobs.size() || !canEdit())return false;
        if(!created)return true;
        return plan.jobs[i].addedSlot && !editor.book->played(i);
    }
private:
    // Compare the complete on-disk snapshot before replacing it. A second
    // desk or a late gameplay write must never be rolled back by a menu edit.
    bool currentFile()const{
        auto header=plan.encode();
        if(header.empty() || header.size()!=editor.headerBytes || !regular(editor.path))return false;
        std::ifstream in(editor.path,std::ios::binary);
        char bytes[16384];
        auto matches=[&](const void* src,size_t count){
            auto ptr=static_cast<const char*>(src);
            while(count){
                size_t n=std::min(count,sizeof bytes);
                if(!in.read(bytes,n) || memcmp(bytes,ptr,n))return false;
                count-=n;ptr+=n;
            }
            return true;
        };
        auto& log=editor.book->journal;
        return matches(header.data(),header.size()) && matches(log.data(),log.size()*sizeof(Record)) &&
               in.peek()==std::char_traits<char>::eof() && in.eof() && !in.bad();
    }
    // The header is private to the host. Replace it and the complete journal
    // together so a failed write leaves the previous contract usable.
    bool commitRoute(Plan nextPlan,size_t removed=SIZE_MAX){
        auto& book=*editor.book;
        auto header=nextPlan.encode();
        if(header.empty() || !created || !canEdit() || editor.path!=plan.file(dir) ||
           nextPlan.number!=plan.number || nextPlan.originals()!=plan.originals() ||
           (removed!=SIZE_MAX && !removable(removed)))return false;
        Record drop;
        if(removed<book.maps.size()){
            drop.kind=RemoveMap;drop.request=plan.originals();drop.money=Cash(removed+1);
            drop.when=std::time(nullptr);drop.seal(uint32_t(book.journal.size()+1));
            if(!book.accepts(drop))return false;
        }
        Path tmp=editor.path;tmp+=".editing";
#ifdef _WIN32
        FILE* f=_wfopen(tmp.c_str(),L"wbx");
#else
        FILE* f=fopen(tmp.c_str(),"wbx");
#endif
        if(!f)return false;
        auto& log=book.journal;
        bool ok=fwrite(header.data(),1,header.size(),f)==header.size() &&
                fwrite(log.data(),sizeof(Record),log.size(),f)==log.size() &&
                (!drop.serial || fwrite(&drop,sizeof drop,1,f)==1) && Job::syncFile(f);
        if(fclose(f))ok=false;
        if(ok)ok=currentFile();
#ifdef _WIN32
        if(ok)ok=MoveFileExW(tmp.c_str(),editor.path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
        if(ok)ok=std::rename(tmp.c_str(),editor.path.c_str())==0;
#endif
        if(!ok){std::error_code ec;std::filesystem::remove(tmp,ec);return false;}
        plan=std::move(nextPlan);editor.headerBytes=header.size();
        if(drop.serial && !book.apply(drop))editor.failure=true;
        return true;
    }
    static bool localEntry(const Path& p){
        // A Windows junction can look like a normal directory to the STL.
#ifdef _WIN32
        auto flags=GetFileAttributesW(p.c_str());
        return flags!=INVALID_FILE_ATTRIBUTES && !(flags&FILE_ATTRIBUTE_REPARSE_POINT);
#else
        std::error_code ec;
        return !std::filesystem::is_symlink(p,ec) && !ec;
#endif
    }
    // Only visit this contract's numeric slot directories, including slots
    // retained after a removal. Never follow a source path from the header.
    bool privateFiles(vector<Path>& slots,vector<Path>& files)const{
        namespace fs=std::filesystem;
        const Path root=dir/plan.base();
        std::error_code ec;
        if(!fs::exists(root,ec))return !ec; // Older contracts may have no copies yet.
        if(!localEntry(root))return false;
        for(fs::directory_iterator it(root,ec),end;!ec && it!=end;it.increment(ec)){
            const Path slot=it->path();
            auto name=utf8path(slot.filename());
            if(name.empty() || name.front()=='0' || name.find_first_not_of("0123456789")!=string::npos)continue;
            if(!localEntry(slot) || !it->is_directory(ec) || ec)return false;
            slots.push_back(slot);
            for(fs::directory_iterator child(slot,ec);!ec && child!=end;child.increment(ec)){
                const Path save=child->path();
                if(!normal(utf8path(save.filename())).ends_with(".mm.save"))continue;
                if(!localEntry(save) || !regular(save))return false;
#ifdef _WIN32
                if(GetFileAttributesW(save.c_str())&FILE_ATTRIBUTE_READONLY)return false;
#endif
                files.push_back(save);
            }
            if(ec)return false;
        }
        return !ec;
    }
public:
    bool deleteContract(unsigned confirmed){
        if(!created || !canEdit() || confirmed!=plan.number || editor.path!=plan.file(dir))return false;
        vector<Path> slots,files;
        if(!localEntry(editor.path) || !privateFiles(slots,files) || !currentFile()){
            note="Cannot safely delete this contract. Check the files and reopen it.";
            return false;
        }
        // Prepare the next draft before making any changes. Keep the
        // selected contract until all its private saves can be moved.
        Desk nextDesk;nextDesk.owner=owner;nextDesk.who=who;nextDesk.dir=dir;
        nextDesk.enabled=enabled;nextDesk.probe=probe;
        if(!nextDesk.fresh()){note="Cannot start a new draft. Contract kept.";return false;}
        std::erase(nextDesk.numbers,confirmed);
        std::error_code ec;
        Path staging=editor.path;staging+=".editing";
        if(!std::filesystem::create_directory(staging,ec)){
            note="Contract is in use or cannot be changed.";return false;
        }
        vector<Path> pending;
        for(const auto& file:files){
            auto target=staging/(std::to_string(pending.size())+".mm.save");
            std::filesystem::rename(file,target,ec);
            if(ec)break;
            pending.push_back(target);
        }
        if(ec || !currentFile() || !std::filesystem::remove(editor.path,ec)){
            bool restored=true;
            for(size_t i=0;i<pending.size();++i){
                std::filesystem::rename(pending[i],files[i],ec);
                if(ec)restored=false;
            }
            std::filesystem::remove(staging,ec);
            note=restored?"Could not delete the contract. Check for open files and retry.":
                          "Delete failed. Check the .editing folder for private saves.";
            return false;
        }
        bool clean=true;
        for(auto& file:pending){
            std::filesystem::remove(file,ec);
            if(ec)clean=false;
        }
        // remove() only deletes empty directories. Leave any unrelated
        // files and their containing directories in place.
        std::filesystem::remove(staging,ec);
        for(auto& slot:slots)std::filesystem::remove(slot,ec);
        std::filesystem::remove(dir/plan.base(),ec);
        nextDesk.note="Contract #"+std::to_string(confirmed)+" deleted.";
        if(!clean)nextDesk.note+=" Some private saves remain in the .editing folder.";
        *this=std::move(nextDesk);return true;
    }
    bool addSite(const Site& site,const string& file){
        if(!canEdit())return false;
        note.clear();
        if(!created)return plan.add(site,file);
        Plan route=plan;
        if(!route.add(site,file)){note="Choose a valid save for a site outside the contract.";return false;}
        bool wasFinished=finished();
        auto folder=dir/plan.base();
        std::error_code ec;
        std::filesystem::create_directories(folder,ec);
        if(ec || std::filesystem::is_symlink(folder,ec) || ec){note="Cannot access the contract folder.";return false;}
        // Never reuse an archived copy, even if the same map is added again.
        uint32_t slot=std::max(uint32_t(plan.jobs.size()),plan.jobs.back().addedSlot);
        Path allocated;
        do{
            if(++slot==0){note="No free save folder.";return false;}
            allocated=folder/std::to_string(slot);
            if(std::filesystem::create_directory(allocated,ec))break;
            if(ec){note="Cannot create a private map folder.";return false;}
        }while(true);
        route.jobs.back().addedSlot=slot;
        auto dest=route.world(dir,route.jobs.size()-1);
        bool copied=file.empty() || copyWorld(sourceFile(file),dest);
        if(!copied || !commitRoute(std::move(route))){
            if(copied && !file.empty())std::filesystem::remove(dest,ec);
            std::filesystem::remove(allocated,ec);
            note=copied?"Could not update the contract. Reopen it and try again.":"Save copy failed. Check the file and free space.";
            return false;
        }
        picks[site.key]=file;cache.erase(site.key);
        if(wasFinished)selection=SIZE_MAX;
        return true;
    }
    bool removeSite(size_t i){
        if(!removable(i))return false;
        note.clear();
        if(!created){plan.jobs.erase(plan.jobs.begin()+i);return true;}
        auto key=plan.jobs[i].key;
        Plan route=plan;route.jobs.erase(route.jobs.begin()+i);
        if(!commitRoute(std::move(route),i)){
            note="Could not update the contract. Reopen it and try again.";return false;
        }
        if(selection==i)selection=SIZE_MAX;
        else if(selection!=SIZE_MAX && selection>i)--selection;
        cache.erase(key);picks.erase(key);
        return true;
    }
    bool create(){
        if(!enabled || created || busy() || !editor.armed() || editor.failure)return false;
        string header=plan.encode();if(header.empty())return false;
        Book b=*editor.book;
        Record map;map.kind=MapInfo;map.user=owner;
        if(!put(map.key,shortTitle(plan.jobs[0].title)) || !apply(b,map))return false;
        if(!b.modeRevision){
            Record on;on.kind=SystemMode;on.money=1;
            if(!apply(b,on))return false;
        }
        auto file=plan.file(dir);Path tmp=file;tmp+=".creating";
        Path folder=dir/plan.base();
        std::error_code createError;
        if(!std::filesystem::create_directory(folder,createError))return false;
        struct Rollback {
            Path folder;bool committed=false;
            ~Rollback(){if(!committed){std::error_code ec;std::filesystem::remove_all(folder,ec);}}
        } cleanup{folder};
        for(size_t i=0;i<plan.jobs.size();++i){
            const auto& stop=plan.jobs[i];
            auto dest=plan.world(dir,i);
            if(!std::filesystem::create_directory(dest.parent_path(),createError) ||
               (!stop.save.empty() && !copyWorld(sourceFile(stop.save),dest))){
                note="Could not copy the save for "+stop.title+". Check the file and free space.";
                return false;
            }
        }
#ifdef _WIN32
        FILE* f=_wfopen(tmp.c_str(),L"wbx");
#else
        FILE* f=fopen(tmp.c_str(),"wbx");
#endif
        if(!f)return false;
        bool ok=fwrite(header.data(),1,header.size(),f)==header.size() &&
            fwrite(b.journal.data(),sizeof(Record),b.journal.size(),f)==b.journal.size() && Job::syncFile(f);
        if(fclose(f))ok=false;
#ifdef _WIN32
        if(ok)ok=MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_WRITE_THROUGH)!=0;
#else
        if(ok)ok=::link(tmp.c_str(),file.c_str())==0;
#endif
        std::error_code ec;std::filesystem::remove(tmp,ec);
        if(!ok)return false;
        cleanup.committed=true;
        cache.clear();
        editor.path=file;editor.headerBytes=header.size();
        editor.book=std::make_shared<Book>(std::move(b));created=true;scan();
        note.clear();return true;
    }
    // Called once, on a verified host world, after the native launch succeeds.
    bool enter(const string& site,const string& save,Id user){
        if(!created || !enabled || user!=owner || busy() || editor.failure || save.empty())return false;
        auto& b=*editor.book;size_t i=launchIndex();
        if(i>=plan.jobs.size() || normal(plan.jobs[i].key)!=normal(site) || !selectable(i,next()))return false;
        if(normal(save)!=normal(worldName(i)))return false;
        if(i+1==b.stage)return true;
        auto append=[&](Kind kind,size_t pos,const string& path,Id count){
            Record r;r.kind=kind;r.money=Cash(pos+1);r.when=std::time(nullptr);r.request=count;
            if(!put(r.key,shortTitle(plan.jobs[pos].title)) || !put(r.name,b.linked(pos)?b.maps[pos].stamp:stamp(path)))return false;
            r.seal(uint32_t(b.journal.size()+1));
            if(!b.accepts(r))return false;
            Job job;job.row=r;job.path=editor.path;job.headerBytes=editor.headerBytes;job.contractNumber=plan.number;
            job.run();
            return job.good && b.apply(r);
        };
        // Save the proof for any previously unplayed 100% native file
        // needed by this transition. Never synthesize income or a spawn.
        auto recordCompleted=[&](size_t pos){
            if(b.linked(pos) && b.maps[pos].finished())return true;
            if(!complete(pos) || !needsSave(pos))return false;
            auto path=worldName(pos);
            if(!plan.privateSave(pos) && !regular(plan.world(dir,pos)) && !plan.jobs[pos].save.empty())path=plan.jobs[pos].save;
            return append(CompletedSave,pos,path,progress(pos).total);
        };
        if(complete(i)){
            if(!recordCompleted(i))return false;
        }else for(size_t pos=0;pos<i;++pos)if(!recordCompleted(pos))return false;
        return append(ContractMap,i,save,b.resetsOnEntry(i)?resetEquipmentOnEntry:0);
    }
};
}
