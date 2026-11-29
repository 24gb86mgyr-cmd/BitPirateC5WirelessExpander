#pragma once
#include <string>

namespace WexpCommandPolicy {
enum class Action { Native, Remote, ModeWexp, Exit, List, ListLong, ListAll, Version, BadList };
inline std::string trim(const std::string& s) {
    const auto a=s.find_first_not_of(" \t\r\n");
    if(a==std::string::npos) return {};
    return s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);
}
inline std::string lower(std::string s) {
    for(char& c:s) if(c>='A' && c<='Z') c=char(c-'A'+'a');
    return s;
}
struct Decision { Action action; std::string line; };
inline Decision classify(const std::string& raw, bool wexp) {
    const auto line=trim(raw), key=lower(line);
    const auto split=key.find_first_of(" \t");
    const auto root=key.substr(0,split);
    const auto rest=split==std::string::npos?std::string():trim(key.substr(split+1));
    if(root.empty()) return {Action::Native,line};
    if(root=="c5") return {Action::Remote,line};
    if(key=="exit") return {Action::Exit,line};
    if(root=="ls") {
        if(rest.empty()) return {Action::List,line};
        if(rest=="-l") return {Action::ListLong,line};
        if(rest=="-a" || rest=="-al" || rest=="-la") return {Action::ListAll,line};
        if(rest=="-v") return {Action::Version,line};
        return {Action::BadList,line};
    }
    if(root=="mode" || root=="m") {
        if(rest=="26" || rest=="wexp" || rest=="wireless expander" || rest=="wireless_expander")
            return {Action::ModeWexp,line};
        return {Action::Native,line};
    }
    if(root=="help" || root=="h" || root=="?" || root=="alias" || root=="repeat")
        return {Action::Native,line};
    if(wexp) return {Action::Remote,"c5 "+line};
    return {Action::Native,line};
}
} // namespace WexpCommandPolicy
