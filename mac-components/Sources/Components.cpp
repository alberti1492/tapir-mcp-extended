#include "Components.hpp"
#include "Location.hpp"
#include "Name.hpp"
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <memory>

namespace VC {
namespace fs=std::filesystem;
namespace {
constexpr GSFlags Marker=0x56435031;
struct Failure : std::runtime_error { GSErrCode code; Failure(GSErrCode c,const std::string& m):std::runtime_error(m),code(c){} };
void Check(GSErrCode e,const char* message) { if(e!=NoError)throw Failure(e,message); }
std::string Text(const GS::UniString& s) {return s.ToCStr(CC_UTF8).Get();}
GS::UniString Uni(const std::string& s) {return GS::UniString(s.c_str(),CC_UTF8);}
std::string Id(const API_Guid& g) {return Text(APIGuidToString(g));}
API_Guid Guid(const std::string& s) {return APIGuidFromString(s.c_str());}
std::string NewId() {GS::Guid g;g.Generate();return Text(g.ToUniString());}
fs::path Path(const std::string& p) {return fs::u8path(p);}
std::string PathText(const fs::path& p) {auto s=p.u8string();return std::string(s.begin(),s.end());}
std::string LocationText(const IO::Location& p) {GS::UniString out;p.ToPath(&out);return Text(out);}
struct Runtime { Library library;std::map<std::string,API_Guid> nodes; };
std::deque<Request> pending;
bool busy=false;
std::set<std::string> observed;
struct EditSession {
    std::string definition;
    API_Element original{};
    std::set<std::string> before, members;
    fs::path journal;
};
std::unique_ptr<EditSession> editing;
fs::path Assets();
fs::path ExistingAssets() {
    API_ProjectInfo p;if(ACAPI_ProjectOperation_Project(&p)!=NoError||p.untitled||p.teamwork||!p.location)return {};
    const auto project=Path(LocationText(*p.location));return project.parent_path()/(project.stem().string()+".components");
}
void StoreRecord(const Definition& d) {
    const auto folder=Assets();const auto dest=folder/(d.id+".vcomp"),temp=folder/(d.id+".vcomp.pending");
    {std::ofstream f(temp);f.imbue(std::locale::classic());f<<std::quoted(d.name)<<'\n'<<std::quoted(PathText(Path(d.path).filename()))<<'\n'<<Encode(d);if(!f)throw Failure(APIERR_GENERAL,"Komponentenregister konnte nicht geschrieben werden.");}
    fs::rename(temp,dest);
}

API_Element Element(API_Guid guid) {API_Element e{};e.header.guid=guid;Check(ACAPI_Element_Get(&e),"Element nicht mehr vorhanden.");return e;}
bool ReadDefinition(API_HotlinkNode& node,Definition& d) {
    if(node.userData.flags!=Marker||node.userData.dataVersion!=2||node.userData.data==nullptr)return false;
    const auto size=BMGetPtrSize(node.userData.data);
    if(size<=0||size>1024*1024)return false;
    d=Decode(std::string(node.userData.data,static_cast<std::size_t>(size)));
    d.name=Text(GS::UniString(node.name));
    if(node.sourceLocation)d.path=LocationText(*node.sourceLocation);
    return true;
}
Runtime Load() {
    Runtime r;API_HotlinkTypeID type=APIHotlink_Module;GS::Array<API_Guid> ids;bool all=true;
    Check(ACAPI_Hotlink_GetHotlinkNodes(&type,&ids,&all),"Komponentenbibliothek konnte nicht gelesen werden.");
    for(const auto& id:ids) {
        API_HotlinkNode node{};node.guid=id;Definition d;
        if(ACAPI_Hotlink_GetHotlinkNode(&node,&all)!=NoError)continue;
        if(ReadDefinition(node,d)&&d.canonicalNode==Id(id)) {r.nodes[d.id]=id;r.library[d.id]=std::move(d);}
    }
    // Archicad may purge unused hotlink nodes. Keep definitions with zero
    // instances independently, and lazily recreate their cache on placement.
    const auto folder=ExistingAssets();
    if(!folder.empty()&&fs::exists(folder))for(const auto& entry:fs::directory_iterator(folder)) {
        if(entry.path().extension()!=".vcomp")continue;
        std::ifstream f(entry.path());std::string name,path;f>>std::quoted(name)>>std::quoted(path);f.ignore(1,'\n');
        const std::string data((std::istreambuf_iterator<char>(f)),{});auto d=Decode(data);d.name=name;d.path=PathText(folder/Path(path).filename());
        if(d.id!=entry.path().stem().string())throw Failure(APIERR_BADPARS,"Komponentenregister hat eine abweichende ID.");
        r.library[d.id]=std::move(d);
    }
    return r;
}
std::set<std::string> AllElements() {
    std::set<std::string> out;GS::Array<API_Guid> ids;
    Check(ACAPI_Element_GetElemList(API_ZombieElemID,&ids),"Elementbestand konnte nicht gelesen werden.");
    for(const auto& id:ids)out.insert(Id(id));return out;
}
bool ModelWindow() {
    API_WindowInfo w{};
    return ACAPI_Window_GetCurrentWindow(&w)==NoError&&(w.typeID==APIWind_FloorPlanID||w.typeID==APIWind_3DModelID);
}
API_Guid Top(API_Guid id) {
    std::set<std::string> seen;
    while(seen.insert(Id(id)).second) {
        const auto e=Element(id);
        if(e.header.hotlinkGuid==APINULLGuid)return id;
        id=e.header.hotlinkGuid;
    }
    throw Failure(APIERR_BADPARS,"Zyklische Hotlink-Zuordnung.");
}
GS::Array<API_Guid> Selection() {
    API_SelectionInfo info{};GS::Array<API_Neig> selected;
    const auto err=ACAPI_Selection_Get(&info,&selected,false,false);
    if(info.marquee.coords)BMKillHandle(reinterpret_cast<GSHandle*>(&info.marquee.coords));
    if(err==APIERR_NOSEL)return {};
    Check(err,"Auswahl konnte nicht gelesen werden.");
    std::set<std::string> distinct;GS::Array<API_Guid> ids;
    for(const auto& n:selected) {auto id=Top(n.guid);if(distinct.insert(Id(id)).second)ids.Push(id);}
    return ids;
}
GS::Array<API_Guid> Proxies(API_Guid instance);
bool Select(const GS::Array<API_Guid>& ids) {
    GS::Array<API_Neig> neigs;
    for(const auto& id:ids) {
        auto e=Element(id);
        if(e.header.type.typeID==API_HotlinkID) {
            for(const auto& proxy:Proxies(id))neigs.Push(API_Neig(proxy));
        } else neigs.Push(API_Neig(id));
    }
    if(ACAPI_Selection_DeselectAll()!=NoError)return false;
    // Archicad rejects a single batch containing several proxies of the same
    // hotlink/group (-7001), although selecting them individually succeeds.
    bool selected=true;
    for(const auto& neig:neigs)if(ACAPI_Selection_Select({neig},true)!=NoError)selected=false;
    // Selection is a UI follow-up, never turn an already committed model change
    // into a false failure that could cause the caller to create a duplicate.
    if(!selected)ACAPI_WriteReport("Viewport Components: Modellvorgang abgeschlossen; Auswahl nicht vollstaendig gesetzt.",false);
    return selected;
}
API_Element SelectedInstance(const Request& req) {
    GS::Array<API_Guid> ids;
    if(!req.id.empty()) {
        auto requested=Element(Guid(req.id));
        if(requested.header.hotlinkGuid!=APINULLGuid)throw Failure(APIERR_REFUSEDCMD,"Diese Instanz liegt innerhalb einer anderen Komponente. Zuerst die Oberkomponente bearbeiten oder aufloesen.");
        ids.Push(requested.header.guid);
    } else ids=Selection();
    if(ids.GetSize()!=1)throw Failure(APIERR_BADPARS,"Bitte genau eine Komponenteninstanz auswaehlen.");
    auto e=Element(ids[0]);
    if(e.header.type.typeID!=API_HotlinkID)throw Failure(APIERR_BADELEMENTTYPE,"Die Auswahl ist keine Komponenteninstanz.");
    API_HotlinkNode node{};node.guid=e.hotlink.hotlinkNodeGuid;bool all=true;Definition d;
    Check(ACAPI_Hotlink_GetHotlinkNode(&node,&all),"Komponentendefinition fehlt.");
    if(!ReadDefinition(node,d))throw Failure(APIERR_BADPARS,"Dieser Hotlink wird nicht von Viewport Components verwaltet.");
    return e;
}
std::string DefinitionId(const API_Element& e) {
    API_HotlinkNode node{};node.guid=e.hotlink.hotlinkNodeGuid;bool all=true;Definition d;
    Check(ACAPI_Hotlink_GetHotlinkNode(&node,&all),"Komponentendefinition fehlt.");
    if(!ReadDefinition(node,d))throw Failure(APIERR_BADPARS,"Fremde Hotlinks koennen nicht verschachtelt werden.");
    return d.id;
}
using InstanceIndex=std::map<std::string,std::vector<API_Element>>;
InstanceIndex IndexInstances(const Runtime& r) {
    InstanceIndex result;GS::Array<API_Guid> ids;
    Check(ACAPI_Element_GetElemList(API_HotlinkID,&ids),"Instanzen konnten nicht gelesen werden.");
    std::map<std::string,std::string> nodeDefinitions;
    for(const auto& id:ids) {
        const auto element=Element(id);const auto key=Id(element.hotlink.hotlinkNodeGuid);
        auto found=nodeDefinitions.find(key);
        if(found==nodeDefinitions.end()) {
            API_HotlinkNode node{};node.guid=element.hotlink.hotlinkNodeGuid;bool all=true;Definition def;
            if(ACAPI_Hotlink_GetHotlinkNode(&node,&all)!=NoError||!ReadDefinition(node,def))nodeDefinitions[key]="";
            else nodeDefinitions[key]=def.id;
            found=nodeDefinitions.find(key);
        }
        if(r.library.count(found->second)) {
            result[found->second].push_back(element);
            if(observed.insert(Id(id)).second)ACAPI_Element_AttachObserver(id);
        }
    }
    return result;
}
std::vector<std::string> Children(const GS::Array<API_Guid>& ids) {
    std::set<std::string> unique;
    for(const auto& id:ids){auto e=Element(id);if(e.header.type.typeID==API_HotlinkID)unique.insert(DefinitionId(e));}
    return {unique.begin(),unique.end()};
}
fs::path Assets() {
    API_ProjectInfo p;
    Check(ACAPI_ProjectOperation_Project(&p),"Kein geoeffnetes Projekt.");
    if(p.untitled||p.location==nullptr||p.teamwork)throw Failure(APIERR_BADPARS,"Bitte zuerst eine lokale PLN-Datei speichern. Teamwork ist im Prototyp gesperrt.");
    auto project=Path(LocationText(*p.location));
    const auto folder=project.parent_path()/(project.stem().string()+".components");
    fs::create_directories(folder);return folder;
}
Point Pick(const Request& req) {
    if(req.explicitOrigin)return req.origin;
    API_GetPointType input{};std::strncpy(input.prompt,"Einfuegepunkt der Komponente anklicken",sizeof(input.prompt)-1);
    Check(ACAPI_UserInput_GetPoint(&input),"Punkteingabe abgebrochen.");
    return {input.pos.x,input.pos.y,input.pos.z};
}
void Export(const GS::Array<API_Guid>& ids,const fs::path& path) {
    if(ids.IsEmpty())throw Failure(APIERR_BADPARS,"Die Komponente enthaelt keine Elemente.");
    GS::Array<API_Elem_Head> heads;
    for(const auto& id:ids){auto e=Element(id);heads.Push(e.header);}
    // Native .mod export requires a floor-plan/model database. Restore the exact
    // originating window, including 3D, on every return and exception.
    API_WindowInfo previous{};Check(ACAPI_Window_GetCurrentWindow(&previous),"Aktuelles Fenster unbekannt.");
    struct Restore {API_WindowInfo w;bool changed=false;~Restore(){if(changed)ACAPI_Window_ChangeWindow(&w);}} restore{previous};
    if(previous.typeID!=APIWind_FloorPlanID) {
        API_WindowInfo plan{};plan.typeID=APIWind_FloorPlanID;
        Check(ACAPI_Window_ChangeWindow(&plan),"Grundriss fuer Modulspeicherung nicht verfuegbar.");restore.changed=true;
    }
    IO::Location location(Uni(PathText(path)));
    Check(ACAPI_ProjectOperation_SaveAsModuleFile(&location,&heads),"Moduldatei konnte nicht geschrieben werden. Originalelemente bleiben erhalten.");
    if(!fs::is_regular_file(path)||fs::file_size(path)==0)throw Failure(APIERR_GENERAL,"Die exportierte Moduldatei ist leer.");
}
void FillData(API_HotlinkNode& node,const Definition& d) {
    const auto encoded=Encode(d);
    if(node.userData.data)BMKillPtr(&node.userData.data);
    node.userData.data=BMAllocatePtr(encoded.size(),ALLOCATE_CLEAR,0);
    if(node.userData.data==nullptr)throw Failure(APIERR_MEMFULL,"Nicht genug Speicher.");
    std::memcpy(node.userData.data,encoded.data(),encoded.size());
    node.userData.dataVersion=2;node.userData.platformSign=GS::Act_Platform_Sign;node.userData.flags=Marker;
}
API_Guid NewNode(Definition& d,bool temporary=false) {
    API_HotlinkNode node{};node.type=APIHotlink_Module;node.storyRangeType=APIHotlink_AllStories;
    node.sourceLocation=new IO::Location(Uni(d.path));
    GS::ucsncpy(node.name,Uni(d.name).ToUStr(),API_UniLongNameLen-1);
    Check(ACAPI_Hotlink_GetHotlinkStoryInfo(&node),"Geschosse der Moduldatei konnten nicht gelesen werden.");
    Check(ACAPI_Hotlink_CreateHotlinkNode(&node),"Komponentendefinition konnte nicht angelegt werden.");
    if(d.id.empty()||d.id=="pending")d.id=Id(node.guid);
    d.canonicalNode=temporary?std::string():Id(node.guid);FillData(node,d);
    Check(ACAPI_Hotlink_ModifyHotlinkNode(&node),"Komponentendaten konnten nicht gespeichert werden. Modul bleibt zur Wiederherstellung erhalten.");
    Check(ACAPI_Hotlink_UpdateHotlinkCache(&node.guid),"Komponentencache konnte nicht aufgebaut werden. Modul bleibt erhalten.");
    if(!temporary)StoreRecord(d);
    return node.guid;
}
API_Guid EnsureNode(Runtime& r,const std::string& id) {
    auto& d=r.library.at(id);
    if(!fs::is_regular_file(Path(d.path)))throw Failure(APIERR_BADPARS,"Die zugehoerige .mod-Datei fehlt im .components-Ordner. Keine Modelldaten wurden ersetzt.");
    if(!r.nodes.count(id)){const auto node=NewNode(d);r.nodes[id]=node;return node;}
    API_HotlinkNode node{};node.guid=r.nodes.at(id);bool all=true;
    Check(ACAPI_Hotlink_GetHotlinkNode(&node,&all),"Komponentencache fehlt.");
    if(!node.sourceLocation||Path(LocationText(*node.sourceLocation))!=Path(d.path)) {
        delete node.sourceLocation;node.sourceLocation=new IO::Location(Uni(d.path));
        FillData(node,d);Check(ACAPI_Hotlink_ModifyHotlinkNode(&node),"Lokale Moduldatei konnte nicht verbunden werden.");
        Check(ACAPI_Hotlink_UpdateHotlinkCache(&node.guid),"Lokale Moduldatei konnte nicht geladen werden.");
    }
    return node.guid;
}
Matrix MatrixOf(const API_Element& e) {Matrix m{};std::copy(e.hotlink.transformation.tmx,e.hotlink.transformation.tmx+12,m.begin());return m;}
API_Element Instance(API_Guid node,const Matrix& matrix,const API_Element* original=nullptr) {
    API_Element e{};
    if(original){e=*original;e.header.guid=APINULLGuid;e.header.hotlinkGuid=APINULLGuid;e.hotlink.hotlinkGroupGuid=APINULLGuid;}
    else {e.header.type=API_HotlinkID;Check(ACAPI_Element_GetDefaults(&e,nullptr),"Hotlink-Standardeinstellungen fehlen.");e.hotlink.floorDifference=0;e.hotlink.adjustLevelDiffs=false;}
    e.hotlink.type=APIHotlink_Module;e.hotlink.hotlinkNodeGuid=node;e.hotlink.skipNested=false;
    std::copy(matrix.begin(),matrix.end(),e.hotlink.transformation.tmx);
    return e;
}
GS::Array<API_Guid> Proxies(API_Guid instance) {
    GS::HashTable<API_Guid,API_Guid> table;GS::Array<API_Guid> out;
    Check(ACAPI_Hotlink_GetHotlinkProxyElementTable(&instance,&table),"Komponenteninhalt konnte nicht geprueft werden.");
    for(const auto& pair:table)out.Push(pair.key);
    return out;
}
// ACAPI_Element_Delete reports NoError for a Hotlink owner without deleting it.
// Deleting its proxy model elements removes exactly that instance. Verify the
// requested owners disappeared after Archicad commits its deferred deletions.
std::vector<API_Guid> pendingDeletionChecks;
void DeleteVerified(const GS::Array<API_Guid>& ids) {
    GS::Array<API_Guid> targets;std::set<std::string> seen;
    for(const auto& id:ids) {
        auto e=Element(id);
        if(e.header.type.typeID==API_HotlinkID) {
            auto proxies=Proxies(id);
            if(proxies.IsEmpty())throw Failure(APIERR_REFUSEDCMD,"Leere Hotlink-Instanz kann nicht sicher entfernt werden.");
            for(const auto& proxy:proxies)if(seen.insert(Id(proxy)).second)targets.Push(proxy);
        } else if(seen.insert(Id(id)).second)targets.Push(id);
    }
    if(!targets.IsEmpty())Check(ACAPI_Element_Delete(targets),"Elemente konnten nicht entfernt werden.");
    for(const auto& id:ids)pendingDeletionChecks.push_back(id);
}
template<class F>void Undo(const char* title,F work) {
    auto outerChecks=std::move(pendingDeletionChecks);pendingDeletionChecks.clear();
    std::exception_ptr failure;
    const auto err=ACAPI_CallUndoableCommand(Uni(title),[&]()->GSErrCode{
        try {work();return NoError;}catch(...){failure=std::current_exception();return APIERR_GENERAL;}
    });
    auto checks=std::move(pendingDeletionChecks);pendingDeletionChecks=std::move(outerChecks);
    if(failure)std::rethrow_exception(failure);
    Check(err,"Archicad hat den Modellvorgang zurueckgewiesen.");
    // Hotlink headers can still be readable inside the undo callback after
    // their proxies were deleted. Only the committed inventory is authoritative.
    if(!checks.empty()) {
        const auto remaining=AllElements();
        for(const auto& id:checks)if(remaining.count(Id(id)))throw Failure(APIERR_GENERAL,"Nachpruefung: Archicad hat nicht alle ersetzten Elemente entfernt. Vorgang nicht wiederholen; Modellbestand zuerst pruefen.");
    }
}
void RequireNoEdit(){if(editing)throw Failure(APIERR_REFUSEDCMD,"Zuerst die laufende Komponentenbearbeitung uebernehmen oder verwerfen.");}
GS::Array<API_Guid> ExistingTop(const std::set<std::string>& ids) {
    GS::Array<API_Guid> result;
    for(const auto& id:ids){API_Element e{};e.header.guid=Guid(id);if(ACAPI_Element_Get(&e)==NoError&&e.header.hotlinkGuid==APINULLGuid)result.Push(e.header.guid);}
    return result;
}
GS::Array<API_Guid> EditContents() {
    if(!editing)throw Failure(APIERR_BADPARS,"Keine aktive Bearbeitung.");
    auto ids=editing->members;
    for(const auto& id:AllElements())if(!editing->before.count(id))ids.insert(id);
    return ExistingTop(ids);
}
void GuardEditSelection(const GS::Array<API_Guid>& selected) {
    if(!editing)return;
    std::set<std::string> allowed;for(const auto& id:EditContents())allowed.insert(Id(id));
    for(const auto& id:selected)if(!allowed.count(Id(id)))throw Failure(APIERR_REFUSEDCMD,"Die Auswahl liegt ausserhalb der laufenden Komponentenbearbeitung.");
}
void ValidateEditReplacement(Library lib,const GS::Array<API_Guid>& remove,const std::string& newChild) {
    if(!editing)return;
    std::set<std::string> removed;for(const auto& id:remove)removed.insert(Id(id));
    GS::Array<API_Guid> remaining;for(const auto& id:EditContents())if(!removed.count(Id(id)))remaining.Push(id);
    auto children=Children(remaining);if(!newChild.empty())children.push_back(newChild);
    lib.at(editing->definition).children=std::move(children);Validate(lib);
}
void SaveJournal() {
    EditRecord record;record.definition=editing->definition;record.original=Id(editing->original.header.guid);
    record.floor=editing->original.header.floorInd;record.layer=editing->original.header.layer.ToInt32_Deprecated();
    const auto& h=editing->original.hotlink;
    record.options={h.skipNested,h.suspendFixAngle,h.ignoreTopFloorLinks,h.relinkWallOpenings,h.adjustLevelDiffs};
    record.before=editing->before;record.members=editing->members;
    const auto temp=editing->journal.string()+".pending";
    {std::ofstream f(temp);f<<EncodeEdit(record);if(!f)throw Failure(APIERR_GENERAL,"Bearbeitungsjournal konnte nicht gespeichert werden.");}
    fs::rename(temp,editing->journal);
}
void RecoverJournal() {
    if(editing) {
        API_Element prior{};prior.header.guid=editing->original.header.guid;
        if(ACAPI_Element_Get(&prior)==NoError&&prior.header.type.typeID==API_HotlinkID&&DefinitionId(prior)==editing->definition) {
            const auto journal=editing->journal;editing.reset();
            if(fs::exists(journal))fs::rename(journal,journal.string()+".stale-"+NewId());
        }
        return;
    }
    API_ProjectInfo p;if(ACAPI_ProjectOperation_Project(&p)!=NoError||p.untitled||p.teamwork||!p.location)return;
    const auto project=Path(LocationText(*p.location));
    const auto journal=project.parent_path()/(project.stem().string()+".components")/"active-edit.txt";
    if(!fs::exists(journal))return;
    std::ifstream f(journal);const std::string bytes((std::istreambuf_iterator<char>(f)),{});const auto record=DecodeEdit(bytes);
    auto runtime=Load();if(!runtime.library.count(record.definition))throw Failure(APIERR_BADID,"Bearbeitungsjournal gehoert zu einer fehlenden Definition. Quelldateien und Journal bleiben unveraendert.");
    EnsureNode(runtime,record.definition);
    API_Element prior{};prior.header.guid=Guid(record.original);
    if(ACAPI_Element_Get(&prior)==NoError&&prior.header.type.typeID==API_HotlinkID&&DefinitionId(prior)==record.definition) {
        // The project was closed without saving, or opening the editor was
        // undone. Preserve the old journal as evidence, not an active session.
        fs::rename(journal,journal.string()+".stale-"+NewId());return;
    }
    auto session=std::make_unique<EditSession>();session->definition=record.definition;
    session->original=Instance(runtime.nodes.at(record.definition),Identity());
    session->original.header.guid=Guid(record.original);session->original.header.floorInd=static_cast<short>(record.floor);
    session->original.header.layer=ACAPI_CreateAttributeIndex(record.layer);
    auto& h=session->original.hotlink;h.skipNested=record.options[0];h.suspendFixAngle=record.options[1];h.ignoreTopFloorLinks=record.options[2];h.relinkWallOpenings=record.options[3];h.adjustLevelDiffs=record.options[4];
    session->before=record.before;session->members=record.members;session->journal=journal;editing=std::move(session);
}
API_Element DetachOne(const API_Element& original,bool forEdit,GS::Array<API_Guid>& loose) {
    auto runtime=Load();const auto key=DefinitionId(original);auto d=runtime.library.at(key);
    const auto temp=Assets()/(NewId()+".mod");fs::copy_file(Path(d.path),temp);
    d.path=PathText(temp);d.name+=" - Arbeitskopie";d.id="pending";
    const auto node=NewNode(d,true);auto replacement=Instance(node,MatrixOf(original),&original);
    // All node-wide operations are restricted to a new node with ONE instance.
    // Never break the shared definition: that would dissolve every copy.
    Undo(forEdit?"Komponente zur Bearbeitung oeffnen":"Eine Komponente aufloesen",[&]{
        Check(ACAPI_Element_Create(&replacement,nullptr),"Arbeitsinstanz konnte nicht angelegt werden.");
        auto content=Proxies(replacement.header.guid);
        if(content.IsEmpty())throw Failure(APIERR_GENERAL,"Arbeitsinstanz ist leer; Original bleibt erhalten.");
        Check(ACAPI_Hotlink_BreakHotlinkNode(&node),"Arbeitsinstanz konnte nicht aufgeloest werden.");
        std::set<std::string> keys;for(const auto& id:content)keys.insert(Id(id));loose=ExistingTop(keys);
        if(loose.IsEmpty())throw Failure(APIERR_GENERAL,"Keine losen Elemente nach Aufloesen; Original bleibt erhalten.");
        GS::Array<API_Guid> old{original.header.guid};DeleteVerified(old);
    });
    Select(loose);return replacement;
}
GS::ObjectState Run(const Request& req) {
    if(!ModelWindow()&&req.action!=Action::List&&req.action!=Action::Refresh)throw Failure(APIERR_BADWINDOW,"Bitte Grundriss oder 3D-Modell aktivieren.");
    RecoverJournal();
    GS::ObjectState answer("success",true,"version","0.1.0","buildId","viewport-components-20261021.4","usingDemoIds",VC_USING_DEMO_IDS!=0);
    if(req.action==Action::List||req.action==Action::Refresh) {
        const auto r=Load();auto index=IndexInstances(r);const auto& list=answer.AddList<GS::ObjectState>("definitions");
        for(const auto& [id,d]:r.library) {
            GS::ObjectState row("id",Uni(id),"name",Uni(d.name),"depth",Depth(r.library,id),"source",Uni(d.path));
            const auto& children=row.AddList<GS::UniString>("children");for(const auto& child:d.children)children(Uni(child));
            const auto& placed=row.AddList<GS::ObjectState>("instances");
            for(const auto& e:index[id]){auto p=Transform(MatrixOf(e),d.anchor);placed(GS::ObjectState("id",APIGuidToString(e.header.guid),"x",p[0],"y",p[1],"z",p[2],"nested",e.header.hotlinkGuid!=APINULLGuid));}
            row.Add("instanceCount",static_cast<USize>(index[id].size()));list(row);
        }
        answer.Add("editing",editing!=nullptr);
        if(editing){answer.Add("editingDefinitionId",Uni(editing->definition));answer.Add("editingName",Uni(r.library.at(editing->definition).name));}
        return answer;
    }
    if(req.action==Action::Create) {
        const auto ids=Selection();if(ids.IsEmpty())throw Failure(APIERR_BADPARS,"Zuerst native Elemente oder Komponenten auswaehlen.");GuardEditSelection(ids);
        auto r=Load();Definition d;d.id="pending";d.name=req.name.empty()?"Komponente "+std::to_string(r.library.size()+1):req.name;
        if(d.name.find_first_of("\r\n")!=std::string::npos)throw Failure(APIERR_BADPARS,"Ungueltiger Name.");
        d.anchor=Pick(req);d.children=Children(ids);auto preview=r.library;preview[d.id]=d;Validate(preview);ValidateEditReplacement(preview,ids,d.id);
        for(const auto& child:d.children)EnsureNode(r,child);
        const auto path=Assets()/(NewId()+".mod");Export(ids,path);d.path=PathText(path);const auto node=NewNode(d);
        auto instance=Instance(node,Identity());
        Undo("Komponente erstellen",[&]{
            Check(ACAPI_Element_Create(&instance,nullptr),"Komponente konnte nicht platziert werden.");
            if(Proxies(instance.header.guid).IsEmpty())throw Failure(APIERR_GENERAL,"Neue Instanz ist leer; Originale bleiben erhalten.");
            DeleteVerified(ids);
        });
        Select({instance.header.guid});answer.Add("definitionId",Uni(d.id));answer.Add("instanceId",APIGuidToString(instance.header.guid));return answer;
    }
    if(req.action==Action::Place) {
        auto r=Load();const auto it=r.library.find(req.id);
        if(it==r.library.end())throw Failure(APIERR_BADID,"Komponente nicht gefunden.");
        ValidateEditReplacement(r.library,{},req.id);
        EnsureNode(r,req.id);
        const auto p=Pick(req);auto m=Identity();for(int i=0;i<3;++i)m[4*i+3]=p[i]-it->second.anchor[i];
        auto e=Instance(r.nodes.at(req.id),m);Undo("Komponente platzieren",[&]{Check(ACAPI_Element_Create(&e,nullptr),"Platzierung fehlgeschlagen.");});
        Select({e.header.guid});answer.Add("instanceId",APIGuidToString(e.header.guid));return answer;
    }
    if(req.action==Action::Select) {
        auto r=Load();GS::Array<API_Guid> ids;
        if(r.library.count(req.id)){auto index=IndexInstances(r);for(const auto& e:index[req.id])ids.Push(e.header.guid);}
        else ids.Push(Guid(req.id));if(!Select(ids))throw Failure(APIERR_GENERAL,"Auswahl konnte nicht vollstaendig gesetzt werden.");return answer;
    }
    if(req.action==Action::Unique) {
        const auto original=SelectedInstance(req);GuardEditSelection({original.header.guid});auto r=Load();const auto defId=DefinitionId(original);EnsureNode(r,defId);auto d=r.library.at(defId);
        auto preview=r.library;auto proposed=d;proposed.id="pending";preview[proposed.id]=proposed;ValidateEditReplacement(preview,{original.header.guid},proposed.id);
        const auto path=Assets()/(NewId()+".mod");fs::copy_file(Path(d.path),path);d.path=PathText(path);d.name=req.name.empty()?d.name+" - einzigartig":req.name;d.id="pending";
        if(d.name.find_first_of("\r\n")!=std::string::npos)throw Failure(APIERR_BADPARS,"Ungueltiger Name.");
        const auto node=NewNode(d);auto e=Instance(node,MatrixOf(original),&original);
        Undo("Eine Komponente einzigartig machen",[&]{
            Check(ACAPI_Element_Create(&e,nullptr),"Neue Instanz konnte nicht erstellt werden.");
            if(Proxies(e.header.guid).IsEmpty())throw Failure(APIERR_GENERAL,"Neue Instanz ist leer; Original bleibt erhalten.");
            DeleteVerified({original.header.guid});
        });
        Select({e.header.guid});answer.Add("definitionId",Uni(d.id));answer.Add("instanceId",APIGuidToString(e.header.guid));return answer;
    }
    if(req.action==Action::Explode) {
        const auto e=SelectedInstance(req);GuardEditSelection({e.header.guid});GS::Array<API_Guid> loose;DetachOne(e,false,loose);
        answer.Add("elementCount",loose.GetSize());return answer;
    }
    if(req.action==Action::BeginEdit) {
        RequireNoEdit();const auto original=SelectedInstance(req);
        // The first prototype edits the canonical source frame only. Refuse
        // transformed copies rather than corrupting nested module placements.
        if(!IsIdentity(MatrixOf(original))||original.hotlink.floorDifference!=0)
            throw Failure(APIERR_REFUSEDCMD,"Prototyp: Bearbeiten nur an der unverschobenen Originalinstanz. Kopieren/Drehen/Spiegeln und Einzigartig/Aufloesen funktionieren davon unabhaengig.");
        const auto folder=Assets();if(fs::exists(folder/"active-edit.txt"))throw Failure(APIERR_REFUSEDCMD,"Ein Bearbeitungsjournal liegt vor. Vor einer neuen Bearbeitung zuerst den Wiederherstellungsstand klaeren.");
        auto session=std::make_unique<EditSession>();session->definition=DefinitionId(original);session->original=original;session->before=AllElements();session->journal=folder/"active-edit.txt";
        GS::Array<API_Guid> loose;DetachOne(original,true,loose);
        for(const auto& id:loose)session->members.insert(Id(id));
        // Replace baseline after detach so proxies, groups and temporary caches
        // from the operation cannot be mistaken for newly authored elements.
        session->before=AllElements();editing=std::move(session);SaveJournal();
        answer.Add("editing",true);return answer;
    }
    if(req.action==Action::CancelEdit) {
        if(!editing)throw Failure(APIERR_BADPARS,"Keine aktive Bearbeitung.");
        auto r=Load();auto contents=EditContents();auto original=editing->original;original.header.guid=APINULLGuid;original.hotlink.hotlinkGroupGuid=APINULLGuid;
        Undo("Komponentenbearbeitung verwerfen",[&]{
            Check(ACAPI_Element_Create(&original,nullptr),"Originalinstanz konnte nicht wiederhergestellt werden.");
            if(!contents.IsEmpty())DeleteVerified(contents);
        });
        fs::remove(editing->journal);editing.reset();Select({original.header.guid});return answer;
    }
    if(req.action==Action::CommitEdit) {
        if(!editing)throw Failure(APIERR_BADPARS,"Keine aktive Bearbeitung.");
        const auto contents=EditContents();if(contents.IsEmpty())throw Failure(APIERR_BADPARS,"Leere Definition wird nicht gespeichert.");
        auto r=Load();EnsureNode(r,editing->definition);auto d=r.library.at(editing->definition);d.children=Children(contents);auto proposed=r.library;proposed[d.id]=d;Validate(proposed);
        const auto stage=Assets()/(NewId()+".mod");Export(contents,stage);
        const auto source=Path(d.path),backup=Assets()/(NewId()+".previous.mod");fs::copy_file(source,backup);
        const auto affected=DependentParents(proposed,d.id);
        // File/cache publication is NOT an Archicad-undoable operation. Keep
        // the prior module immutable as a recovery copy and never replay writes.
        fs::copy_file(stage,source,fs::copy_options::overwrite_existing);
        try {
            for(const auto& id:affected)if(r.nodes.count(id))Check(ACAPI_Hotlink_UpdateHotlinkCache(&r.nodes.at(id)),"Definition konnte nicht vollstaendig aktualisiert werden.");
            API_HotlinkNode node{};node.guid=r.nodes.at(d.id);bool all=true;Check(ACAPI_Hotlink_GetHotlinkNode(&node,&all),"Definition fehlt.");FillData(node,d);Check(ACAPI_Hotlink_ModifyHotlinkNode(&node),"Verschachtelungsdaten konnten nicht aktualisiert werden.");
        } catch(...) {
            fs::copy_file(backup,source,fs::copy_options::overwrite_existing);
            for(const auto& id:affected)if(r.nodes.count(id))ACAPI_Hotlink_UpdateHotlinkCache(&r.nodes.at(id));throw;
        }
        auto replacement=editing->original;replacement.header.guid=APINULLGuid;replacement.hotlink.hotlinkGroupGuid=APINULLGuid;
        try {
            // Persist before replacing the editor; a file error must leave the editor intact.
            StoreRecord(d);
            Undo("Bearbeitungsgeometrie durch Komponente ersetzen",[&]{
                Check(ACAPI_Element_Create(&replacement,nullptr),"Komponenteninstanz konnte nicht zurueckgestellt werden.");
                DeleteVerified(contents);
            });
        } catch(...) {
            const auto failure=std::current_exception();
            try {
                fs::copy_file(backup,source,fs::copy_options::overwrite_existing);
                const auto previous=r.library.at(d.id);
                API_HotlinkNode node{};node.guid=r.nodes.at(d.id);bool all=true;
                Check(ACAPI_Hotlink_GetHotlinkNode(&node,&all),"Ruecksetzen der Definition fehlgeschlagen.");
                FillData(node,previous);Check(ACAPI_Hotlink_ModifyHotlinkNode(&node),"Ruecksetzen der Metadaten fehlgeschlagen.");
                for(const auto& id:affected)if(r.nodes.count(id))Check(ACAPI_Hotlink_UpdateHotlinkCache(&r.nodes.at(id)),"Ruecksetzen eines Caches fehlgeschlagen.");
                StoreRecord(previous);
            } catch(...) {
                throw Failure(APIERR_GENERAL,"Uebernahme und automatische Wiederherstellung fehlgeschlagen. Nicht erneut ausfuehren; Sicherung: "+PathText(backup));
            }
            std::rethrow_exception(failure);
        }
        const auto journal=editing->journal;editing.reset();std::error_code cleanupError;fs::remove(journal,cleanupError);Select({replacement.header.guid});
        answer.Add("definitionUpdateUndoable",false);answer.Add("backup",Uni(PathText(backup)));return answer;
    }
    throw Failure(APIERR_BADPARS,"Unbekannter Komponentenbefehl.");
}
}

void Refresh() {
    try {
        RecoverJournal();
        const auto r=Load();auto index=IndexInstances(r);std::vector<Row> rows;
        for(const auto& [id,d]:r.library) {
            rows.push_back({id,{},d.name,std::to_string(index[id].size())+" Instanzen | "+std::to_string(Depth(r.library,id))+" Verschachtelungen",true});
            unsigned i=0;for(const auto& e:index[id]) {auto p=Transform(MatrixOf(e),d.anchor);std::ostringstream s;s.imbue(std::locale::classic());s<<std::fixed<<std::setprecision(2)<<p[0]<<" / "<<p[1]<<" / "<<p[2]<<" m";if(e.header.hotlinkGuid!=APINULLGuid)s<<" (verschachtelt; lokal)";rows.push_back({id,Id(e.header.guid),"  Instanz "+std::to_string(++i),s.str(),false});}
        }
        DisplayLibrary(rows,editing?"BEARBEITUNG: neue Elemente gehoeren zur Komponente. Uebernehmen oder Verwerfen.":"⌘K erstellen | Kopie/Bewegen/Drehen: native Archicad-Werkzeuge",false);
    } catch(const std::exception& e) {DisplayLibrary({},e.what(),false);}
    SelectionChanged(nullptr);
}
GSErrCode SelectionChanged(const API_Neig*) {
    bool component=false;const bool model=ModelWindow();
    if(model)try {Request r;SelectedInstance(r);component=true;}catch(...){}
    SelectionState(component,model);return NoError;
}
GSErrCode ElementChanged(const API_NotifyElementType* event) {
    // Never alter the model from a notification (especially Undo/Redo).
    // A single deferred read coalesces all native copy/move/delete events.
    if(event&&event->elemHead.type.typeID==API_HotlinkID&&!busy)Queue({Action::Refresh,{},{}});
    return NoError;
}
void Queue(Request request) {
    if(busy||!pending.empty())return;
    pending.push_back(std::move(request));const API_ModulID module{DeveloperID,LocalID};
    const auto error=ACAPI_AddOnAddOnCommunication_CallFromEventLoop(&module,ServiceID,1,nullptr,false,nullptr);
    if(error!=NoError){pending.clear();ShowMessage("Befehl konnte nicht an Archicad uebergeben werden: "+std::to_string(error),true);}
}
GSErrCode Service(GSHandle,GSPtr,bool) {
    if(pending.empty())return NoError;
    auto request=pending.front();pending.pop_front();busy=true;
    try {Run(request);Refresh();if(request.action==Action::List)DisplayLibrary({},"",true);}
    catch(const std::exception& e){ShowMessage(e.what(),true);Refresh();}
    busy=false;return NoError;
}
GS::ObjectState ExecuteJSON(const GS::ObjectState& p) {
    if(busy)return GS::ObjectState("success",false,"message","Ein anderer Komponentenbefehl laeuft.");
    GS::UniString action,id,name;p.Get("action",action);p.Get("id",id);p.Get("name",name);
    const std::map<std::string,Action> actions={{"list",Action::List},{"create",Action::Create},{"place",Action::Place},{"unique",Action::Unique},{"explode",Action::Explode},{"beginEdit",Action::BeginEdit},{"commitEdit",Action::CommitEdit},{"cancelEdit",Action::CancelEdit},{"select",Action::Select}};
    auto found=actions.find(Text(action));if(found==actions.end())return GS::ObjectState("success",false,"message","Unbekannte Aktion.");
    Request req{found->second,Text(id),Text(name)};
    if(const auto* o=p.Get("origin")){req.explicitOrigin=o->Get("x",req.origin[0])&&o->Get("y",req.origin[1])&&o->Get("z",req.origin[2]);}
    busy=true;
    try{auto result=Run(req);Refresh();busy=false;return result;}
    catch(const Failure& e){busy=false;return GS::ObjectState("success",false,"code",e.code,"message",Uni(e.what()));}
    catch(const std::exception& e){busy=false;return GS::ObjectState("success",false,"message",Uni(e.what()));}
}
GSErrCode ProjectChanged(API_NotifyEventID id,Int32) {
    if(id==APINotify_Close||id==APINotify_Open||id==APINotify_New){editing.reset();pending.clear();observed.clear();DisplayLibrary({},"Projekt gewechselt. Bibliothek aktualisieren.",false);}
    if(id==APINotify_AllInputFinished)Queue({Action::Refresh,{},{}});
    return NoError;
}
void Shutdown(){pending.clear();editing.reset();observed.clear();ACAPI_Notification_CatchSelectionChange(nullptr);ACAPI_Element_CatchNewElement(nullptr,nullptr);ACAPI_Element_InstallElementObserver(nullptr);ACAPI_ProjectOperation_CatchProjectEvent(API_AllProjectNotificationMask|APINotify_AllInputFinished,nullptr);}
}
