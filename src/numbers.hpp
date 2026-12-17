#pragma once
#include "session.hpp"
#include "imgui.h"

namespace money::ui {
// The ledger and network always carry integer cents. Only the local UI
// reads Windows number settings, including the user's regional overrides.
struct NumberStyle {
    char group=',',decimal='.';
    int first=3,repeat=3;
};
inline NumberStyle systemNumbers(){
    NumberStyle f;
#ifdef _WIN32
    wchar_t decimal[8]{},thousands[8]{},sizes[32]{};
    if(GetLocaleInfoW(LOCALE_USER_DEFAULT,LOCALE_SDECIMAL,decimal,8)>1 && decimal[0]==L',')f.decimal=',';
    f.group=f.decimal=='.'?',':'.';
    if(GetLocaleInfoW(LOCALE_USER_DEFAULT,LOCALE_STHOUSAND,thousands,8)){
        switch(thousands[0]){
        case L'.':case L',':case L' ':f.group=char(thousands[0]);break;
        case L'\'':case 0x2019:f.group='\'';break;
        case 0x00a0:case 0x202f:f.group=' ';break;
        case 0:f.first=0;break;
        }
    }
    if(f.group==f.decimal)f.group=f.decimal=='.'?',':'.';
    if(f.first && GetLocaleInfoW(LOCALE_USER_DEFAULT,LOCALE_SGROUPING,sizes,32)>1 &&
       sizes[0]>=L'0' && sizes[0]<=L'9'){
        f.first=sizes[0]-L'0';
        f.repeat=sizes[1]!=L';'?0:(sizes[2]>=L'1' && sizes[2]<=L'9'?sizes[2]-L'0':f.first);
    }
#endif
    return f;
}
inline const NumberStyle& numbers(){
    static const NumberStyle style=systemNumbers();
    return style;
}
inline string grouped(string digits,const NumberStyle& f){
    int step=f.first;
    for(int i=int(digits.size());step>0 && i>step;step=f.repeat){
        i-=step;digits.insert(size_t(i),1,f.group);
    }
    return digits;
}
inline string amountText(Cash c,const NumberStyle& f=numbers()){
    if(c<0)return "-"+amountText(-c,f);
    string s=grouped(std::to_string(c/100),f);
    if(c%100){s+=f.decimal;s+=std::to_string(100+c%100).substr(1);}
    return s;
}
inline string cash(Cash c,const NumberStyle& f=numbers()){return c<0?"-$"+amountText(-c,f):"$"+amountText(c,f);}
inline bool parse(std::string_view text,Cash max,Cash& out,const NumberStyle& f=numbers()){
    Cash units=0;int fraction=0,count=-1;
    string digits;
    const auto integer=text.substr(0,text.find(f.decimal));
    for(char c:text){
        if(c==f.decimal && count<0){count=0;continue;}
        if(c==f.group && count<0)continue;
        if(c<'0' || c>'9')return false;
        if(count<0){
            digits+=c;units=units*10+c-'0';
            if(units>max/100)return false;
        }else{
            if(++count>2)return false;
            fraction=fraction*10+c-'0';
        }
    }
    if(digits.empty() && count<=0)return false;
    if(integer.size()!=digits.size() && integer!=grouped(digits,f))return false;
    Cash value=units*100+(count==1?fraction*10:fraction);
    if(value>max)return false;
    out=value;return true;
}

// Work in digit positions while regrouping the whole part. ImGui supplies
// byte offsets, and our editable separators are each one ASCII byte.
inline void regroup(ImGuiInputTextCallbackData& d,std::string_view before,
                    bool backspace,bool del,const NumberStyle& f){
    string text(d.Buf,size_t(d.BufTextLen));
    int cursor=d.CursorPos,start=d.SelectionStart,end=d.SelectionEnd;
    // A separator is generated. Deleting at its edge removes the adjacent
    // digit instead of immediately putting the deleted separator back.
    if((backspace || del) && before.size()==text.size()+1 && size_t(cursor)<before.size() &&
       before[cursor]==f.group && text.compare(0,cursor,before.substr(0,cursor))==0 &&
       text.compare(cursor,string::npos,before.substr(cursor+1))==0){
        int at=cursor-int(backspace);
        if(at>=0 && size_t(at)<text.size() && text[at]>='0' && text[at]<='9'){
            text.erase(size_t(at),1);cursor=start=end=at;
        }
    }
    size_t whole=std::min(text.find(f.decimal),text.size());
    string digits;
    for(size_t i=0;i<text.size();i++){
        if(i==whole || (i<whole && text[i]==f.group))continue;
        if(text[i]<'0' || text[i]>'9')return;
        if(i<whole)digits+=text[i];
    }
    // Reject malformed pasted groups, so a decimal from a different region
    // cannot silently become a hundred times the intended amount.
    if(whole!=digits.size() && grouped(digits,f)!=text.substr(0,whole)){
        size_t left=0,right=0;
        while(left<std::min(text.size(),before.size()) && text[left]==before[left])++left;
        while(left+right<std::min(text.size(),before.size()) &&
              text[text.size()-1-right]==before[before.size()-1-right])++right;
        if(text.find(f.group,left)<text.size()-right)return;
        Cash old=0;
        if(!parse(before,ceiling,old,f))return;
    }
    int skip=0;
    while(size_t(skip+1)<digits.size() && digits[skip]=='0')++skip;
    string result=grouped(digits.substr(skip),f);
    auto position=[&](int old){
        if(old>=int(whole))return int(result.size())+old-int(whole);
        int n=-skip;
        for(int i=0;i<old;i++)n+=text[i]!=f.group;
        int pos=0;
        while(n>0 && pos<int(result.size()))n-=result[pos++]!=f.group;
        if(old>0 && text[old-1]==f.group && pos<int(result.size()) && result[pos]==f.group)++pos;
        return pos;
    };
    int newCursor=position(cursor),newStart=position(start),newEnd=position(end);
    result+=text.substr(whole);
    if(result.size()>=size_t(d.BufSize) || result==d.Buf)return;
    memcpy(d.Buf,result.c_str(),result.size()+1);
    d.BufTextLen=int(result.size());d.BufDirty=true;
    d.CursorPos=newCursor;d.SelectionStart=newStart;d.SelectionEnd=newEnd;
}
inline int editAmount(ImGuiInputTextCallbackData* d){
    const auto& f=numbers();
    if(d->EventFlag==ImGuiInputTextFlags_CallbackCharFilter){
        auto& c=d->EventChar;
        if(f.group==' ' && (c==0x00a0 || c==0x202f))c=' ';
        if(f.group=='\'' && c==0x2019)c='\'';
        return !((c>='0' && c<='9') || c==f.decimal || c==f.group);
    }
    if(d->EventFlag==ImGuiInputTextFlags_CallbackEdit)
        regroup(*d,static_cast<const char*>(d->UserData),ImGui::IsKeyDown(ImGuiKey_Backspace),
                ImGui::IsKeyDown(ImGuiKey_Delete),f);
    return 0;
}
}
