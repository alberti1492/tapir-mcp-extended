#include "AdvancedNativeCommands.hpp"
#include "NativeElementCodecs.hpp"
#include "AdvancedNativeGeometry.hpp"
#include <cmath>
#include <cstring>
#include <limits>

GS::String GetNativeToolDefaultsCommand::GetName () const { return "GetNativeToolDefaults"; }
GS::Optional<GS::UniString> GetNativeToolDefaultsCommand::GetInputParametersSchema () const {
 return R"({"type":"object","properties":{"elementTypes":{"type":"array","items":{"type":"string","enum":["Stair","Railing","CurtainWall"]},"minItems":1}},"required":["elementTypes"],"additionalProperties":false})";
}
GS::String SetNativeToolDefaultsCommand::GetName () const { return "SetNativeToolDefaults"; }
GS::Optional<GS::UniString> SetNativeToolDefaultsCommand::GetInputParametersSchema () const {
 return R"({"type":"object","properties":{"toolSettings":{"type":"array","items":{"$ref":"#/NativeToolSettings"},"minItems":1}},"required":["toolSettings"],"additionalProperties":false})";
}
GS::String GetElementGeometryCommand::GetName () const { return "GetElementGeometry"; }
GS::Optional<GS::UniString> GetElementGeometryCommand::GetInputParametersSchema () const {
 return R"({"type":"object","properties":{"elements":{"$ref":"#/Elements"}},"required":["elements"],"additionalProperties":false})";
}
GS::String SetElementGeometryCommand::GetName () const { return "SetElementGeometry"; }
GS::Optional<GS::UniString> SetElementGeometryCommand::GetInputParametersSchema () const {
 return R"({"type":"object","properties":{"elementsWithGeometry":{"type":"array","items":{"type":"object","properties":{"elementId":{"$ref":"#/ElementId"},"geometry":{"$ref":"#/NativeAdvancedGeometry"}},"required":["elementId","geometry"],"additionalProperties":false},"minItems":1}},"required":["elementsWithGeometry"],"additionalProperties":false})";
}
GS::String GetAssemblySegmentSettingsCommand::GetName () const { return "GetAssemblySegmentSettings"; }
GS::Optional<GS::UniString> GetAssemblySegmentSettingsCommand::GetInputParametersSchema () const {
 return R"({"type":"object","properties":{"elements":{"$ref":"#/Elements"}},"required":["elements"],"additionalProperties":false})";
}
GS::String SetAssemblySegmentSettingsCommand::GetName () const { return "SetAssemblySegmentSettings"; }
GS::Optional<GS::UniString> SetAssemblySegmentSettingsCommand::GetInputParametersSchema () const {
 return R"({"type":"object","properties":{"elementsWithSegments":{"type":"array","items":{"type":"object","properties":{"elementId":{"$ref":"#/ElementId"},"settings":{"$ref":"#/NativeAssemblySettings"}},"required":["elementId","settings"],"additionalProperties":false},"minItems":1}},"required":["elementsWithSegments"],"additionalProperties":false})";
}
GS::Optional<GS::UniString> AdvancedNativeCommandBase::GetRawResponseSchema () const {
 return R"({"type":"object","properties":{"results":{"type":"array","items":{"type":"object"}}},"required":["results"],"additionalProperties":false})";
}

#ifdef ServerMainVers_2900
namespace {
using namespace NativeBinding;
UInt64 RequiredMemo (const API_Element& element, bool geometry) {
    const auto type = GetElemTypeId (element.header);
    if (geometry && type == API_ShellID) return APIMemoMask_Polygon;
    if (geometry && type == API_RoofID) return APIMemoMask_Polygon | APIMemoMask_AdditionalPolygon;
    if (geometry && type == API_CurtainWallSegmentID) return APIMemoMask_CWSegContour;
    if (!geometry && type == API_ColumnID) return APIMemoMask_ColumnSegment | APIMemoMask_AssemblySegmentCut | APIMemoMask_AssemblySegmentScheme;
    if (!geometry && type == API_BeamID) return APIMemoMask_BeamSegment | APIMemoMask_AssemblySegmentCut | APIMemoMask_AssemblySegmentScheme;
    return APIMemoMask_All;
}
using namespace AdvancedGeometry;
template<class T> USize PtrSize (T* data) { return data == nullptr ? 0 : BMGetPtrSize (reinterpret_cast<GSConstPtr> (data)) / sizeof (T); }
template<class T> void AddLineData (GS::ObjectState& output, const char* key, const T* data, USize count, bool edge) {
    if (data == nullptr || count < 2) return;
    const USize capacity = PtrSize (data), offset = capacity > count ? 1 : 0, expected = edge ? count - 1 : count;
    if (capacity < offset + expected) return;
    const auto& list = output.AddList<GS::ObjectState> (key);
    for (UIndex i = 0; i < expected; ++i) list (NativeCodec<T>::Read (data[i + offset]));
}
template<class T> void AddLine (GS::ObjectState& out, const char* name, const T& line) {
    if (line.polygon.nCoords < 2 || line.coords == nullptr) return;
    auto data = ReadPolygon (line.polygon, line.coords, line.pends, line.parcs);
    AddLineData (data, "edges", line.edgeData, line.polygon.nCoords, true);
    AddLineData (data, "vertices", line.vertexData, line.polygon.nCoords, false);
    out.Add (name, data);
}
template<class T> NativeError PatchLineData (const GS::ObjectState& input, const char* key, T* data, USize count, bool edge, bool& changed) {
    if (!input.Contains (key)) return {};
    GS::Array<GS::ObjectState> items;
    const USize capacity = PtrSize (data), offset = capacity > count ? 1 : 0, expected = edge ? count - 1 : count;
    if (count < 2 || !input.Get (key, items) || items.GetSize () != expected || capacity < offset + expected) return NativeError ("Edge/vertex settings must match the existing line data count.");
    for (UIndex i = 0; i < expected; ++i) {
        T mask = {};
        if (auto e = NativeCodec<T>::Apply (items[i], data[i + offset], mask, changed); e.HasValue ()) return e;
    }
    return {};
}
template<class T> NativeError PatchLine (const GS::ObjectState& input, const char* name, T& line, bool& changed) {
    if (!input.Contains (name)) return {};
    const auto* patch = input.Get (name);
    if (patch == nullptr) return NativeInvalid (name);
    if (auto e = PatchPolygon (*patch, line.polygon, line.coords, line.pends, line.parcs, changed); e.HasValue ()) return e;
    if (auto e = PatchLineData (*patch, "edges", line.edgeData, line.polygon.nCoords, true, changed); e.HasValue ()) return e;
    return PatchLineData (*patch, "vertices", line.vertexData, line.polygon.nCoords, false, changed);
}
API_Polygon* ShellShape (API_Element& element, UIndex index) {
 if (element.shell.shellClass == API_ExtrudedShellID && index == 0) return &element.shell.u.extrudedShell.shellShape;
 if (element.shell.shellClass == API_RevolvedShellID && index == 0) return &element.shell.u.revolvedShell.shellShape;
 if (element.shell.shellClass == API_RuledShellID && index < 2) return index == 0 ? &element.shell.u.ruledShell.shellShape1 : &element.shell.u.ruledShell.shellShape2;
 return nullptr;
}
NativeError PatchSimplePolygon (const GS::ObjectState& input, API_Polygon& poly, API_Coord** coords, Int32** ends, API_PolyArc**& arcs, bool& changed) {
 if (auto e = CheckNativeKeys (input, {"coordinates", "polygonEnds", "arcs"}); e.HasValue ()) return e;
 return PatchPolygon (input, poly, coords, ends, arcs, changed);
}
GS::ObjectState ReadGeometry (const API_Element& element, const API_ElementMemo& memo, const Stories& stories) {
    GS::ObjectState result;
    const auto type = GetElemTypeId (element.header);
    if (type == API_StairID) {
        AddLine (result, "baseline", memo.stairBaseLine);
        AddLine (result, "walkingLine", memo.stairWalkingLine);
        AddLine (result, "customWalkingLine", memo.stairCustomWalkLine);
        AddLine (result, "centerWalkingLine", memo.stairCenterWalkLine);
        GS::ObjectState boundaries;
        AddLine (boundaries, "0", memo.stairBoundary[0]); AddLine (boundaries, "1", memo.stairBoundary[1]);
        result.Add ("boundaries", boundaries);
    } else if (type == API_RailingID) {
        GS::ObjectState reference;
        const auto& points = reference.AddList<GS::ObjectState> ("coordinates");
        const auto& heights = reference.AddList<double> ("vertexHeights");
        for (UIndex i = 1; i < HandleSize (memo.coords); ++i) {
            points (GS::ObjectState ("x", (*memo.coords)[i].x, "y", (*memo.coords)[i].y));
            heights (i < HandleSize (memo.polyZCoords) ? (*memo.polyZCoords)[i] : 0.0);
        }
        const auto& arcs = reference.AddList<GS::ObjectState> ("arcs");
        for (UIndex i = 0; i < HandleSize (memo.parcs); ++i) {
            const auto& arc = (*memo.parcs)[i];
            if (arc.begIndex >= 1 && arc.endIndex == arc.begIndex + 1 && std::abs (arc.arcAngle) >= 1e-9) arcs (GS::ObjectState ("begIndex", arc.begIndex, "endIndex", arc.endIndex, "arcAngle", arc.arcAngle));
        }
        reference.Add ("floorIndex", element.header.floorInd);
        reference.Add ("zCoordinate", GetZPos (element.header.floorInd, element.railing.bottomOffset, stories));
        result.Add ("reference", reference);
    } else if (type == API_RoofID) {
        const bool plane = element.roof.roofClass == API_PlaneRoofID;
        result.Add ("roofContour", ReadPolygon (plane ? element.roof.u.planeRoof.poly : element.roof.u.polyRoof.contourPolygon, memo.coords, memo.pends, memo.parcs));
        if (!plane) result.Add ("roofPivot", ReadPolygon (element.roof.u.polyRoof.pivotPolygon, memo.additionalPolyCoords, memo.additionalPolyPends, memo.additionalPolyParcs));
    } else if (type == API_ShellID) {
        AddNative (result, "shellBasePlane", element.shell.basePlane);
        result.Add ("shellIsFlipped", element.shell.isFlipped);
        API_Element copy = element;
        const auto& shapes = result.AddList<GS::ObjectState> ("shellShapes");
        for (UIndex i = 0; i < 2; ++i) if (const auto* poly = ShellShape (copy, i)) {
            const auto& shape = memo.shellShapes[i]; shapes (GS::ObjectState ("index", i, "polygon", ReadPolygon (*poly, shape.coords, shape.pends, shape.parcs)));
        }
        const auto& contours = result.AddList<GS::ObjectState> ("shellContours");
        const USize count = element.shell.numHoles + (element.shell.hasContour ? 1 : 0);
        for (UIndex i = 0; i < count && i < PtrSize (memo.shellContours); ++i) {
            const auto& c = memo.shellContours[i]; GS::ObjectState item ("index", i, "polygon", ReadPolygon (c.poly, c.coords, c.pends, c.parcs), "height", c.height);
            AddNative (item, "plane", c.plane); contours (item);
        }
        if (element.shell.shellClass == API_ExtrudedShellID) AddNative (result, "extrudedShell", element.shell.u.extrudedShell);
        if (element.shell.shellClass == API_RevolvedShellID) AddNative (result, "revolvedShell", element.shell.u.revolvedShell);
        if (element.shell.shellClass == API_RuledShellID) AddNative (result, "ruledShell", element.shell.u.ruledShell);
    } else if (type == API_CurtainWallSegmentID) {
        const auto& contours = result.AddList<GS::ObjectState> ("contours");
        for (UIndex i = 0; i < element.cwSegment.contourNum && i < PtrSize (memo.cWSegContour); ++i) {
            const auto& c = memo.cWSegContour[i];
            contours (GS::ObjectState ("index", i, "polygon", ReadPolygon (c.polygon, c.coords, c.pends, c.parcs)));
        }
    }
    return result;
}
NativeError PatchGeometry (API_Element& element, API_Element& mask, API_ElementMemo& memo, UInt64& memoMask, const GS::ObjectState& input, bool& changed, const Stories& stories) {
    const auto type = GetElemTypeId (element.header);
    if (type == API_StairID) {
        if (auto error = CheckNativeKeys (input, {"baseline", "walkingLine", "customWalkingLine", "centerWalkingLine", "boundaries", "reference"}); error.HasValue ()) return error;
        if (input.Contains ("reference") && input.Contains ("baseline")) return NativeError ("Supply either reference or baseline, not both.");
        if (auto e = PatchLine (input, "baseline", memo.stairBaseLine, changed); e.HasValue ()) return e;
        if (auto e = PatchLine (input, "walkingLine", memo.stairWalkingLine, changed); e.HasValue ()) return e;
        if (auto e = PatchLine (input, "customWalkingLine", memo.stairCustomWalkLine, changed); e.HasValue ()) return e;
        if (auto e = PatchLine (input, "centerWalkingLine", memo.stairCenterWalkLine, changed); e.HasValue ()) return e;
        if (const auto* b = input.Get ("boundaries")) {
            if (auto e = CheckNativeKeys (*b, {"0", "1"}); e.HasValue ()) return e;
            if (auto e = PatchLine (*b, "0", memo.stairBoundary[0], changed); e.HasValue ()) return e;
            if (auto e = PatchLine (*b, "1", memo.stairBoundary[1], changed); e.HasValue ()) return e;
        } else if (input.Contains ("boundaries")) return NativeInvalid ("boundaries");
        if (changed) memoMask |= APIMemoMask_Polygon;
    } else if (type == API_RoofID) {
        if (auto e = CheckNativeKeys (input, {"roofContour", "roofPivot"}); e.HasValue ()) return e;
        const bool plane = element.roof.roofClass == API_PlaneRoofID;
        if (const auto* p = input.Get ("roofContour")) {
            auto& poly = plane ? element.roof.u.planeRoof.poly : element.roof.u.polyRoof.contourPolygon;
            if (auto e = PatchSimplePolygon (*p, poly, memo.coords, memo.pends, memo.parcs, changed); e.HasValue ()) return e;
            memoMask |= APIMemoMask_Polygon;
            if (plane) ACAPI_ELEMENT_MASK_SET (mask, API_RoofType, u.planeRoof.poly);
            else ACAPI_ELEMENT_MASK_SET (mask, API_RoofType, u.polyRoof.contourPolygon);
        } else if (input.Contains ("roofContour")) return NativeInvalid ("roofContour");
        if (const auto* p = input.Get ("roofPivot")) {
            if (plane) return NativeError ("A single-plane roof has no pivot polygon.");
            if (auto e = PatchSimplePolygon (*p, element.roof.u.polyRoof.pivotPolygon, memo.additionalPolyCoords, memo.additionalPolyPends, memo.additionalPolyParcs, changed); e.HasValue ()) return e;
            memoMask |= APIMemoMask_AdditionalPolygon; ACAPI_ELEMENT_MASK_SET (mask, API_RoofType, u.polyRoof.pivotPolygon);
        } else if (input.Contains ("roofPivot")) return NativeInvalid ("roofPivot");
    } else if (type == API_ShellID) {
        if (auto e = CheckNativeKeys (input, {"shellShapes", "shellContours", "shellBasePlane", "shellIsFlipped", "extrudedShell", "revolvedShell", "ruledShell"}); e.HasValue ()) return e;
        GS::Array<GS::ObjectState> items; GS::HashSet<UInt32> seen;
        if (input.Contains ("shellShapes")) {
            if (!input.Get ("shellShapes", items)) return NativeInvalid ("shellShapes");
            for (const auto& item : items) {
                UInt32 i = 0; const auto* p = item.Get ("polygon");
                if (auto e = CheckNativeKeys (item, {"index", "polygon"}); e.HasValue ()) return e;
                if (!item.Get ("index", i) || i > 1 || seen.Contains (i) || p == nullptr) return NativeError ("Invalid or duplicate shell shape index.");
                auto* poly = ShellShape (element, i); if (poly == nullptr) return NativeError ("Shape index does not exist for this shell class."); seen.Add (i);
                auto& shape = memo.shellShapes[i];
                if (auto e = PatchSimplePolygon (*p, *poly, shape.coords, shape.pends, shape.parcs, changed); e.HasValue ()) return e;
            }
        }
        if (auto e = SetNative (input, "shellBasePlane", element.shell.basePlane, mask.shell.basePlane, changed); e.HasValue ()) return e;
        if (input.Contains ("shellBasePlane") && !IsInvertible (element.shell.basePlane)) return NativeError ("Shell base plane must be invertible.");
        if (auto e = SetNative (input, "shellIsFlipped", element.shell.isFlipped, mask.shell.isFlipped, changed); e.HasValue ()) return e;
        seen.Clear ();
        if (input.Contains ("shellContours")) {
            if (!input.Get ("shellContours", items)) return NativeInvalid ("shellContours");
            const USize count = element.shell.numHoles + (element.shell.hasContour ? 1 : 0);
            for (const auto& item : items) {
                UInt32 i = 0;
                if (auto e = CheckNativeKeys (item, {"index", "polygon", "plane", "height"}); e.HasValue ()) return e;
                if (!item.Get ("index", i) || i >= count || i >= PtrSize (memo.shellContours) || seen.Contains (i)) return NativeError ("Invalid or duplicate shell contour index."); seen.Add (i);
                auto& c = memo.shellContours[i];
                if (const auto* p = item.Get ("polygon")) { if (auto e = PatchSimplePolygon (*p, c.poly, c.coords, c.pends, c.parcs, changed); e.HasValue ()) return e; }
                else if (item.Contains ("polygon")) return NativeInvalid ("polygon");
                API_Tranmat planeMask = {}; double heightMask = 0;
                if (auto e = SetNative (item, "plane", c.plane, planeMask, changed); e.HasValue ()) return e;
                if (auto e = SetNative (item, "height", c.height, heightMask, changed); e.HasValue ()) return e;
                if (item.Contains ("plane") && !IsInvertible (c.plane)) return NativeError ("Shell contour plane must be invertible.");
                if (element.shell.hasContour && i == 0 && c.height != 0) return NativeError ("Outside shell contour height must remain zero.");
            }
        }
        if (input.Contains ("extrudedShell")) {
            if (element.shell.shellClass != API_ExtrudedShellID) return NativeError ("extrudedShell requires an extruded shell.");
            if (auto e = SetNative (input, "extrudedShell", element.shell.u.extrudedShell, mask.shell.u.extrudedShell, changed); e.HasValue ()) return e;
            const auto& v = element.shell.u.extrudedShell.extrusionVector;
            if (v.x*v.x+v.y*v.y+v.z*v.z < 1e-18) return NativeError ("Extrusion vector must not be zero.");
        }
        if (input.Contains ("revolvedShell")) {
            if (element.shell.shellClass != API_RevolvedShellID) return NativeError ("revolvedShell requires a revolved shell.");
            if (auto e = SetNative (input, "revolvedShell", element.shell.u.revolvedShell, mask.shell.u.revolvedShell, changed); e.HasValue ()) return e;
        }
        if (input.Contains ("ruledShell")) {
            if (element.shell.shellClass != API_RuledShellID) return NativeError ("ruledShell requires a ruled shell.");
            if (auto e = SetNative (input, "ruledShell", element.shell.u.ruledShell, mask.shell.u.ruledShell, changed); e.HasValue ()) return e;
        }
        if (const auto* p = input.Get ("revolvedShell")) if (p->Contains ("axisBase") && !IsInvertible (element.shell.u.revolvedShell.axisBase)) return NativeError ("Revolution axis plane must be invertible.");
        if (const auto* p = input.Get ("ruledShell")) {
            if (p->Contains ("plane1") && !IsInvertible (element.shell.u.ruledShell.plane1)) return NativeError ("First ruled plane must be invertible.");
            if (p->Contains ("plane2") && !IsInvertible (element.shell.u.ruledShell.plane2)) return NativeError ("Second ruled plane must be invertible.");
        }
        if (changed) { memoMask |= APIMemoMask_Polygon; ACAPI_ELEMENT_MASK_SET (mask, API_ShellType, u); }
    } else if (type == API_CurtainWallSegmentID) {
        if (auto e = CheckNativeKeys (input, {"contours"}); e.HasValue ()) return e;
        GS::Array<GS::ObjectState> items; GS::HashSet<UInt32> seen;
        if (!input.Get ("contours", items)) return NativeInvalid ("contours");
        for (const auto& item : items) {
            UInt32 i = 0; const auto* polygon = item.Get ("polygon");
            if (auto e = CheckNativeKeys (item, {"index", "polygon"}); e.HasValue ()) return e;
            if (!item.Get ("index", i) || i >= element.cwSegment.contourNum || i >= PtrSize (memo.cWSegContour) || seen.Contains (i) || polygon == nullptr) return NativeError ("Invalid or duplicate contour index.");
            if (auto e = CheckNativeKeys (*polygon, {"coordinates", "polygonEnds", "arcs"}); e.HasValue ()) return e;
            seen.Add (i); auto& c = memo.cWSegContour[i];
            if (auto e = PatchPolygon (*polygon, c.polygon, c.coords, c.pends, c.parcs, changed); e.HasValue ()) return e;
        }
        if (changed) memoMask |= APIMemoMask_CWSegContour;
    } else if (type == API_RailingID) {
        if (auto e = CheckNativeKeys (input, {"reference"}); e.HasValue ()) return e;
    } else return NativeError ("Geometry requires a Stair, Railing, CurtainWallSegment, Roof or Shell. Use segment GUIDs for curtain walls.");
    if (const auto* reference = input.Get ("reference")) {
        GS::ObjectState settings ("elementType", GetElementTypeNonLocalizedName (type), "geometry", *reference);
        if (auto e = NativeElements::Apply (element, mask, memo, memoMask, changed, stories, settings, false); e.HasValue ()) return NativeError ("Archicad native reference validation failed.");
    } else if (input.Contains ("reference")) return NativeInvalid ("reference");
    return {};
}
template<class T> void ReadIndexed (GS::ObjectState& out, const char* key, T* values, UInt32 count) {
    const auto& list = out.AddList<GS::ObjectState> (key);
    for (UIndex i = 0; i < count && i < PtrSize (values); ++i) list (GS::ObjectState ("index", i, "parameters", NativeCodec<T>::Read (values[i])));
}
template<class T> NativeError PatchIndexed (const GS::ObjectState& input, const char* key, T* values, UInt32 count, bool& changed) {
    if (!input.Contains (key)) return {};
    GS::Array<GS::ObjectState> items; GS::HashSet<UInt32> seen;
    if (!input.Get (key, items)) return NativeInvalid (key);
    for (const auto& item : items) {
        UInt32 i = 0; const auto* params = item.Get ("parameters"); T mask = {};
        if (auto e = CheckNativeKeys (item, {"index", "parameters"}); e.HasValue ()) return e;
        if (!item.Get ("index", i) || i >= count || i >= PtrSize (values) || seen.Contains (i) || params == nullptr) return NativeError ("Invalid or duplicate segment/cut/scheme index.");
        seen.Add (i);
        if (auto e = NativeCodec<T>::Apply (*params, values[i], mask, changed); e.HasValue ()) return e;
    }
    return {};
}
GS::ObjectState ReadAssembly (const API_Element& element, const API_ElementMemo& memo) {
    GS::ObjectState result;
    const bool column = GetElemTypeId (element.header) == API_ColumnID;
    if (column) ReadIndexed (result, "columnSegments", memo.columnSegments, element.column.nSegments);
    else ReadIndexed (result, "beamSegments", memo.beamSegments, element.beam.nSegments);
    ReadIndexed (result, "cuts", memo.assemblySegmentCuts, column ? element.column.nCuts : element.beam.nCuts);
    ReadIndexed (result, "schemes", memo.assemblySegmentSchemes, column ? element.column.nSchemes : element.beam.nSchemes);
    return result;
}
NativeError PatchAssembly (const API_Element& element, API_ElementMemo& memo, UInt64& memoMask, const GS::ObjectState& input, bool& changed) {
    const bool column = GetElemTypeId (element.header) == API_ColumnID;
    if (auto e = CheckNativeKeys (input, column ? std::initializer_list<const char*> {"columnSegments", "cuts", "schemes"} : std::initializer_list<const char*> {"beamSegments", "cuts", "schemes"}); e.HasValue ()) return e;
    if (column) {
        if (auto e = PatchIndexed (input, "columnSegments", memo.columnSegments, element.column.nSegments, changed); e.HasValue ()) return e;
        if (input.Contains ("columnSegments")) memoMask |= APIMemoMask_ColumnSegment;
    } else {
        if (auto e = PatchIndexed (input, "beamSegments", memo.beamSegments, element.beam.nSegments, changed); e.HasValue ()) return e;
        if (input.Contains ("beamSegments")) memoMask |= APIMemoMask_BeamSegment;
    }
    if (auto e = PatchIndexed (input, "cuts", memo.assemblySegmentCuts, column ? element.column.nCuts : element.beam.nCuts, changed); e.HasValue ()) return e;
    if (auto e = PatchIndexed (input, "schemes", memo.assemblySegmentSchemes, column ? element.column.nSchemes : element.beam.nSchemes, changed); e.HasValue ()) return e;
    if (input.Contains ("cuts")) memoMask |= APIMemoMask_AssemblySegmentCut;
    if (input.Contains ("schemes")) memoMask |= APIMemoMask_AssemblySegmentScheme;
    // Validate all resulting dimensions, including omitted values inherited from the element.
    const UInt32 n = column ? element.column.nSegments : element.beam.nSegments;
    for (UIndex i = 0; i < n; ++i) {
        if ((column && i >= PtrSize (memo.columnSegments)) || (!column && i >= PtrSize (memo.beamSegments))) return NativeError ("Truncated segment memo.");
        const auto& data = column ? memo.columnSegments[i].assemblySegmentData : memo.beamSegments[i].assemblySegmentData;
        if (!(data.nominalWidth > 0 && data.nominalHeight > 0) || (!data.isHomogeneous && !(data.endWidth > 0 && data.endHeight > 0))) return NativeError ("Segment dimensions must be positive.");
    }
    return {};
}
}
#endif

GS::ObjectState AdvancedNativeCommandBase::Execute (const GS::ObjectState& input, GS::ProcessControl&) const {
#ifndef ServerMainVers_2900
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "Requires Archicad 29 or later.");
#else
    const auto name = GetName ();
    const bool defaults = name == "GetNativeToolDefaults" || name == "SetNativeToolDefaults";
    const bool geometry = name == "GetElementGeometry" || name == "SetElementGeometry";
    const bool writing = name == "SetNativeToolDefaults" || name == "SetElementGeometry" || name == "SetAssemblySegmentSettings";
    GS::Array<GS::ObjectState> results;
    const auto stories = GetStories ();
    auto run = [&] () -> GSErrCode {
        GS::Array<GS::ObjectState> items;
        GS::Array<GS::UniString> types;
        if (defaults && !writing) {
            input.Get ("elementTypes", types);
            for (const auto& type : types) items.Push (GS::ObjectState ("elementType", type));
        } else if (!input.Get (defaults ? "toolSettings" : writing ? (geometry ? "elementsWithGeometry" : "elementsWithSegments") : "elements", items)) return APIERR_BADPARS;
        for (const auto& item : items) {
            API_Element element = {}, mask = {}; API_ElementMemo memo = {}; UInt64 memoMask = 0; bool changed = false;
            const GS::OnExit dispose ([&] () { ACAPI_DisposeElemMemoHdls (&memo); });
            GSErrCode err = NoError;
            if (defaults) {
                GS::UniString type; item.Get ("elementType", type);
                if (type == "Stair") element.header.type = API_StairID;
                else if (type == "Railing") element.header.type = API_RailingID;
                else if (type == "CurtainWall") element.header.type = API_CurtainWallID;
                else { results.Push (CreateFailedExecutionResult (APIERR_BADID, "Unsupported tool type.")); continue; }
                err = ACAPI_Element_GetDefaults (&element, &memo);
            } else {
                const auto* id = item.Get ("elementId");
                if (id == nullptr) { results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "elementId missing.")); continue; }
                element.header.guid = GetGuidFromObjectState (*id); err = ACAPI_Element_Get (&element);
                if (err == NoError) err = ACAPI_Element_GetMemo (element.header.guid, &memo, RequiredMemo (element, geometry));
            }
            if (err != NoError) { results.Push (CreateFailedExecutionResult (err, "Failed to read element/defaults and memo.")); continue; }
            const auto type = GetElemTypeId (element.header);
            if (!defaults && !geometry && type != API_ColumnID && type != API_BeamID) { results.Push (CreateFailedExecutionResult (APIERR_BADID, "Requires Column or Beam.")); continue; }
            if (!defaults && geometry && type != API_StairID && type != API_RailingID && type != API_CurtainWallSegmentID && type != API_RoofID && type != API_ShellID) { results.Push (CreateFailedExecutionResult (APIERR_BADID, "Requires Stair, Railing, CurtainWallSegment, Roof or Shell.")); continue; }
            if (!defaults && geometry && type == API_CurtainWallSegmentID && PtrSize (memo.cWSegContour) < element.cwSegment.contourNum) { results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "Curtain-wall contour memo is truncated.")); continue; }
            if (writing) {
                if (!defaults) {
                    API_Attribute layer = {}; layer.header.typeID = API_LayerID; layer.header.index = element.header.layer;
                    if (ACAPI_Attribute_Get (&layer) == NoError && (layer.header.flags & APILay_Locked) != 0) { results.Push (CreateFailedExecutionResult (APIERR_LOCKEDLAY, "The element layer is locked.")); continue; }
                }
                if (!defaults && !ACAPI_Element_Filter (element.header.guid, APIFilt_IsEditable)) { results.Push (CreateFailedExecutionResult (APIERR_GENERAL, "Element is not editable.")); continue; }
                GS::Optional<GS::UniString> validation;
                if (defaults) {
                    if (item.Contains ("geometry")) validation = "Tool defaults do not accept placed reference geometry.";
                    else if (auto e = NativeElements::Apply (element, mask, memo, memoMask, changed, stories, item, true); e.HasValue ()) validation = "Invalid native tool settings.";
                } else {
                    const auto* patch = item.Get (geometry ? "geometry" : "settings");
                    if (patch == nullptr) validation = "Missing geometry/settings object.";
                    else validation = geometry ? PatchGeometry (element, mask, memo, memoMask, *patch, changed, stories) : PatchAssembly (element, memo, memoMask, *patch, changed);
                }
                if (validation.HasValue ()) { results.Push (CreateFailedExecutionResult (APIERR_BADPARS, validation.Get ())); continue; }
                if (changed) {
                    if (defaults) err = type == API_StairID || type == API_CurtainWallID ? ACAPI_Element_ChangeDefaultsExt (&element, &memo, &mask, 0, nullptr) : ACAPI_Element_ChangeDefaults (&element, &memo, &mask);
                    else if (type == API_StairID && geometry) err = ACAPI_Element_ChangeExt (&element, &mask, &memo, memoMask, 0, nullptr, true, 0);
                    else err = ACAPI_Element_Change (&element, &mask, memoMask != 0 ? &memo : nullptr, memoMask, true);
                }
                if (err != NoError) { results.Push (CreateFailedExecutionResult (err, "Archicad rejected the requested change.")); continue; }
                if (!defaults) {
                    ACAPI_DisposeElemMemoHdls (&memo); memo = {};
                    err = ACAPI_Element_Get (&element);
                    if (err == NoError) err = ACAPI_Element_GetMemo (element.header.guid, &memo, RequiredMemo (element, geometry));
                    if (err != NoError) { results.Push (CreateFailedExecutionResult (err, "Change submitted, but read-back failed; inspect before retrying.")); continue; }
                } else {
                    ACAPI_DisposeElemMemoHdls (&memo); memo = {};
                    err = ACAPI_Element_GetDefaults (&element, &memo);
                    if (err != NoError) { results.Push (CreateFailedExecutionResult (err, "Defaults submitted, but read-back failed.")); continue; }
                }
            }
            const auto actualSettings = defaults ? NativeElements::ReadToolSettings (element, memo) : geometry ? ReadGeometry (element, memo, stories) : ReadAssembly (element, memo);
            if (writing) {
                // Reapply the requested patch to the fresh read-back in memory only.
                // A residual difference means the API ignored/normalised a value.
                // Never write again automatically or return a false verification.
                API_Element checkMask = {}; UInt64 checkMemoMask = 0; bool differs = false;
                NativeError checkError;
                if (defaults) {
                    if (auto e = NativeElements::Apply (element, checkMask, memo, checkMemoMask, differs, stories, item, true); e.HasValue ()) checkError = "Tool default read-back validation failed.";
                } else {
                    const auto* patch = item.Get (geometry ? "geometry" : "settings");
                    checkError = geometry ? PatchGeometry (element, checkMask, memo, checkMemoMask, *patch, differs, stories) : PatchAssembly (element, memo, checkMemoMask, *patch, differs);
                }
                if (checkError.HasValue () || differs) {
                    auto failed = CreateFailedExecutionResult (APIERR_GENERAL, "Archicad accepted the call but did not preserve every requested value. Actual settings are returned; inspect before retrying. No automatic retry performed.");
                    failed.Add ("actualSettings", actualSettings); results.Push (failed); continue;
                }
            }
            auto result = CreateSuccessfulExecutionResult ();
            if (writing) result.Add ("verified", true);
            if (!defaults) result.Add ("elementId", CreateGuidObjectState (element.header.guid));
            result.Add ("elementType", GetElementTypeNonLocalizedName (type));
            if (geometry && type == API_CurtainWallSegmentID) {
                GS::ObjectState frame ("coordinateSpace", "segment-local-2D", "owner", CreateGuidObjectState (element.cwSegment.owner));
                AddNative (frame, "begin", element.cwSegment.begC); AddNative (frame, "end", element.cwSegment.endC);
                AddNative (frame, "gridOrigin", element.cwSegment.gridOrigin); AddNative (frame, "arcOrigin", element.cwSegment.arcOrigin);
                AddNative (frame, "extrusion", element.cwSegment.extrusion); AddNative (frame, "segmentType", element.cwSegment.segmentType);
                result.Add ("coordinateSystem", frame);
            }
            result.Add ("settings", actualSettings);
            results.Push (result);
        }
        return NoError;
    };
    const auto error = writing && !defaults ? ACAPI_CallUndoableCommand (GS::UniString (name), run) : run ();
    GS::ObjectState response; const auto& output = response.AddList<GS::ObjectState> ("results");
    if (error != NoError) output (CreateFailedExecutionResult (error, "Operation failed; inspect state before retrying."));
    else for (const auto& result : results) output (result);
    return response;
#endif
}
