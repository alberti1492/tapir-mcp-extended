#include "AuthoringCommands.hpp"
#include "AdvancedNativeGeometry.hpp"
#include "ZoneRecalculation.hpp"
#ifdef ServerMainVers_2900
#include "ACAPI/ZoneLabelingSettings.hpp"
#endif
GS::String GetZoneSettingsCommand::GetName () const { return "GetZoneSettings"; }
GS::Optional<GS::UniString> GetZoneSettingsCommand::GetInputParametersSchema () const { return R"({"type":"object","properties":{"elements":{"$ref":"#/Elements"}},"required":["elements"],"additionalProperties":false})"; }
GS::String SetZoneSettingsCommand::GetName () const { return "SetZoneSettings"; }
GS::Optional<GS::UniString> SetZoneSettingsCommand::GetInputParametersSchema () const { return R"({"type":"object","properties":{"zonesWithSettings":{"type":"array","minItems":1,"items":{"type":"object","properties":{"elementId":{"$ref":"#/ElementId"},"settings":{"$ref":"#/NativeZoneSettings"}},"required":["elementId","settings"],"additionalProperties":false}}},"required":["zonesWithSettings"],"additionalProperties":false})"; }
GS::String GetZoneLabelingSettingsCommand::GetName () const { return "GetZoneLabelingSettings"; }
GS::Optional<GS::UniString> GetZoneLabelingSettingsCommand::GetInputParametersSchema () const { return R"({"type":"object","properties":{},"additionalProperties":false})"; }
GS::String SetZoneLabelingSettingsCommand::GetName () const { return "SetZoneLabelingSettings"; }
GS::Optional<GS::UniString> SetZoneLabelingSettingsCommand::GetInputParametersSchema () const { return R"({"type":"object","properties":{"enabled":{"type":"boolean","description":"Local parameter name for automatic Zone labeling."},"automaticLabeling":{"type":"boolean","description":"Upstream alias for enabled; supply exactly one of these two names."},"favoriteName":{"type":"string","minLength":1}},"additionalProperties":false,"allOf":[{"oneOf":[{"required":["enabled"]},{"required":["automaticLabeling"]}]}]})"; }
#ifdef ServerMainVers_2900
namespace {
using namespace NativeBinding;
class ZonePatchComparison : public GS::ObjectState::Processor {
 const GS::ObjectState& actual;
public:
 bool matches = true;
 explicit ZonePatchComparison (const GS::ObjectState& observed) : actual (observed) {}
 void RealFound (const GS::String& key, double expected) override { double value = 0; matches = actual.Get (key, value) && AuthoringVerification::SameReal (value, expected) && matches; }
 void IntFound (const GS::String& key, Int64 expected) override { double value = 0; matches = actual.Get (key, value) && AuthoringVerification::SameReal (value, static_cast<double> (expected)) && matches; }
 void UIntFound (const GS::String& key, UInt64 expected) override { double value = 0; matches = actual.Get (key, value) && AuthoringVerification::SameReal (value, static_cast<double> (expected)) && matches; }
 void BoolFound (const GS::String& key, bool expected) override { bool value = false; matches = actual.Get (key, value) && value == expected && matches; }
 void StringFound (const GS::String& key, const GS::UniString& expected) override { GS::UniString value; matches = actual.Get (key, value) && value == expected && matches; }
 bool ObjectFound (const GS::String& key, const GS::ObjectState& expected) override { const auto* value = actual.Get (key); if (value == nullptr) matches = false; else { ZonePatchComparison nested (*value); expected.Enumerate (nested); matches = nested.matches && matches; } return false; }
 bool ListFound (const GS::String&) override { matches = false; return false; }
};
NativeError PatchZone (const GS::ObjectState& settings, API_Element& element, API_Element& mask, API_ElementMemo& memo, UInt64& memoMask, bool& changed) {
 if (auto e = CheckNativeKeys (settings, {"name", "number", "parameters", "polygon"}); e.HasValue ()) return e;
 GS::UniString text;
 if (settings.Contains ("name")) {
  if (!settings.Get ("name", text) || text.GetLength () >= sizeof (element.zone.roomName)/sizeof (GS::uchar_t)) return NativeInvalid ("name");
  if (text != GS::UniString (element.zone.roomName)) { GS::ucscpy (element.zone.roomName, text.ToUStr ()); ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, roomName); changed = true; }
 }
 if (settings.Contains ("number")) {
  if (!settings.Get ("number", text) || text.GetLength () >= sizeof (element.zone.roomNoStr)/sizeof (GS::uchar_t)) return NativeInvalid ("number");
  if (text != GS::UniString (element.zone.roomNoStr)) { GS::ucscpy (element.zone.roomNoStr, text.ToUStr ()); ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, roomNoStr); changed = true; }
 }
 if (const auto* p = settings.Get ("parameters")) {
  if (auto e = NativeCodec<API_ZoneType>::Apply (*p, element.zone, mask.zone, changed); e.HasValue ()) return e;
  if (p->Contains ("roomHeight") && element.zone.roomHeight <= 0) return NativeError ("Room height must be positive.");
  if (element.zone.reducePercent < 0 || element.zone.reducePercent > 100) return NativeError ("Zone reduction must be between 0 and 100 percent.");
  if (p->Contains ("catInd")) { API_Attribute category = {}; category.header.typeID = API_ZoneCatID; category.header.index = element.zone.catInd; if (ACAPI_Attribute_Get (&category) != NoError) return NativeError ("Zone category does not exist."); }
 } else if (settings.Contains ("parameters")) return NativeInvalid ("parameters");
 if (const auto* polygon = settings.Get ("polygon")) {
  if (!element.zone.manual) return NativeError ("Automatic zones use their reference point and UpdateZones; direct polygon edits require a manual zone.");
  if (auto e = CheckNativeKeys (*polygon, {"coordinates", "polygonEnds", "arcs"}); e.HasValue ()) return e;
  if (auto e = AdvancedGeometry::PatchPolygon (*polygon, element.zone.poly, memo.coords, memo.pends, memo.parcs, changed); e.HasValue ()) return e;
  memoMask |= APIMemoMask_Polygon; ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, poly);
 } else if (settings.Contains ("polygon")) return NativeInvalid ("polygon");
 return {};
}
GS::ObjectState ReadZone (const API_Element& element, const API_ElementMemo& memo) {
 GS::ObjectState result ("name", GS::UniString (element.zone.roomName), "number", GS::UniString (element.zone.roomNoStr), "parameters", NativeCodec<API_ZoneType>::Read (element.zone));
 if (element.zone.manual) result.Add ("polygon", AdvancedGeometry::ReadPolygon (element.zone.poly, memo.coords, memo.pends, memo.parcs));
 return result;
}
}
#endif
GS::ObjectState ZoneAuthoringCommandBase::Execute (const GS::ObjectState& input, GS::ProcessControl&) const {
#ifndef ServerMainVers_2900
 return CreateErrorResponse (APIERR_NOTSUPPORTED, "Requires Archicad 29 or later.");
#else
 GS::ObjectState output; const auto& list = output.AddList<GS::ObjectState> ("results"); const auto name = GetName ();
 if (name == "GetZoneLabelingSettings" || name == "SetZoneLabelingSettings") {
  auto settings = ACAPI::CreateZoneLabelingSettings (); bool requested = false; GS::UniString favorite;
  if (name == "SetZoneLabelingSettings") {
   if ((input.Contains ("enabled") == input.Contains ("automaticLabeling")) || !(input.Get ("enabled", requested) || input.Get ("automaticLabeling", requested)) || (input.Contains ("favoriteName") && (!input.Get ("favoriteName", favorite) || favorite.IsEmpty ()))) return CreateErrorResponse (APIERR_BADPARS, "Invalid labeling settings.");
   auto change = settings.Modify ([&] (ACAPI::ZoneLabelingSettings::Modifier& modifier) -> ACAPI::Result<void> {
    if (input.Contains ("favoriteName")) { auto result = modifier.SetSelectedFavorite (favorite); if (result.IsErr ()) return result; }
    modifier.SetAutomaticLabeling (requested); return ACAPI::Ok ();
   });
   if (change.IsErr ()) { list (CreateFailedExecutionResult (change.UnwrapErr ().kind, "Cannot set zone labeling settings.")); return output; }
  }
  auto actual = ACAPI::CreateZoneLabelingSettings (); const auto selected = actual.GetSelectedFavoriteName ();
  const bool verified = name == "GetZoneLabelingSettings" || (actual.IsAutomaticLabelingOn () == requested && (!input.Contains ("favoriteName") || (!selected.IsErr () && *selected == favorite)));
  auto result = verified ? CreateSuccessfulExecutionResult () : CreateFailedExecutionResult (APIERR_GENERAL, "Zone labeling read-back differs."); result.Add ("enabled", actual.IsAutomaticLabelingOn ()); if (!selected.IsErr ()) result.Add ("favoriteName", *selected); if (name == "SetZoneLabelingSettings") result.Add ("verified", verified); list (result); return output;
 }
 const bool writing = name == "SetZoneSettings"; GS::Array<GS::ObjectState> items, results; input.Get (writing ? "zonesWithSettings" : "elements", items);
 bool mayRecalculate = false, needsRecalculation = false;
 if (writing) for (const auto& item : items) if (const auto* patch = item.Get ("settings")) mayRecalculate = ZoneRecalculation::AffectsQuantities (*patch) || mayRecalculate;
 ZoneRecalculation::SelectionGuard selection;
 if (mayRecalculate) { const auto error = selection.Clear (); if (error != NoError) return CreateErrorResponse (error, "Cannot preserve/clear selection for Zone recalculation; no Zone changes submitted."); }
 auto run = [&] () -> GSErrCode {
  for (const auto& item : items) {
   API_Element element = {}, mask = {}; API_ElementMemo memo = {}; UInt64 memoMask = 0; bool changed = false;
   const GS::OnExit cleanup ([&] () { ACAPI_DisposeElemMemoHdls (&memo); });
   element.header.guid = GetGuidFromElementsArrayItem (item); auto err = ACAPI_Element_Get (&element);
   if (err == NoError && GetElemTypeId (element.header) != API_ZoneID) err = APIERR_BADID;
   if (err == NoError) err = ACAPI_Element_GetMemo (element.header.guid, &memo, APIMemoMask_Polygon);
   if (err != NoError) { results.Push (CreateFailedExecutionResult (err, "Cannot read Zone and geometry.")); continue; }
   const auto* patch = item.Get ("settings");
   if (writing) {
    API_Attribute layer = {}; layer.header.typeID = API_LayerID; layer.header.index = element.header.layer;
    if (!ACAPI_Element_Filter (element.header.guid, APIFilt_IsEditable) || (ACAPI_Attribute_Get (&layer) == NoError && (layer.header.flags & APILay_Locked) != 0)) { results.Push (CreateFailedExecutionResult (APIERR_LOCKEDLAY, "Zone is not editable or layer is locked.")); continue; }
    if (patch == nullptr) { results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "Missing Zone settings.")); continue; }
    if (auto e = PatchZone (*patch, element, mask, memo, memoMask, changed); e.HasValue ()) { results.Push (CreateFailedExecutionResult (APIERR_BADPARS, e.Get ())); continue; }
    if (changed) err = ACAPI_Element_Change (&element, &mask, memoMask ? &memo : nullptr, memoMask, true);
    if (err != NoError) { results.Push (CreateFailedExecutionResult (err, "Archicad rejected Zone settings.")); continue; }
    needsRecalculation = ZoneRecalculation::AffectsQuantities (*patch) || needsRecalculation;
    // Geometry/area caches are finalized when the undoable command commits.
    // Keep the input order but defer refresh and read-back until after that point.
    results.Push (GS::ObjectState ("elementId", CreateGuidObjectState (element.header.guid)));
    continue;
   }
   const auto actual = ReadZone (element, memo);
   auto result = CreateSuccessfulExecutionResult (); result.Add ("elementId", CreateGuidObjectState (element.header.guid)); result.Add ("settings", actual); result.Add ("manual", element.zone.manual); result.Add ("floorIndex", element.header.floorInd); result.Add ("libraryPartIndex", element.zone.libInd); if (writing) result.Add ("verified", true); results.Push (result);
  }
  return NoError;
 };
 GSErrCode error = writing ? ACAPI_CallUndoableCommand ("Modify Zone settings", run) : run ();
 // Match the verified SetZoneSettings -> UpdateZones sequence: commit the
 // geometry first, then one recalculation transaction for the whole batch.
 // These are two Undo records; a recalculation failure must not imply rollback.
 if (error == NoError && needsRecalculation) error = ACAPI_CallUndoableCommand ("Recalculate Zone quantities", [] () -> GSErrCode { return ZoneRecalculation::Update (); });
 const auto selectionError = selection.Restore ();
 if (error != NoError) { list (CreateFailedExecutionResult (error, "Zone operation failed; inspect before retrying.")); return output; }
 if (selectionError != NoError) { list (CreateFailedExecutionResult (selectionError, "Zones submitted but restoring the original selection failed; inspect before retrying.")); return output; }
 if (writing) for (UIndex i = 0; i < results.GetSize (); ++i) {
  if (results[i].Get ("elementId") == nullptr) continue;
  API_Element element = {}; element.header.guid = GetGuidFromElementsArrayItem (items[i]);
  API_ElementMemo memo = {}; const GS::OnExit cleanup ([&] () { ACAPI_DisposeElemMemoHdls (&memo); });
  auto err = ACAPI_Element_Get (&element);
  // This SDK refresh is non-undoable and must not run inside CallUndoableCommand.
  bool force = true;
  if (err == NoError) err = ACAPI_Element_RefreshElement (&element.header, &force);
  if (err == NoError) err = ACAPI_Element_Get (&element);
  if (err == NoError) err = ACAPI_Element_GetMemo (element.header.guid, &memo, APIMemoMask_Polygon);
  if (err != NoError) { results[i] = CreateFailedExecutionResult (err, "Zone submitted; post-commit refresh/read-back failed. Inspect before retrying."); continue; }
  const auto actual = ReadZone (element, memo); const auto* patch = items[i].Get ("settings");
  bool matches = true;
  GS::UniString expected;
  if (patch->Get ("name", expected)) matches = expected == GS::UniString (element.zone.roomName) && matches;
  if (patch->Get ("number", expected)) matches = expected == GS::UniString (element.zone.roomNoStr) && matches;
  if (const auto* p = patch->Get ("parameters")) { const auto observed = NativeCodec<API_ZoneType>::Read (element.zone); ZonePatchComparison comparison (observed); p->Enumerate (comparison); matches = comparison.matches && matches; }
  if (const auto* p = patch->Get ("polygon")) { bool differs = false; const auto e = AdvancedGeometry::PatchPolygon (*p, element.zone.poly, memo.coords, memo.pends, memo.parcs, differs, true); matches = !e.HasValue () && !differs && matches; }
  API_ElementQuantity quantity = {}; API_Quantities quantities = {}; quantities.elements = &quantity;
  GS::Array<API_CompositeQuantity> composites; quantities.composites = &composites;
  API_QuantitiesMask quantityMask; ACAPI_ELEMENT_QUANTITIES_MASK_SETFULL (quantityMask);
  API_QuantityPar quantityParams = {};
  const auto quantityError = ACAPI_Element_GetQuantities (element.header.guid, &quantityParams, &quantities, &quantityMask);
  double footprintArea = 0, footprintPerimeter = 0;
  bool quantityMatches = quantityError == NoError;
  if (element.zone.manual) {
   const bool measured = AdvancedGeometry::MeasurePolygon (element.zone.poly, memo.coords, memo.pends, memo.parcs, footprintArea, footprintPerimeter);
   quantityMatches = quantityMatches && measured && std::abs (quantity.zone.area - footprintArea) <= 1e-6 && std::abs (quantity.zone.perimeter - footprintPerimeter) <= 1e-6;
  }
  // The area update can finish in Archicad's idle phase after this command
  // returns. Do not certify a cached area, including unchanged footprints with
  // a changed percentage. MCP resolves this with bounded READ-ONLY polling.
  const bool verified = matches && quantityMatches && !needsRecalculation;
  auto result = verified ? CreateSuccessfulExecutionResult () : CreateFailedExecutionResult (APIERR_GENERAL, needsRecalculation && matches ? "Zone submitted; native quantity recalculation requires idle/read-back. Do not repeat the write." : "Zone submitted but post-commit settings/quantities differ; inspect actualSettings and quantities before retrying.");
  result.Add ("elementId", CreateGuidObjectState (element.header.guid)); result.Add (verified ? "settings" : "actualSettings", actual); result.Add ("verified", verified); result.Add ("manual", element.zone.manual); result.Add ("floorIndex", element.header.floorInd); result.Add ("libraryPartIndex", element.zone.libInd);
  result.Add ("settingsVerified", matches);
  result.Add ("quantitiesVerified", quantityMatches && !needsRecalculation);
  result.Add ("deferredQuantityVerificationRequired", needsRecalculation && matches);
  if (needsRecalculation) result.Add ("zoneRecalculationScope", "Project");
  if (quantityError == NoError) result.Add ("quantities", GS::ObjectState ("area", quantity.zone.area, "netArea", quantity.zone.netarea, "calculatedArea", quantity.zone.calcArea, "perimeter", quantity.zone.perimeter, "volume", quantity.zone.volume));
  if (footprintArea > 0) result.Add ("footprint", GS::ObjectState ("area", footprintArea, "perimeter", footprintPerimeter));
  results[i] = result;
 }
 for (const auto& result : results) list (result);
 return output;
#endif
}
