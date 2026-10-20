#include "ProfileControlCommands.hpp"
#include "NativeElementCodecs.hpp"
#include "ProfileVectorImage.hpp"
#include "ProfileVectorImageOperations.hpp"
#include "VectorImageIterator.hpp"

GS::String GetProfileSettingsCommand::GetName () const { return "GetProfileSettings"; }
GS::Optional<GS::UniString> GetProfileSettingsCommand::GetInputParametersSchema () const {
 return R"({"type":"object","properties":{"attributeIds":{"$ref":"#/AttributeIds"}},"required":["attributeIds"],"additionalProperties":false})";
}
GS::String SetProfileSettingsCommand::GetName () const { return "SetProfileSettings"; }
GS::Optional<GS::UniString> SetProfileSettingsCommand::GetInputParametersSchema () const {
 return R"({"type":"object","properties":{"profilesWithSettings":{"type":"array","minItems":1,"items":{"type":"object","properties":{"attributeId":{"$ref":"#/AttributeId"},"settings":{"$ref":"#/NativeProfileSettings"}},"required":["attributeId","settings"],"additionalProperties":false}}},"required":["profilesWithSettings"],"additionalProperties":false})";
}
#ifdef ServerMainVers_2900
namespace {
using namespace NativeBinding;
using Names = GS::HashTable<PVI::ProfileParameterId, GS::UniString>;
GS::UniString IdText (const GS::Guid& id) { return id.ToUniString (); }
template<class T> GS::UniString IdText (const T& id) { return id.Get ().ToUniString (); }
NativeError Guid (const GS::ObjectState& os, const char* key, GS::Guid& id) {
 GS::UniString text;
 if (!os.Get (key, text) || id.ConvertFromString (text) != NoError || id == GS::NULLGuid) return NativeInvalid (key);
 return {};
}
GS::ObjectState ReadProfile (const ProfileVectorImage& image, const Names& names) {
 GS::ObjectState out;
 const auto& stretch = image.GetStretchData ();
 out.Add ("stretch", GS::ObjectState ("horizontal", GS::ObjectState ("enabled", stretch.HasHorizontalZone (), "minimum", stretch.GetHorizontalZoneMin (), "maximum", stretch.GetHorizontalZoneMax ()), "vertical", GS::ObjectState ("enabled", stretch.HasVerticalZone (), "minimum", stretch.GetVerticalZoneMin (), "maximum", stretch.GetVerticalZoneMax ())));
 GS::HashTable<PVI::ProfileAnchorId, PVI::Anchor> anchors; image.GetAnchors (anchors);
 const auto& anchorList = out.AddList<GS::ObjectState> ("anchors");
 anchors.Enumerate ([&] (const PVI::ProfileAnchorId& id, const PVI::Anchor& anchor) {
  GS::ObjectState item ("id", IdText (id), "type", static_cast<Int32> (anchor.GetAnchorType ()));
  const auto& p = anchor.GetFixAnchorPosition ();
  if (anchor.GetAnchorType () == PVI::Anchor::AnchorType::FixedToStretchCanvas) item.Add ("position", GS::ObjectState ("x", p.x, "y", p.y));
  if (anchor.GetAnchorType () == PVI::Anchor::AnchorType::VertexAssociative) { const auto& v = anchor.GetAssociatedVertexId (); item.Add ("hatchId", IdText (v.GetHatchId ())); item.Add ("index", v.GetVertexIndex ()); }
  if (anchor.GetAnchorType () == PVI::Anchor::AnchorType::EdgeAssociative) { const auto& e = anchor.GetAssociatedEdgeId (); item.Add ("hatchId", IdText (e.GetHatchId ())); item.Add ("index", e.GetEdgeIndex ()); item.Add ("positiveSideOnRight", anchor.GetEdgePosSideOnRightOfEdge ()); }
  anchorList (item);
 });
 GS::HashTable<PVI::ProfileDimControlToolId, PVI::DimensionControlTool> tools; image.GetDimensionControlTools (tools);
 const auto& toolList = out.AddList<GS::ObjectState> ("dimensionTools");
 tools.Enumerate ([&] (const PVI::ProfileDimControlToolId& id, const PVI::DimensionControlTool& tool) {
  toolList (GS::ObjectState ("id", IdText (id), "beginAnchorId", IdText (tool.GetBegAnchorID ()), "endAnchorId", IdText (tool.GetEndAnchorID ()), "parameterId", IdText (tool.GetControlParamID ()), "outputParameterId", IdText (tool.GetOutputParamID ()), "angle", tool.GetProjAngleRad (), "controllable", tool.IsControllable (), "empty", tool.IsEmpty (), "metric", tool.IsEuclideanType () ? "euclidean" : tool.IsProjectedToNominalDirType () ? "nominal" : "angle"));
 });
 const auto& parameters = out.AddList<GS::ObjectState> ("parameters");
 image.GetParameterTable ().Enumerate ([&] (const PVI::ProfileParameterId& id, const GS::HashSet<PVI::ProfileParameterSetupId>& setups) {
  GS::ObjectState item ("id", IdText (id)); const GS::UniString* name = nullptr; if (names.Get (id, &name)) item.Add ("name", *name);
  if (const auto value = ProfileVectorImageOperations::CalculateParameterValue (image, id); value.HasValue () && std::isfinite (value.Get ())) item.Add ("value", value.Get ());
  const auto& definitions = item.AddList<GS::ObjectState> ("definitions");
  for (const auto& setup : setups) {
   const auto& p = image.GetParameterDef (setup); GS::ObjectState def ("setupId", IdText (setup), "type", static_cast<Int32> (p.GetType ()));
   if (p.GetType () == PVI::ProfileVectorImageParameter::ParameterType::EdgeOffset) {
    const auto& edge = p.GetEdgeOffsetParameter (); def.Add ("dimensionToolId", IdText (edge.GetDimControlToolID ()));
    const auto& edges = def.AddList<GS::ObjectState> ("edges");
    for (const auto& e : edge.GetAssociatedEdges ()) edges (GS::ObjectState ("hatchId", IdText (e.GetHatchId ()), "index", e.GetEdgeIndex (), "direction", e.GetDirectionFlag () == PVI::AssociatedEdge::DirectionFlag::Left ? "left" : "right"));
   }
   definitions (def);
  }
  parameters (item);
 });
 return out;
}
NativeError HatchIndex (const GS::ObjectState& item, const ProfileVectorImage& image, GS::Guid& hatch, UInt32& index, bool edge = true) {
 if (auto e = Guid (item, "hatchId", hatch); e.HasValue ()) return e;
 const auto* object = image.GetHatchObject (hatch);
 if (!item.Get ("index", index) || object == nullptr || index >= object->GetCoords ().GetSize ()) return NativeError ("Invalid hatch-local vertex/edge index.");
 if (edge && !ProfileVectorImageOperations::GetEdge (image, PVI::HatchEdgeId (hatch, index)).HasValue ()) return NativeError ("Hatch edge cannot be resolved.");
 if (!edge && !ProfileVectorImageOperations::GetVertex (image, PVI::HatchVertexId (hatch, index)).HasValue ()) return NativeError ("Hatch vertex cannot be resolved.");
 return {};
}
NativeError PatchProfile (const GS::ObjectState& input, ProfileVectorImage& image, Names& names, bool& changed) {
 if (auto e = CheckNativeKeys (input, {"stretch", "anchors", "dimensionTools", "parameterNames", "newEdgeOffsetParameters"}); e.HasValue ()) return e;
 if (const auto* st = input.Get ("stretch")) {
  if (auto e = CheckNativeKeys (*st, {"horizontal", "vertical"}); e.HasValue ()) return e;
  auto stretch = image.GetStretchData ();
  for (const char* axis : {"horizontal", "vertical"}) if (const auto* zone = st->Get (axis)) {
   if (auto e = CheckNativeKeys (*zone, {"enabled", "minimum", "maximum"}); e.HasValue ()) return e;
   bool enabled = true; double lo = 0, hi = 0;
   if (!zone->Get ("enabled", enabled)) return NativeInvalid ("enabled");
   if (enabled && (!zone->Get ("minimum", lo) || !zone->Get ("maximum", hi) || !std::isfinite (lo) || !std::isfinite (hi) || hi < lo)) return NativeError ("Stretch limits must be finite and ordered.");
   if (GS::String (axis) == "horizontal") { if (enabled) stretch.SetHorizontalZoneCanBeZero (lo, hi); else stretch.RemoveHorizontalZone (); }
   else { if (enabled) stretch.SetVerticalZoneCanBeZero (lo, hi); else stretch.RemoveVerticalZone (); }
  } else if (st->Contains (axis)) return NativeInvalid (axis);
  if (!stretch.IsEqual (image.GetStretchData ())) { image.SetStretchData (stretch); changed = true; }
 } else if (input.Contains ("stretch")) return NativeInvalid ("stretch");
 GS::Array<GS::ObjectState> items;
 if (input.Contains ("anchors")) {
  if (!input.Get ("anchors", items)) return NativeInvalid ("anchors"); GS::HashSet<GS::Guid> seen;
  for (const auto& item : items) {
   if (auto e = CheckNativeKeys (item, {"id", "type", "position", "hatchId", "index", "positiveSideOnRight"}); e.HasValue ()) return e;
   GS::Guid raw; if (auto e = Guid (item, "id", raw); e.HasValue ()) return e;
   if (seen.Contains (raw)) return NativeError ("Duplicate anchor id."); seen.Add (raw);
   const PVI::ProfileAnchorId id (raw); PVI::Anchor anchor; Int32 type = 0;
   if (!item.Get ("type", type)) return NativeInvalid ("type");
   if (type != 3 && item.Contains ("position")) return NativeError ("Only fixed anchors accept position.");
   if (type != 1 && type != 2 && (item.Contains ("hatchId") || item.Contains ("index"))) return NativeError ("Only associative anchors accept hatchId/index.");
   if (type != 2 && item.Contains ("positiveSideOnRight")) return NativeError ("Only edge anchors accept positiveSideOnRight.");
   if (type == 1 || type == 2) {
    GS::Guid hatch; UInt32 index = 0; if (auto e = HatchIndex (item, image, hatch, index, type == 2); e.HasValue ()) return e;
    if (type == 1) anchor.SetAssociative (PVI::HatchVertexId (hatch, index));
    else { bool right = false; if (!item.Get ("positiveSideOnRight", right)) return NativeInvalid ("positiveSideOnRight"); anchor.SetAssociative (PVI::HatchEdgeId (hatch, index), right); }
   } else if (type == 3) {
    const auto* p = item.Get ("position"); double x = 0, y = 0;
    if (p == nullptr || !p->Get ("x", x) || !p->Get ("y", y) || !std::isfinite (x) || !std::isfinite (y)) return NativeInvalid ("position");
    if (auto e = CheckNativeKeys (*p, {"x", "y"}); e.HasValue ()) return e;
    anchor.SetFixed (x, y);
   } else if (type == 4) anchor.SetBoundBoxUpperLeftCorner ();
   else if (type == 5) anchor.SetBoundBoxUpperRightCorner ();
   else if (type == 6) anchor.SetBoundBoxLowerLeftCorner ();
   else if (type == 7) anchor.SetBoundBoxLowerRightCorner ();
   else if (type == 8) anchor.SetStretchZoneLeft ();
   else if (type == 9) anchor.SetStretchZoneRight ();
   else if (type == 10) anchor.SetStretchZoneBottom ();
   else if (type == 11) anchor.SetStretchZoneTop ();
   else return NativeInvalid ("type");
   const auto existing = image.GetAnchor (id);
   if (!existing.HasValue () || existing.Get () != anchor) {
    const auto err = existing.HasValue () ? image.ReplaceAnchor (id, anchor) : image.AddAnchor (id, anchor);
    if (err != NoError) return NativeError ("Profile rejected anchor definition."); changed = true;
   }
  }
 }
 // Register parameter identities before tools, then attach validated definitions.
 if (input.Contains ("newEdgeOffsetParameters")) {
  if (!input.Get ("newEdgeOffsetParameters", items)) return NativeInvalid ("newEdgeOffsetParameters");
  for (const auto& item : items) {
   GS::Guid id; if (auto e = Guid (item, "id", id); e.HasValue ()) return e;
   if (!image.HasParameter (id)) { if (image.AddProfileParameter (id) != NoError) return NativeError ("Profile rejected parameter identity."); changed = true; }
  }
 }
 if (input.Contains ("dimensionTools")) {
  if (!input.Get ("dimensionTools", items)) return NativeInvalid ("dimensionTools"); GS::HashSet<GS::Guid> seen;
  for (const auto& item : items) {
   if (auto e = CheckNativeKeys (item, {"id", "beginAnchorId", "endAnchorId", "parameterId", "direction", "angle", "controllable"}); e.HasValue ()) return e;
   GS::Guid raw, begin, end, parameter;
   if (auto e = Guid (item, "id", raw); e.HasValue ()) return e;
   if (auto e = Guid (item, "beginAnchorId", begin); e.HasValue ()) return e;
   if (auto e = Guid (item, "endAnchorId", end); e.HasValue ()) return e;
   if (auto e = Guid (item, "parameterId", parameter); e.HasValue ()) return e;
   if (seen.Contains (raw)) return NativeError ("Duplicate dimension tool id."); seen.Add (raw);
   const PVI::ProfileAnchorId a (begin), b (end); const PVI::ProfileDimControlToolId id (raw);
   if (!image.GetAnchor (a).HasValue () || !image.GetAnchor (b).HasValue () || !image.HasParameter (parameter)) return NativeError ("Dimension tool references an unknown anchor or parameter.");
   GS::UniString direction; if (!item.Get ("direction", direction)) return NativeInvalid ("direction");
   if (item.Contains ("angle") && direction != "angle") return NativeError ("angle requires the angle projection direction.");
   PVI::DimensionControlTool tool;
   if (direction == "horizontal") tool = PVI::DimensionControlTool::CreateHorizontalSizeTool (a, b, parameter);
   else if (direction == "vertical") tool = PVI::DimensionControlTool::CreateVerticalSizeTool (a, b, parameter);
   else if (direction == "angle" || direction == "nominal") {
    double angle = 0; if (direction == "angle" && (!item.Get ("angle", angle) || !std::isfinite (angle))) return NativeInvalid ("angle");
    tool = PVI::DimensionControlTool::CreateProjectedSizeTool (a, b, direction == "angle" ? PVI::DimProjectionType::ProjectToAngleDir : PVI::DimProjectionType::ProjectToNominalDir, angle, parameter);
   } else return NativeError ("Unsupported dimension projection direction.");
   bool controllable = true; if (item.Contains ("controllable") && !item.Get ("controllable", controllable)) return NativeInvalid ("controllable"); if (!controllable) tool.DisableControl ();
   const auto old = image.GetDimensionControlTool (id);
   if (!old.HasValue () || old.Get () != tool) {
    const auto err = old.HasValue () ? image.ReplaceDimControlTool (id, tool) : image.AddDimControlTool (id, tool);
    if (err != NoError) return NativeError ("Profile rejected dimension tool."); changed = true;
   }
  }
 }
 // Parameters are registered before dimension tools so every reference resolves.
 if (input.Contains ("newEdgeOffsetParameters")) {
  if (!input.Get ("newEdgeOffsetParameters", items)) return NativeInvalid ("newEdgeOffsetParameters");
  for (const auto& item : items) {
   if (auto e = CheckNativeKeys (item, {"id", "name", "setupId", "dimensionToolId", "edges"}); e.HasValue ()) return e;
   GS::Guid id, setup, tool;
   if (auto e = Guid (item, "id", id); e.HasValue ()) return e;
   if (auto e = Guid (item, "setupId", setup); e.HasValue ()) return e;
   if (auto e = Guid (item, "dimensionToolId", tool); e.HasValue ()) return e;
   GS::UniString name; if (!item.Get ("name", name) || name.IsEmpty ()) return NativeInvalid ("name");
   PVI::EdgeOffsetParameter edge; edge.SetDimControlToolID (PVI::ProfileDimControlToolId (tool)); GS::Array<GS::ObjectState> edges;
   if (!item.Get ("edges", edges) || edges.IsEmpty ()) return NativeInvalid ("edges");
   for (const auto& e : edges) {
    if (auto error = CheckNativeKeys (e, {"hatchId", "index", "direction"}); error.HasValue ()) return error;
    GS::Guid hatch; UInt32 index = 0; GS::UniString dir;
    if (auto error = HatchIndex (e, image, hatch, index); error.HasValue ()) return error;
    if (!e.Get ("direction", dir) || (dir != "left" && dir != "right")) return NativeInvalid ("direction");
    edge.AddAssociatedEdge (PVI::AssociatedEdge (PVI::HatchEdgeId (hatch, index), dir == "left" ? PVI::AssociatedEdge::DirectionFlag::Left : PVI::AssociatedEdge::DirectionFlag::Right));
   }
   const PVI::ProfileParameterSetupId sid (setup); const PVI::ProfileVectorImageParameter definition (edge);
   if (image.GetParameterDefs ().ContainsKey (sid)) {
    // Idempotent replay/read-back is allowed; replacing an existing definition is not.
    if (!image.HasParameter (id) || !image.GetSetupIDs (id).Contains (sid) || image.GetParameterDef (sid) != definition) return NativeError ("Setup id already belongs to another/different definition.");
   } else {
    if (image.AddProfileParameterDef (id, sid, definition) != NoError) return NativeError ("Profile rejected new edge-offset definition."); changed = true;
   }
   const GS::UniString* previous = nullptr; if (!names.Get (id, &previous) || *previous != name) { names.Put (id, name); changed = true; }
  }
 }
 // Check every parameter/setup relationship before publishing an attribute.
 NativeError linkageError;
 image.GetParameterTable ().Enumerate ([&] (const PVI::ProfileParameterId& parameter, const GS::HashSet<PVI::ProfileParameterSetupId>& setups) {
  for (const auto& setup : setups) {
   const auto& p = image.GetParameterDef (setup);
   if (p.GetType () != PVI::ProfileVectorImageParameter::ParameterType::EdgeOffset) continue;
   const auto tool = image.GetDimensionControlTool (p.GetEdgeOffsetParameter ().GetDimControlToolID ());
   if (!tool.HasValue () || (tool->GetControlParamID () != parameter && tool->GetOutputParamID () != parameter)) linkageError = "Edge-offset definition references a missing or differently linked dimension tool.";
  }
 });
 if (linkageError.HasValue ()) return linkageError;
 if (input.Contains ("parameterNames")) {
  if (!input.Get ("parameterNames", items)) return NativeInvalid ("parameterNames"); GS::HashSet<GS::Guid> seen;
  for (const auto& item : items) {
   if (auto e = CheckNativeKeys (item, {"id", "name"}); e.HasValue ()) return e;
   GS::Guid id; GS::UniString name;
   if (auto e = Guid (item, "id", id); e.HasValue ()) return e;
   if (!image.HasParameter (id) || seen.Contains (id) || !item.Get ("name", name) || name.IsEmpty ()) return NativeError ("Unknown/duplicate parameter or empty name."); seen.Add (id);
   const GS::UniString* old = nullptr; if (!names.Get (id, &old) || *old != name) { names.Put (id, name); changed = true; }
  }
 }
 return {};
}
}
#endif
GS::ObjectState ProfileControlCommandBase::Execute (const GS::ObjectState& input, GS::ProcessControl&) const {
#ifndef ServerMainVers_2900
 return CreateErrorResponse (APIERR_NOTSUPPORTED, "Requires Archicad 29 or later.");
#else
 const bool writing = GetName () == "SetProfileSettings"; GS::Array<GS::ObjectState> items;
 input.Get (writing ? "profilesWithSettings" : "attributeIds", items);
 GS::ObjectState output; const auto& results = output.AddList<GS::ObjectState> ("results");
 for (const auto& item : items) {
  API_Attribute attribute = {}; attribute.header.typeID = API_ProfileID; attribute.header.guid = GetGuidFromAttributesArrayItem (item);
  auto err = ACAPI_Attribute_Get (&attribute); API_AttributeDefExt defs = {};
  const GS::OnExit dispose ([&] () { ACAPI_DisposeAttrDefsHdlsExt (&defs); });
  if (err == NoError) err = ACAPI_Attribute_GetDefExt (API_ProfileID, attribute.header.index, &defs);
  if (err != NoError || defs.profile_vectorImageItems == nullptr) { results (CreateFailedExecutionResult (err == NoError ? APIERR_BADPARS : err, "Cannot read profile definition.")); continue; }
  ProfileVectorImage image = *defs.profile_vectorImageItems; Names names;
  if (defs.profile_vectorImageParameterNames != nullptr) names = *defs.profile_vectorImageParameterNames;
  const auto* patch = item.Get ("settings"); bool changed = false;
  if (writing) {
   if (patch == nullptr) { results (CreateFailedExecutionResult (APIERR_BADPARS, "Missing profile settings.")); continue; }
   if (auto e = PatchProfile (*patch, image, names, changed); e.HasValue ()) { results (CreateFailedExecutionResult (APIERR_BADPARS, e.Get ())); continue; }
   if (changed) {
    API_AttributeDefExt replacement = {}; replacement.profile_vectorImageItems = &image; replacement.profile_vectorImageParameterNames = &names;
    err = ACAPI_Attribute_ModifyExt (&attribute, &replacement);
    if (err != NoError) { results (CreateFailedExecutionResult (err, "Archicad rejected profile change.")); continue; }
    ACAPI_DisposeAttrDefsHdlsExt (&defs); defs = {};
    err = ACAPI_Attribute_GetDefExt (API_ProfileID, attribute.header.index, &defs);
    if (err != NoError || defs.profile_vectorImageItems == nullptr) { results (CreateFailedExecutionResult (err == NoError ? APIERR_BADPARS : err, "Profile submitted; read-back failed. Inspect before retrying.")); continue; }
    image = *defs.profile_vectorImageItems; names.Clear (); if (defs.profile_vectorImageParameterNames != nullptr) names = *defs.profile_vectorImageParameterNames;
   }
  }
  const auto actual = ReadProfile (image, names);
  if (writing) {
   bool differs = false; const auto error = PatchProfile (*patch, image, names, differs);
   if (error.HasValue () || differs) { auto failed = CreateFailedExecutionResult (APIERR_GENERAL, "Profile submitted but read-back differs; inspect actualSettings before retrying."); failed.Add ("actualSettings", actual); results (failed); continue; }
  }
  auto result = CreateSuccessfulExecutionResult (); result.Add ("attributeId", CreateGuidObjectState (attribute.header.guid)); result.Add ("settings", actual); if (writing) result.Add ("verified", true); results (result);
 }
 return output;
#endif
}
