#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <functional>
#include <iomanip>
#include <locale>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace VC {
using Point = std::array<double, 3>;
using Matrix = std::array<double, 12>;
inline Matrix Identity () { return {1,0,0,0, 0,1,0,0, 0,0,1,0}; }
inline Point Transform (const Matrix& m, Point p) {
    Point out {};
    for (int r=0;r<3;++r) out[r]=m[4*r]*p[0]+m[4*r+1]*p[1]+m[4*r+2]*p[2]+m[4*r+3];
    return out;
}
inline bool IsIdentity (const Matrix& m) {
    const auto id=Identity ();
    for (std::size_t i=0;i<m.size ();++i) if (!std::isfinite(m[i]) || std::abs(m[i]-id[i])>1e-9) return false;
    return true;
}
struct Definition {
    std::string id, name, path;
    Point anchor {};
    std::vector<std::string> children;
    std::string canonicalNode{};
};
using Library = std::map<std::string, Definition>;
// Two nested edges: outer > child > grandchild. Sibling count is unbounded.
inline unsigned Depth (const Library& lib, const std::string& id, std::set<std::string>& visiting) {
    if (!visiting.insert(id).second) throw std::runtime_error("Zyklische Komponenten sind nicht erlaubt.");
    const auto found=lib.find(id);
    if (found==lib.end()) throw std::runtime_error("Eine untergeordnete Komponentendefinition fehlt.");
    unsigned depth=0;
    for (const auto& child:found->second.children) depth=std::max(depth,1+Depth(lib,child,visiting));
    visiting.erase(id); return depth;
}
inline unsigned Depth (const Library& lib, const std::string& id) { std::set<std::string> path;return Depth(lib,id,path); }
inline void Validate (const Library& lib) {
    for (const auto& [id, def]:lib) {
        if (id.empty() || def.name.empty()) throw std::runtime_error("ID und Name dürfen nicht leer sein.");
        for (double x:def.anchor) if (!std::isfinite(x)) throw std::runtime_error("Ungueltiger Einfuegepunkt.");
        if (Depth(lib,id)>2) throw std::runtime_error("Maximal zwei Verschachtelungen: Oberkomponente > Kind > Enkel.");
    }
}
inline std::vector<std::string> DependentParents (const Library& lib, const std::string& id) {
    std::set<std::string> affected {id};
    bool changed=true;
    while(changed) {
        changed=false;
        for(const auto& [key,d]:lib) for(const auto& c:d.children)
            if(affected.count(c) && affected.insert(key).second) changed=true;
    }
    std::vector<std::string> result(affected.begin(),affected.end());
    std::stable_sort(result.begin(),result.end(),[&](const auto& a,const auto& b){return Depth(lib,a)<Depth(lib,b);});
    return result;
}
inline std::string Encode (const Definition& d) {
    std::ostringstream o;o.imbue(std::locale::classic());o<<"VCOMP2\n"<<d.id<<'\n'<<d.canonicalNode<<'\n'<<std::setprecision(17)<<d.anchor[0]<<' '<<d.anchor[1]<<' '<<d.anchor[2]<<'\n';
    for (const auto& c:d.children) o<<c<<'\n';
    return o.str();
}
inline Definition Decode (const std::string& text) {
    std::istringstream s(text);s.imbue(std::locale::classic());std::string magic;Definition d;
    std::getline(s,magic);std::getline(s,d.id);std::getline(s,d.canonicalNode);
    if(magic!="VCOMP2"||d.id.empty()||!(s>>d.anchor[0]>>d.anchor[1]>>d.anchor[2]))throw std::runtime_error("Beschaedigte Komponentendaten.");
    s.ignore(1,'\n');std::string child;
    while(std::getline(s,child))if(!child.empty())d.children.push_back(child);
    for(double x:d.anchor)if(!std::isfinite(x))throw std::runtime_error("Beschaedigter Einfuegepunkt.");
    return d;
}
struct EditRecord {
    std::string definition,original;
    int floor=0,layer=1;
    std::array<bool,5> options{};
    std::set<std::string> before,members;
};
inline std::string EncodeEdit(const EditRecord& r) {
    std::ostringstream s;s.imbue(std::locale::classic());
    s<<"VCOMP_EDIT2\n"<<r.definition<<'\n'<<r.original<<'\n'<<r.floor<<' '<<r.layer;
    for(bool b:r.options)s<<' '<<b;
    s<<'\n';for(const auto& id:r.members)s<<"member "<<id<<'\n';for(const auto& id:r.before)s<<"before "<<id<<'\n';return s.str();
}
inline EditRecord DecodeEdit(const std::string& text) {
    if(text.size()>64*1024*1024)throw std::runtime_error("Bearbeitungsjournal zu gross.");
    std::istringstream s(text);s.imbue(std::locale::classic());std::string magic;EditRecord r;
    std::getline(s,magic);std::getline(s,r.definition);std::getline(s,r.original);
    if(magic!="VCOMP_EDIT2"||r.definition.empty()||r.original.empty()||!(s>>r.floor>>r.layer))throw std::runtime_error("Ungueltiges Bearbeitungsjournal.");
    for(auto& b:r.options) {int v=-1;if(!(s>>v)||(v!=0&&v!=1))throw std::runtime_error("Ungueltige Instanzeinstellungen.");b=v==1;}
    std::string tag,id;while(s>>tag){if(!(s>>id))throw std::runtime_error("Unvollstaendiges Bearbeitungsjournal.");if(tag=="member")r.members.insert(id);else if(tag=="before")r.before.insert(id);else throw std::runtime_error("Unbekannter Journaleintrag.");}
    if(r.members.empty()||r.before.empty())throw std::runtime_error("Unvollstaendiger Wiederherstellungsstand.");return r;
}
}
