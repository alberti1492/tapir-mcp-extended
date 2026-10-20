#include "AuthoringCommands.hpp"
#include "GDLAuthoring.hpp"
#ifdef ServerMainVers_2900
#include "BuiltInLibrary.hpp"
#include "GSUnID.hpp"
#include "FileSystem.hpp"
#include "Folder.hpp"
#endif
GS::String CreateGDLObjectsCommand::GetName () const { return "CreateGDLObjects"; }
GS::Optional<GS::UniString> CreateGDLObjectsCommand::GetInputParametersSchema () const { return R"({"type":"object","properties":{"objects":{"type":"array","minItems":1,"items":{"$ref":"#/NativeGDLObject"}}},"required":["objects"],"additionalProperties":false})"; }
GS::String GetLibraryPartDefinitionCommand::GetName () const { return "GetLibraryPartDefinition"; }
GS::Optional<GS::UniString> GetLibraryPartDefinitionCommand::GetInputParametersSchema () const { return R"({"type":"object","properties":{"libraryParts":{"type":"array","minItems":1,"items":{"type":"object","properties":{"libraryPartIndex":{"type":"integer","minimum":1}},"required":["libraryPartIndex"],"additionalProperties":false}}},"required":["libraryParts"],"additionalProperties":false})"; }
GS::String UpdateGDLScriptsCommand::GetName () const { return "UpdateGDLScripts"; }
GS::Optional<GS::UniString> UpdateGDLScriptsCommand::GetInputParametersSchema () const { return R"({"type":"object","properties":{"libraryPartsWithScripts":{"type":"array","minItems":1,"items":{"type":"object","properties":{"libraryPartIndex":{"type":"integer","minimum":1},"scripts":{"$ref":"#/NativeGDLScripts"}},"required":["libraryPartIndex","scripts"],"additionalProperties":false}}},"required":["libraryPartsWithScripts"],"additionalProperties":false})"; }
#ifdef ServerMainVers_2900
namespace {
using namespace GDLAuthoring;
struct ScriptSection { const char* name; GSType type; };
const ScriptSection scriptSections[] = {{"master", API_Sect1DScript}, {"script2D", API_Sect2DScript}, {"script3D", API_Sect3DScript}, {"parameters", API_SectVLScript}, {"interface", API_SectUIScript}, {"properties", API_SectPRScript}};
NativeError Scripts (const GS::ObjectState& scripts) {
 if (auto e = CheckNativeKeys (scripts, {"master", "script2D", "script3D", "parameters", "interface", "properties"}); e.HasValue ()) return e;
 for (const auto& section : scriptSections) if (scripts.Contains (section.name)) {
  GS::UniString text; if (!scripts.Get (section.name, text) || text.GetLength () > 1048576) return NativeInvalid (section.name);
  for (UIndex i = 0; i < text.GetLength (); ++i) if (text[i] == static_cast<GS::uchar_t> (0)) return NativeError ("Script source cannot contain NUL characters.");
 }
 return {};
}
GSErrCode GetScript (Int32 index, GSType type, GS::UniString& text) {
 API_LibPartSection section = {}; section.sectType = type; GSHandle handle = nullptr;
 const auto err = ACAPI_LibraryPart_GetSection (index, &section, &handle, &text);
 if (handle != nullptr) BMKillHandle (&handle); return err;
}
GS::ObjectState Definition (API_LibPart& part) {
 GS::ObjectState result ("libraryPartIndex", part.index, "name", GS::UniString (part.docu_UName), "unID", GS::UniString (part.ownUnID));
 GS::ObjectState scripts, errors;
 for (const auto& section : scriptSections) { GS::UniString text; const auto err = GetScript (part.index, section.type, text); if (err == NoError) scripts.Add (section.name, text); else errors.Add (section.name, err); }
 result.Add ("scripts", scripts); if (!errors.IsEmpty ()) result.Add ("scriptReadErrors", errors);
 double a = 0, b = 0; Int32 count = 0; API_AddParType** parameters = nullptr;
 const auto err = ACAPI_LibraryPart_GetParams (part.index, &a, &b, &count, &parameters);
 const GS::OnExit cleanup ([&] () { ACAPI_DisposeAddParHdl (&parameters); });
 if (err == NoError) {
  result.Add ("a", a); result.Add ("b", b); const auto& list = result.AddList<GS::ObjectState> ("parameters");
  const USize capacity = parameters == nullptr ? 0 : BMGetHandleSize (reinterpret_cast<GSHandle> (parameters))/sizeof (API_AddParType);
  for (UIndex i = 0; i < static_cast<USize> (count) && i < capacity; ++i) {
   const auto& p = (*parameters)[i]; GS::ObjectState item ("name", GS::UniString (p.name), "typeId", static_cast<Int32> (p.typeID), "description", GS::UniString (p.uDescname), "array", p.typeMod == API_ParArray);
   if (p.typeMod == API_ParArray) { item.Add ("dim1", p.dim1); item.Add ("dim2", p.dim2); }
   else if (p.typeID == APIParT_CString) item.Add ("value", GS::UniString (p.value.uStr));
   else if (p.typeID == APIParT_Boolean) item.Add ("value", p.value.real != 0);
   else if (p.typeID != APIParT_Dictionary && p.typeID != APIParT_Title && p.typeID != APIParT_Separator) item.Add ("value", p.value.real);
   list (item);
  }
 } else result.Add ("parameterReadError", err);
 return result;
}
bool VerifyScripts (Int32 index, const GS::ObjectState& scripts) {
 for (const auto& section : scriptSections) if (scripts.Contains (section.name)) {
  GS::UniString expected, actual; scripts.Get (section.name, expected);
  if (GetScript (index, section.type, actual) != NoError || expected != actual) return false;
 }
 return true;
}
bool VerifyDefaults (Int32 index, double expectedA, double expectedB, API_AddParType** expected, USize expectedCount) {
 double a = 0, b = 0; Int32 count = 0; API_AddParType** actual = nullptr;
 const auto err = ACAPI_LibraryPart_GetParams (index, &a, &b, &count, &actual);
 const GS::OnExit cleanup ([&] () { ACAPI_DisposeAddParHdl (&actual); });
 if (err != NoError || a != expectedA || b != expectedB || actual == nullptr) return false;
 const USize capacity = BMGetHandleSize (reinterpret_cast<GSHandle> (actual))/sizeof (API_AddParType);
 for (UIndex i = 0; i < expectedCount; ++i) {
  bool found = false; const auto& p = (*expected)[i];
  for (UIndex j = 0; j < static_cast<USize> (count) && j < capacity; ++j) {
   const auto& q = (*actual)[j];
   if (GS::String (p.name) != GS::String (q.name)) continue;
   if (p.typeID != q.typeID || q.typeMod == API_ParArray) return false;
   if (p.typeID == APIParT_CString ? GS::UniString (p.value.uStr) != GS::UniString (q.value.uStr) : p.value.real != q.value.real) return false;
   found = true; break;
  }
  if (!found) return false;
 }
 return true;
}
GSErrCode EmbeddedFolder (IO::Location& folder) {
 GS::Array<API_LibraryInfo> libraries; Int32 index = -1;
 auto err = ACAPI_LibraryManagement_GetLibraries (&libraries, &index);
 if (err != NoError) return err;
 if (index < 0 || static_cast<USize> (index) >= libraries.GetSize ()) return APIERR_NOLIB;
 folder = libraries[index].location; folder.AppendToLocal (IO::Name ("Tapir Objects"));
 err = IO::fileSystem.CreateFolder (folder);
 return err == NoError || err == IO::FileSystem::TargetExists ? NoError : err;
}
}
#endif
GS::ObjectState GDLAuthoringCommandBase::Execute (const GS::ObjectState& input, GS::ProcessControl&) const {
#ifndef ServerMainVers_2900
 return CreateErrorResponse (APIERR_NOTSUPPORTED, "Requires Archicad 29 or later.");
#else
 const auto name = GetName (); const bool creating = name == "CreateGDLObjects", writing = creating || name == "UpdateGDLScripts";
 GS::Array<GS::ObjectState> items; input.Get (creating ? "objects" : writing ? "libraryPartsWithScripts" : "libraryParts", items);
 GS::ObjectState output; const auto& results = output.AddList<GS::ObjectState> ("results");
 for (const auto& item : items) {
  API_LibPart part = {}; const GS::OnExit location ([&] () { delete part.location; });
  const auto* scripts = item.Get ("scripts");
  if (writing && scripts == nullptr) { results (CreateFailedExecutionResult (APIERR_BADPARS, "Missing scripts.")); continue; }
  if (writing) if (auto e = Scripts (*scripts); e.HasValue ()) { results (CreateFailedExecutionResult (APIERR_BADPARS, e.Get ())); continue; }
  GSErrCode error = NoError; bool defaultsVerified = true;
  if (creating) {
   GS::UniString objectName; double a = 0, b = 0;
   if (!item.Get ("name", objectName) || objectName.IsEmpty () || objectName.GetLength () > 200 || !item.Get ("a", a) || !item.Get ("b", b) || !std::isfinite (a) || !std::isfinite (b) || a <= 0 || b <= 0) { results (CreateFailedExecutionResult (APIERR_BADPARS, "Invalid object name or A/B dimensions.")); continue; }
   bool validName = true; for (UIndex i = 0; i < objectName.GetLength (); ++i) if (static_cast<GS::uchar_t> (objectName[i]) < 32 || objectName[i] == '/' || objectName[i] == '\\' || objectName[i] == ':' || objectName[i] == '*' || objectName[i] == '?' || objectName[i] == '"' || objectName[i] == '<' || objectName[i] == '>' || objectName[i] == '|') validName = false;
   if (!validName || objectName == "." || objectName == "..") { results (CreateFailedExecutionResult (APIERR_BADPARS, "Object name must be a safe file name.")); continue; }
   const double requestedA = a, requestedB = b;
   API_LibPart existing = {}; existing.typeID = APILib_ObjectID; GS::ucscpy (existing.docu_UName, objectName.ToUStr ()); const auto found = ACAPI_LibraryPart_Search (&existing, false); delete existing.location;
   if (found == NoError) { results (CreateFailedExecutionResult (APIERR_ATTREXIST, "Library object already exists; no overwrite performed.")); continue; }
   GS::Array<GS::ObjectState> parameterItems; item.Get ("parameters", parameterItems);
   bool hasHeight = false;
   for (const auto& parameter : parameterItems) { GS::UniString key; parameter.Get ("name", key); GS::String ascii (key.ToCStr ().Get ()); ascii.ToLowerCase (); if (ascii == "zzyzx") hasHeight = true; }
   if (!hasHeight) parameterItems.Push (GS::ObjectState ("name", "zzyzx", "type", "Length", "description", "Height", "value", 1.0));
   if (parameterItems.GetSize () > 64) { results (CreateFailedExecutionResult (APIERR_BADPARS, "Too many GDL parameters.")); continue; }
   API_AddParType** parameters = parameterItems.IsEmpty () ? nullptr : reinterpret_cast<API_AddParType**> (BMAllocateHandle (parameterItems.GetSize () * sizeof (API_AddParType), ALLOCATE_CLEAR, 0));
   const GS::OnExit dispose ([&] () { ACAPI_DisposeAddParHdl (&parameters); });
   if (!parameterItems.IsEmpty () && parameters == nullptr) { results (CreateFailedExecutionResult (APIERR_MEMFULL, "Cannot allocate GDL parameters.")); continue; }
   GS::HashSet<GS::String> seen; NativeError validation;
   for (UIndex i = 0; i < parameterItems.GetSize (); ++i) {
    if (auto e = Parameter (parameterItems[i], (*parameters)[i]); e.HasValue ()) { validation = e; break; }
    GS::String key ((*parameters)[i].name); key.ToLowerCase ();
    if (seen.Contains (key)) { validation = "Duplicate GDL parameter name (case insensitive)."; break; } seen.Add (key);
   }
   if (validation.HasValue ()) { results (CreateFailedExecutionResult (APIERR_BADPARS, validation.Get ())); continue; }
   IO::Location folder; error = EmbeddedFolder (folder);
   if (error != NoError) { results (CreateFailedExecutionResult (error, "Cannot access embedded library folder.")); continue; }
   part.typeID = APILib_ObjectID; part.isPlaceable = true; part.location = new IO::Location (folder); GS::ucscpy (part.docu_UName, objectName.ToUStr ());
   const auto parent = BL::BuiltInLibraryMainGuidContainer::GetInstance ().GetUnIDWithNullRevGuid (BL::BuiltInLibPartID::ModelElementLibPartID);
   CHCopyC (parent.ToUniString ().ToCStr ().Get (), part.parentUnID);
   ACAPI_LibraryManagement_OverwriteLibPart (false);
   error = ACAPI_LibraryPart_Create (&part);
   if (error != NoError) { results (CreateFailedExecutionResult (error, "Cannot start library object creation.")); continue; }
   // Save is compulsory even after an intermediate error: close the SDK scratch file.
   for (const auto& section : scriptSections) {
    GS::UniString text; scripts->Get (section.name, text); API_LibPartSection spec = {}; spec.sectType = section.type;
    if (error == NoError) error = ACAPI_LibraryPart_AddSection (&spec, nullptr, &text);
   }
   GSHandle parameterSection = nullptr;
   if (error == NoError) error = ACAPI_LibraryPart_GetSect_ParamDef (&part, parameters, &a, &b, nullptr, &parameterSection);
   if (error == NoError) { API_LibPartSection spec = {}; spec.sectType = API_SectParamDef; error = ACAPI_LibraryPart_AddSection (&spec, parameterSection, nullptr); }
   if (parameterSection != nullptr) BMKillHandle (&parameterSection);
   const auto saved = ACAPI_LibraryPart_Save (&part); if (error == NoError) error = saved;
   if (error == NoError) defaultsVerified = VerifyDefaults (part.index, requestedA, requestedB, parameters, parameterItems.GetSize ());
  } else {
   if (!item.Get ("libraryPartIndex", part.index) || part.index < 1) error = APIERR_BADPARS;
   else error = ACAPI_LibraryPart_Get (&part);
   if (error == NoError && writing) {
    for (const auto& section : scriptSections) if (scripts->Contains (section.name)) {
     GS::UniString text; scripts->Get (section.name, text); API_LibPartSection spec = {}; spec.sectType = section.type;
     error = ACAPI_LibraryPart_UpdateSection (part.index, &spec, nullptr, &text); if (error != NoError) break;
    }
   }
  }
  if (error != NoError) {
   auto failed = CreateFailedExecutionResult (error, writing ? "Library write failed; partial changes or a partial object may exist. Inspect before retrying." : "Cannot read library part.");
   failed.Add ("libraryPartIndex", part.index); results (failed); continue;
  }
  const bool scriptsVerified = !writing || VerifyScripts (part.index, *scripts);
  auto result = scriptsVerified && defaultsVerified ? CreateSuccessfulExecutionResult () : CreateFailedExecutionResult (APIERR_GENERAL, "Definition submitted but scripts or parameter defaults differ on read-back. Inspect before retrying.");
  result.Add ("definition", Definition (part)); if (writing) { result.Add ("scriptsVerified", scriptsVerified); if (creating) result.Add ("defaultsVerified", defaultsVerified); result.Add ("gdlExecutionVerified", false); } results (result);
 }
 return output;
#endif
}
