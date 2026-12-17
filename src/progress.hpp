#pragma once
#include "session.hpp"

namespace money::contract {
struct Tasks {
    uint64_t done=0,total=0;
    bool known=false;
    static Tasks counts(uint64_t done,uint64_t total){return {done,total,done<=total};}
    void add(const Tasks& x){
        known=known && x.known;
        done+=x.done;total+=x.total;
    }
    string label()const{
        if(!known)return "--";
        if(!total)return "N/A";
        // Add whole counts first and round once, only for the display.
        auto hundredths=(10000*done+total/2)/total;
        if(done<total && hundredths>=10000)return "<100%";
        string text=std::to_string(hundredths/100);
        if(hundredths%100){
            text+=".";text+=char('0'+hundredths/10%10);
            if(hundredths%10)text+=char('0'+hundredths%10);
        }
        return text+"%";
    }
    string details()const{
        if(!known)return "Task counts unavailable for one or more maps.";
        if(!total)return "No tasks on this map.";
        return std::to_string(done)+" of "+std::to_string(total)+" tasks completed";
    }
};
// Read only mission tables and the editor's recipe/edit rows. A token
// inside a comment, a description or a disabled row is never an objective.
struct SiteTasks {
    vector<int> groups{0};
    unsigned current=0;
    bool mission=false;
    static string trim(std::string_view t){
        size_t a=t.find_first_not_of(" \r\n\t"),b=t.find_last_not_of(" \r\n\t");
        if(a==t.npos)return {};
        t=t.substr(a,b-a+1);
        if(t.size()>=2 && (t.front()=='"' || t.front()=='\'') && t.back()==t.front())t=t.substr(1,t.size()-2);
        return string(t);
    }
    bool operation(const std::map<string,string>& fields){
        auto get=[&](const char* key)->string{
            auto it=fields.find(key);return it==fields.end()?string{}:it->second;
        };
        auto op=get("tool");
        if(get("disabled")=="true" || (op!="task_add" && op!="task_delete" && op!="mission_delete"))return true;
        unsigned n=0;
        for(char c:get("mission")){
            if(c<'0' || c>'9' || n>1638)return false;
            n=10*n+unsigned(c-'0');
        }
        if(n>16384)return false;
        if(op=="task_add"){
            if(n>=groups.size())groups.resize(n+1);
            if(get("type")!="placed")++groups[n];
        }else if(n>=groups.size())return false;
        else if(op=="task_delete"){
            if(!groups[n])return false;
            --groups[n];
        }else groups.erase(groups.begin()+n);
        return true;
    }
    bool parse(std::istream& input){
        string line,table,field;
        bool row=false,task=false;
        int arrays=0,braces=0;
        char quote=0;bool triple=false;
        std::map<string,string> fields;
        auto flush=[&](){
            auto split=field.find('=');
            if(split!=string::npos){
                auto key=trim(std::string_view(field).substr(0,split));
                auto val=trim(std::string_view(field).substr(split+1));
                if(row)fields[key]=val;
                else if(task && key=="type" && val=="placed"){--groups[current];task=false;}
            }
            field.clear();
        };
        while(std::getline(input,line)){
            if(!quote && !arrays && !row){
                auto p=line.find_first_not_of(" \t\r");
                if(p==string::npos || line[p]=='#')continue;
                if(line[p]=='['){
                    auto h=trim(std::string_view(line).substr(p,line.find('#',p)-p));
                    h.erase(std::remove_if(h.begin(),h.end(),[](char c){return c==' ' || c=='\t' || c=='"' || c=='\'';}),h.end());
                    task=h=="[[mission.task]]";
                    if(h=="[[mission]]" || h=="[mission]"){
                        if(mission){current=unsigned(groups.size());groups.push_back(0);}
                        mission=true;
                    }
                    if(task){mission=true;if(current>=groups.size())groups.resize(current+1);++groups[current];}
                    continue;
                }
            }
            for(size_t i=0;i<line.size();++i){
                char c=line[i];
                if(quote){
                    if(c=='\\' && quote=='"' && i+1<line.size()){field+=c;field+=line[++i];continue;}
                    if(c==quote && (!triple || (i+2<line.size() && line[i+1]==c && line[i+2]==c))){
                        if(triple)i+=2;
                        quote=0;triple=false;
                    }
                    field+=c;continue;
                }
                if(c=='#')break;
                if(c=='"' || c=='\''){
                    quote=c;triple=i+2<line.size() && line[i+1]==c && line[i+2]==c;
                    if(triple)i+=2;
                }else if(c=='['){
                    if(!arrays && !row)table=trim(std::string_view(field).substr(0,field.find('=')));
                    ++arrays;
                }else if(c==']'){
                    if(--arrays<0)return false;
                    if(!arrays)table.clear();
                }else if(c=='{'){
                    if(++braces==1 && (table=="recipe" || table=="edit")){
                        row=true;fields.clear();field.clear();continue;
                    }
                }else if(c=='}'){
                    if(--braces<0)return false;
                    if(!braces && row){
                        flush();row=false;
                        if(!operation(fields))return false;
                        continue;
                    }
                }else if(c==',' && row && arrays==1 && braces==1){flush();continue;}
                field+=c;
            }
            if(!quote && !row)flush();
        }
        return input.eof() && !arrays && !braces && !quote;
    }
    Tasks count()const{
        uint64_t n=0;
        for(int group:groups)n+=group;
        return n<=16384?Tasks::counts(0,n):Tasks{};
    }
    static Tasks read(const Path& file){
        std::error_code ec;
        auto bytes=std::filesystem::file_size(file,ec);
        if(ec || !bytes || bytes>64*1024*1024)return {};
        SiteTasks site;
        std::ifstream in(file);
        if(!in || !site.parse(in))return {};
        Path edits=file;edits.replace_extension(".edits.toml");
        if(std::filesystem::exists(edits,ec)){
            std::ifstream changes(edits);
            if(!changes || !site.parse(changes))return {};
        }
        return site.count();
    }
};
}
