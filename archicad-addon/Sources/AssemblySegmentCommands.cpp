#include "AdvancedNativeCommands.hpp"
#include "AssemblySegmentGeometry.hpp"
GS::String SplitAssemblySegmentsCommand::GetName () const { return "SplitAssemblySegments"; }
GS::Optional<GS::UniString> SplitAssemblySegmentsCommand::GetInputParametersSchema () const {
 return R"({"type":"object","properties":{"elementsWithSplits":{"type":"array","minItems":1,"items":{"type":"object","properties":{"elementId":{"$ref":"#/ElementId"},"index":{"type":"integer","minimum":0},"fraction":{"type":"number","exclusiveMinimum":0,"exclusiveMaximum":1}},"required":["elementId","index","fraction"],"additionalProperties":false}}},"required":["elementsWithSplits"],"additionalProperties":false})";
}
#ifdef ServerMainVers_2900
namespace {
using namespace AssemblyGeometry;
template<class T> bool Matches (const T& expected, T actual) {
 T mask = {}; bool changed = false;
 return !NativeCodec<T>::Apply (NativeCodec<T>::Read (expected), actual, mask, changed).HasValue () && !changed;
}
template<class T> bool CheckSegments (T* expected, T* actual, UInt32 count, UInt32 index) {
 if (Capacity (actual) < count) return false;
 GS::HashSet<API_Guid> ids;
 for (UIndex i = 0; i < count; ++i) {
  if (!Matches (expected[i], actual[i]) || actual[i].head.guid == APINULLGuid || ids.Contains (actual[i].head.guid)) return false;
  ids.Add (actual[i].head.guid);
  if (i != index + 1 && expected[i].head.guid != actual[i].head.guid) return false;
 }
 return true;
}
}
#endif
GS::ObjectState SplitAssemblySegmentsCommand::Execute (const GS::ObjectState& input, GS::ProcessControl&) const {
#ifndef ServerMainVers_2900
 return CreateErrorResponse (APIERR_NOTSUPPORTED, "Requires Archicad 29 or later.");
#else
 GS::Array<GS::ObjectState> items, results; input.Get ("elementsWithSplits", items);
 const auto err = ACAPI_CallUndoableCommand ("Split assembly segments", [&] () -> GSErrCode {
  GS::HashSet<API_Guid> seen;
  for (const auto& item : items) {
   API_Element element = {}, mask = {}; API_ElementMemo memo = {}, replacement = {}, actual = {};
   const GS::OnExit cleanup ([&] () { ACAPI_DisposeElemMemoHdls (&memo); ACAPI_DisposeElemMemoHdls (&replacement); ACAPI_DisposeElemMemoHdls (&actual); });
   const auto* id = item.Get ("elementId"); UInt32 index = 0; double fraction = 0;
   if (id == nullptr || !item.Get ("index", index) || !item.Get ("fraction", fraction)) { results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "Missing split parameters.")); continue; }
   element.header.guid = GetGuidFromObjectState (*id);
   if (seen.Contains (element.header.guid)) { results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "One split per element per batch; indices refer to the original topology.")); continue; } seen.Add (element.header.guid);
   auto error = ACAPI_Element_Get (&element); const auto type = GetElemTypeId (element.header); const bool column = type == API_ColumnID;
   if (error != NoError || (!column && type != API_BeamID)) { results.Push (CreateFailedExecutionResult (error == NoError ? APIERR_BADID : error, "Requires an existing Column or Beam.")); continue; }
   API_Attribute layer = {}; layer.header.typeID = API_LayerID; layer.header.index = element.header.layer;
   if (!ACAPI_Element_Filter (element.header.guid, APIFilt_IsEditable) || (ACAPI_Attribute_Get (&layer) == NoError && (layer.header.flags & APILay_Locked) != 0)) { results.Push (CreateFailedExecutionResult (APIERR_LOCKEDLAY, "Element is not editable or layer is locked.")); continue; }
   const UInt32 count = column ? element.column.nSegments : element.beam.nSegments;
   const UInt32 nCuts = column ? element.column.nCuts : element.beam.nCuts, nSchemes = column ? element.column.nSchemes : element.beam.nSchemes, nProfiles = column ? element.column.nProfiles : element.beam.nProfiles;
   if (nCuts != count + 1 || nSchemes != count || nProfiles != 0) { results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "Split requires one scheme per segment, N+1 cuts, and no custom profile memo records.")); continue; }
   const UInt64 memoMask = (column ? APIMemoMask_ColumnSegment : APIMemoMask_BeamSegment) | APIMemoMask_AssemblySegmentCut | APIMemoMask_AssemblySegmentScheme;
   error = ACAPI_Element_GetMemo (element.header.guid, &memo, memoMask);
   if (error != NoError) { results.Push (CreateFailedExecutionResult (error, "Cannot read assembly memo.")); continue; }
   NativeError validation = column ? Split (memo.columnSegments, count, memo.assemblySegmentCuts, memo.assemblySegmentSchemes, index, fraction, replacement.columnSegments, replacement.assemblySegmentCuts, replacement.assemblySegmentSchemes) : Split (memo.beamSegments, count, memo.assemblySegmentCuts, memo.assemblySegmentSchemes, index, fraction, replacement.beamSegments, replacement.assemblySegmentCuts, replacement.assemblySegmentSchemes);
   if (validation.HasValue ()) { results.Push (CreateFailedExecutionResult (APIERR_BADPARS, validation.Get ())); continue; }
   if (column) {
    element.column.nSegments = count + 1; element.column.nCuts = count + 2; element.column.nSchemes = count + 1;
    ACAPI_ELEMENT_MASK_SET (mask, API_ColumnType, nSegments); ACAPI_ELEMENT_MASK_SET (mask, API_ColumnType, nCuts); ACAPI_ELEMENT_MASK_SET (mask, API_ColumnType, nSchemes);
   } else {
    element.beam.nSegments = count + 1; element.beam.nCuts = count + 2; element.beam.nSchemes = count + 1;
    ACAPI_ELEMENT_MASK_SET (mask, API_BeamType, nSegments); ACAPI_ELEMENT_MASK_SET (mask, API_BeamType, nCuts); ACAPI_ELEMENT_MASK_SET (mask, API_BeamType, nSchemes);
   }
   error = ACAPI_Element_Change (&element, &mask, &replacement, memoMask, true);
   if (error != NoError) { results.Push (CreateFailedExecutionResult (error, "Archicad rejected segment split.")); continue; }
   error = ACAPI_Element_Get (&element); if (error == NoError) error = ACAPI_Element_GetMemo (element.header.guid, &actual, memoMask);
   bool verified = error == NoError && (column ? element.column.nSegments : element.beam.nSegments) == count + 1 && (column ? element.column.nCuts : element.beam.nCuts) == count + 2 && (column ? element.column.nSchemes : element.beam.nSchemes) == count + 1;
   verified = verified && (column ? CheckSegments (replacement.columnSegments, actual.columnSegments, count + 1, index) : CheckSegments (replacement.beamSegments, actual.beamSegments, count + 1, index));
   verified = verified && Capacity (actual.assemblySegmentCuts) >= count + 2 && Capacity (actual.assemblySegmentSchemes) >= count + 1;
   if (verified) {
    for (UIndex i = 0; i < count + 2; ++i) verified = verified && Matches (replacement.assemblySegmentCuts[i], actual.assemblySegmentCuts[i]);
    for (UIndex i = 0; i < count + 1; ++i) verified = verified && Matches (replacement.assemblySegmentSchemes[i], actual.assemblySegmentSchemes[i]);
   }
   if (!verified) { auto failed = CreateFailedExecutionResult (APIERR_GENERAL, "Split submitted but read-back differs/failed. Inspect assembly settings before retrying; a retry would split again."); failed.Add ("elementId", CreateGuidObjectState (element.header.guid)); results.Push (failed); continue; }
   auto result = CreateSuccessfulExecutionResult (); result.Add ("elementId", CreateGuidObjectState (element.header.guid)); result.Add ("segmentCount", count + 1); result.Add ("verified", true); results.Push (result);
  }
  return NoError;
 });
 GS::ObjectState output; const auto& list = output.AddList<GS::ObjectState> ("results");
 if (err != NoError) list (CreateFailedExecutionResult (err, "Batch failed; inspect before retrying.")); else for (const auto& result : results) list (result);
 return output;
#endif
}
