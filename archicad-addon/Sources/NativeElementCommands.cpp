#include "NativeElementCommands.hpp"
#include "MigrationHelper.hpp"
#include "NativeElementCodecs.hpp"

#include <cmath>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <string>
#include <type_traits>

#ifdef ServerMainVers_2900
namespace {
using namespace NativeBinding;
#include "NativeElementDispatch.inc"

// Only replace handles owned by this memo. ACAPI_DisposeElemMemoHdls releases
// both the surviving and the replacement handles on every exit path.
template<class T> bool ResizeNativeHandle (T**& handle, USize count) {
    T** replacement = reinterpret_cast<T**> (BMAllocateHandle (count * sizeof (T), ALLOCATE_CLEAR, 0));
    if (replacement == nullptr) return false;
    if (handle != nullptr) BMKillHandle (reinterpret_cast<GSHandle*> (&handle));
    handle = replacement; return true;
}
template<class T> USize NativeHandleCount (T** handle) {
    return handle == nullptr ? 0 : BMGetHandleSize (reinterpret_cast<GSHandle> (handle)) / sizeof (T);
}
NativeError ApplyCurtainWallMemo (API_Element& element, API_Element& mask, API_ElementMemo& memo, UInt64& memoMask, bool& changed, const GS::ObjectState& os);
void ReadCurtainWallMemo (const API_Element& element, const API_ElementMemo& memo, GS::ObjectState& settings);
NativeError ApplyReferenceGeometry (API_Element& element, API_Element& mask, API_ElementMemo& memo,
    UInt64& memoMask, bool& changed, const Stories& stories, const GS::ObjectState& geometry, bool creating);
GS::Optional<GS::ObjectState> ReadReferenceGeometry (const API_Element& element, const Stories& stories, GS::ObjectState& settings);
}
#endif

namespace NativeElements {
GS::ObjectState ReadToolSettings (const API_Element& element, const API_ElementMemo& memo) {
#ifdef ServerMainVers_2900
    GS::ObjectState parameters, metadata;
    ReadNativeParameters (element, parameters, metadata);
    GS::ObjectState settings ("elementType", GetElementTypeNonLocalizedName (GetElemTypeId (element.header)), "parameters", parameters);
    if (GetElemTypeId (element.header) == API_CurtainWallID) ReadCurtainWallMemo (element, memo, settings);
    return settings;
#else
    (void) element; (void) memo; return {};
#endif
}

bool IsSupported (API_ElemTypeID type) {
#ifdef ServerMainVers_2900
    return NativeTypeSupported (type);
#else
    (void) type; return false;
#endif
}
GS::Optional<GS::ObjectState> Apply (API_Element& element, API_Element& mask, API_ElementMemo& memo,
    UInt64& memoMask, bool& changed, const Stories& stories, const GS::ObjectState& settings, bool creating)
{
#ifdef ServerMainVers_2900
    if (!creating) {
        API_Attribute layer = {}; layer.header.typeID = API_LayerID; layer.header.index = element.header.layer;
        if (ACAPI_Attribute_Get (&layer) == NoError && (layer.header.flags & APILay_Locked) != 0) return CreateErrorResponse (APIERR_LOCKEDLAY, "The element layer is locked.");
        if (!ACAPI_Element_Filter (element.header.guid, APIFilt_IsEditable)) return CreateErrorResponse (APIERR_GENERAL, "The element is not editable in the current project or Teamwork workspace.");
    }
    if (auto error = CheckNativeKeys (settings, {"elementType", "parameters", "geometry", "curtainWall"}); error.HasValue ()) return CreateErrorResponse (APIERR_BADPARS, error.Get ());
    GS::UniString typeName;
    const auto type = GetElemTypeId (element.header);
    if (!settings.Get ("elementType", typeName) || typeName != GetElementTypeNonLocalizedName (type)) return CreateErrorResponse (APIERR_BADPARS, "nativeSettings.elementType must match the actual element type.");
    if (const GS::ObjectState* parameters = settings.Get ("parameters")) {
        if (!creating && type == API_CurtainWallID) {
            double value = 0;
            if ((parameters->Get ("height", value) && std::abs (value - element.curtainWall.height) > 1e-8) || (parameters->Get ("angle", value) && std::abs (value - element.curtainWall.angle) > 1e-8))
                return CreateErrorResponse (APIERR_REFUSEDCMD, "Curtain wall height and angle are creation-only inputs in this endpoint; editing the segment contours is not implemented.");
        }
        if (auto error = ApplyNativeParameters (element, mask, *parameters, changed); error.HasValue ()) return CreateErrorResponse (APIERR_BADPARS, error.Get ());
    } else if (settings.Contains ("parameters")) return CreateErrorResponse (APIERR_BADPARS, "parameters must be an object.");
    if (const GS::ObjectState* geometry = settings.Get ("geometry")) {
        if (auto error = ApplyReferenceGeometry (element, mask, memo, memoMask, changed, stories, *geometry, creating); error.HasValue ()) return CreateErrorResponse (APIERR_BADPARS, error.Get ());
    } else if (settings.Contains ("geometry")) return CreateErrorResponse (APIERR_BADPARS, "geometry must be an object.");
    if (settings.Contains ("curtainWall")) {
        const auto* cw = settings.Get ("curtainWall");
        if ((type != API_CurtainWallID && type != API_CurtainWallSegmentID) || cw == nullptr) return CreateErrorResponse (APIERR_BADPARS, "curtainWall memo settings require a CurtainWall or CurtainWallSegment.");
        if (auto error = ApplyCurtainWallMemo (element, mask, memo, memoMask, changed, *cw); error.HasValue ()) return CreateErrorResponse (APIERR_BADPARS, error.Get ());
    }
    if (type == API_StairID) {
        const auto& stair = element.stair;
        if (!(stair.totalHeight > 0 && stair.flightWidth > 0 && stair.stepNum > 0 && stair.riserHeight > 0 && stair.treadDepth >= 0)) return CreateErrorResponse (APIERR_BADPARS, "Stair height, width, riser count and riser height must be positive; tread depth must be non-negative (zero is returned for automatically calculated stairs).");
        const auto* parameters = settings.Get ("parameters");
        if (parameters != nullptr && parameters->Contains ("totalHeight") && parameters->Contains ("stepNum") && parameters->Contains ("riserHeight") && std::abs (stair.totalHeight - stair.stepNum * stair.riserHeight) > 1e-6) return CreateErrorResponse (APIERR_BADPARS, "totalHeight must equal stepNum times riserHeight when all three are explicitly supplied.");
        if (stair.rules.riserHeightMinApplied && stair.rules.riserHeightMaxApplied && stair.rules.riserHeightMinValue > stair.rules.riserHeightMaxValue) return CreateErrorResponse (APIERR_BADPARS, "Stair riser-height minimum exceeds maximum.");
        if (stair.rules.treadDepthMinApplied && stair.rules.treadDepthMaxApplied && stair.rules.treadDepthMinValue > stair.rules.treadDepthMaxValue) return CreateErrorResponse (APIERR_BADPARS, "Stair tread-depth minimum exceeds maximum.");
    }
    if (type == API_RailingID && !(element.railing.defSegment.height > 0)) return CreateErrorResponse (APIERR_BADPARS, "Railing segment height must be positive.");
    if (type == API_CurtainWallID && !(element.curtainWall.height > 0)) return CreateErrorResponse (APIERR_BADPARS, "Curtain wall height must be positive.");
    return {};
#else
    (void) element; (void) mask; (void) memo; (void) memoMask; (void) changed; (void) stories; (void) settings; (void) creating;
    return CreateErrorResponse (APIERR_BADPARS, "nativeSettings requires Archicad 29 or newer.");
#endif
}
GS::Optional<GS::ObjectState> AddDetails (const API_Element& element, const Stories& stories, GS::ObjectState& details)
{
#ifdef ServerMainVers_2900
    GS::ObjectState parameters;
    GS::ObjectState metadata;
    ReadNativeParameters (element, parameters, metadata);
    GS::ObjectState settings ("elementType", GetElementTypeNonLocalizedName (GetElemTypeId (element.header)), "parameters", parameters);
    if (auto error = ReadReferenceGeometry (element, stories, settings); error.HasValue ()) return error;
    details.Add ("nativeSettings", settings);
    details.Add ("nativeMetadata", metadata);
    return {};
#else
    (void) element; (void) stories; (void) details;
    return CreateErrorResponse (APIERR_BADPARS, "Native element details require Archicad 29 or newer.");
#endif
}
}

#ifdef ServerMainVers_2900
namespace {
NativeError ApplyReferenceGeometry (API_Element& element, API_Element& mask, API_ElementMemo& memo,
    UInt64& memoMask, bool& changed, const Stories& stories, const GS::ObjectState& geometry, bool creating)
{
    const auto type = GetElemTypeId (element.header);
    if (type != API_StairID && type != API_RailingID && type != API_CurtainWallID) return NativeError ("Reference geometry is only available on a main Stair, Railing or CurtainWall.");
    if (auto error = CheckNativeKeys (geometry, {"coordinates", "arcs", "zCoordinate", "floorIndex", "vertexHeights", "edges", "vertices"}); error.HasValue ()) return error;
    if (type != API_StairID && (geometry.Contains ("edges") || geometry.Contains ("vertices"))) return NativeError ("edges and vertices are Stair-only settings.");
    if (type != API_RailingID && geometry.Contains ("vertexHeights")) return NativeError ("vertexHeights is a Railing-only setting.");
    API_Coord**& coords = type == API_StairID ? memo.stairBaseLine.coords : memo.coords;
    API_PolyArc**& arcs = type == API_StairID ? memo.stairBaseLine.parcs : memo.parcs;
    const USize oldCount = NativeHandleCount (coords) > 0 ? NativeHandleCount (coords) - 1 : 0;
    USize count = oldCount;
    GS::Array<GS::ObjectState> points;
    if (geometry.Contains ("coordinates")) {
        if (!geometry.Get ("coordinates", points) || points.GetSize () < 2) return NativeError ("coordinates requires at least two points.");
        count = points.GetSize ();
        if (!creating && count != oldCount) return NativeError ("Changing the vertex count of an existing hierarchical element is not supported; its topology IDs must be preserved.");
        for (UIndex i = 0; i < count; ++i) {
            const auto c = Get2DCoordinateFromObjectState (points[i]);
            if (!std::isfinite (c.x) || !std::isfinite (c.y)) return NativeError ("Reference coordinates must be finite.");
            if (i > 0) {
                const auto p = Get2DCoordinateFromObjectState (points[i - 1]);
                if (std::hypot (c.x - p.x, c.y - p.y) < 1e-9) return NativeError ("Reference line contains a zero-length segment.");
            }
        }
        bool same = !creating && count == oldCount;
        for (UIndex i = 0; same && i < count; ++i) {
            const auto point = Get2DCoordinateFromObjectState (points[i]);
            same = point.x == (*coords)[i + 1].x && point.y == (*coords)[i + 1].y;
        }
        if (!same) {
        if (!ResizeNativeHandle (coords, count + 1)) return NativeError ("Unable to allocate reference coordinates.");
        for (UIndex i = 0; i < count; ++i) (*coords)[i + 1] = Get2DCoordinateFromObjectState (points[i]);
        if (type == API_StairID) {
            memo.stairBaseLine.polygon.nCoords = count;
            memo.stairBaseLine.polygon.nSubPolys = 1;
            if (!ResizeNativeHandle (memo.stairBaseLine.pends, 2)) return NativeError ("Unable to allocate baseline ends.");
            (*memo.stairBaseLine.pends)[1] = count;
        } else if (type == API_RailingID) {
            element.railing.nVertices = count;
            ACAPI_ELEMENT_MASK_SET (mask, API_RailingType, nVertices);
        } else {
            element.curtainWall.nSegments = count - 1;
            ACAPI_ELEMENT_MASK_SET (mask, API_CurtainWallType, nSegments);
        }
        memoMask |= APIMemoMask_Polygon; changed = true;
        }
    }
    if (count < 2 && !geometry.IsEmpty ()) return NativeError ("Element has no usable reference line.");

    GS::Array<GS::ObjectState> arcItems;
    if (geometry.Contains ("arcs")) {
        if (!geometry.Get ("arcs", arcItems)) return NativeError ("arcs must be an array.");
        GS::HashSet<Int32> usedSegments;
        for (const auto& item : arcItems) {
            Int32 beg = 0, end = 0; double angle = 0;
            if (!item.Get ("begIndex", beg) || !item.Get ("endIndex", end) || !item.Get ("arcAngle", angle) || beg < 1 || end != beg + 1 || end > static_cast<Int32> (count) || !std::isfinite (angle) || std::abs (angle) < 1e-9 || std::abs (angle) >= 6.283185307179586 || usedSegments.Contains (beg)) return NativeError ("Invalid or duplicate reference arc; use consecutive 1-based indices and a non-zero angle smaller than 2*pi.");
            usedSegments.Add (beg);
        }
        bool sameArcs = !creating && NativeHandleCount (arcs) == arcItems.GetSize ();
        for (UIndex i = 0; sameArcs && i < arcItems.GetSize (); ++i) {
            Int32 beg = 0, end = 0; double angle = 0;
            arcItems[i].Get ("begIndex", beg); arcItems[i].Get ("endIndex", end); arcItems[i].Get ("arcAngle", angle);
            sameArcs = beg == (*arcs)[i].begIndex && end == (*arcs)[i].endIndex && angle == (*arcs)[i].arcAngle;
        }
        if (arcItems.IsEmpty ()) {
            sameArcs = !creating;
            for (UIndex i = 0; sameArcs && i < NativeHandleCount (arcs); ++i) sameArcs = std::abs ((*arcs)[i].arcAngle) < 1e-9;
        }
        if (!sameArcs) {
        if (arcItems.IsEmpty ()) {
            if (arcs != nullptr) BMKillHandle (reinterpret_cast<GSHandle*> (&arcs));
        } else {
            if (!ResizeNativeHandle (arcs, arcItems.GetSize ())) return NativeError ("Unable to allocate arcs.");
            for (UIndex i = 0; i < arcItems.GetSize (); ++i) {
                arcItems[i].Get ("begIndex", (*arcs)[i].begIndex);
                arcItems[i].Get ("endIndex", (*arcs)[i].endIndex);
                arcItems[i].Get ("arcAngle", (*arcs)[i].arcAngle);
            }
        }
        if (type == API_StairID) memo.stairBaseLine.polygon.nArcs = arcItems.GetSize ();
        memoMask |= APIMemoMask_Polygon; changed = true;
        }
    }

    double relativeZ = type == API_StairID ? element.stair.basePlane.basePoint.z : type == API_RailingID ? element.railing.bottomOffset : element.curtainWall.storyRelLevel;
    double absoluteZ = GetZPos (element.header.floorInd, relativeZ, stories);
    if (geometry.Contains ("zCoordinate") || geometry.Contains ("floorIndex")) {
        if (geometry.Contains ("zCoordinate") && (!geometry.Get ("zCoordinate", absoluteZ) || !std::isfinite (absoluteZ))) return NativeError ("zCoordinate must be finite.");
        const auto floor = ResolveFloorIndexAndOffset (geometry, "floorIndex", absoluteZ, stories);
        if (stories.find (floor.first) == stories.end ()) return NativeError ("floorIndex does not exist in this project.");
        if (creating || floor.first != element.header.floorInd || floor.second != relativeZ) {
        element.header.floorInd = floor.first;
        ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, floorInd);
        if (type == API_StairID) {
            element.stair.basePlane.basePoint.z = floor.second;
            ACAPI_ELEMENT_MASK_SET (mask, API_StairType, basePlane.basePoint.z);
        } else if (type == API_RailingID) {
            element.railing.bottomOffset = floor.second;
            ACAPI_ELEMENT_MASK_SET (mask, API_RailingType, bottomOffset);
        } else {
            element.curtainWall.planeOffset = floor.second;
            element.curtainWall.storyRelLevel = floor.second;
            ACAPI_ELEMENT_MASK_SET (mask, API_CurtainWallType, planeOffset);
            ACAPI_ELEMENT_MASK_SET (mask, API_CurtainWallType, storyRelLevel);
        }
        changed = true;
        }
    }
    if (type == API_RailingID && (creating || geometry.Contains ("vertexHeights"))) {
        GS::Array<double> heights;
        if (geometry.Contains ("vertexHeights") && (!GetNativeNumbers (geometry, "vertexHeights", heights) || heights.GetSize () != count)) return NativeError ("vertexHeights must have one entry per coordinate.");
        bool sameHeights = !creating && NativeHandleCount (memo.polyZCoords) == count + 1 && heights.GetSize () == count;
        for (UIndex i = 0; sameHeights && i < count; ++i) sameHeights = heights[i] == (*memo.polyZCoords)[i + 1];
        if (!sameHeights) {
        if (!ResizeNativeHandle (memo.polyZCoords, count + 1)) return NativeError ("Unable to allocate vertex heights.");
        for (UIndex i = 0; i < heights.GetSize (); ++i) {
            if (!std::isfinite (heights[i])) return NativeError ("Vertex heights must be finite.");
            (*memo.polyZCoords)[i + 1] = heights[i];
        }
        memoMask |= APIMemoMask_Polygon | APIMemoMask_MeshPolyZ; changed = true;
        }
    }
    if (type == API_StairID) {
        const auto applyData = [&] (const char* key, auto*& data, bool edge) -> NativeError {
            using T = typename std::remove_pointer<typename std::remove_reference<decltype (data)>::type>::type;
            if (!geometry.Contains (key)) return {};
            GS::Array<GS::ObjectState> items;
            const USize expected = edge ? count - 1 : count;
            if (!geometry.Get (key, items) || items.GetSize () != expected) return GS::UniString (key) + " has the wrong number of entries.";
            // Existing API arrays are retained, including their generated IDs. The
            // API's polygon arrays have an unused zero entry; read defensively below.
            bool dataChanged = false;
            if (data == nullptr) {
                dataChanged = true;
                data = reinterpret_cast<T*> (BMAllocatePtr ((count + 1) * sizeof (T), ALLOCATE_CLEAR, 0));
                if (data == nullptr) return NativeError ("Unable to allocate stair segment settings.");
                for (UIndex i = 1; i <= count; ++i) {
                    data[i].type = APISP_BaseLine;
                    data[i].geometryType = edge ? APISG_Edge : APISG_Vertex;
                }
            }
            const USize capacity = BMGetPtrSize (reinterpret_cast<GSPtr> (data)) / sizeof (T);
            const UIndex offset = capacity > count ? 1 : 0;
            if (capacity < expected + offset) return NativeError ("Stair data array is shorter than its reference line.");
            for (UIndex i = 0; i < expected; ++i) {
                T dataMask = {};
                if (auto error = NativeCodec<T>::Apply (items[i], data[i + offset], dataMask, dataChanged); error.HasValue ()) return error;
            }
            if (dataChanged) { memoMask |= APIMemoMask_Polygon; changed = true; }
            return {};
        };
        if (auto error = applyData ("edges", memo.stairBaseLine.edgeData, true); error.HasValue ()) return error;
        if (auto error = applyData ("vertices", memo.stairBaseLine.vertexData, false); error.HasValue ()) return error;
    }
    return {};
}

GS::Optional<GS::ObjectState> ReadReferenceGeometry (const API_Element& element, const Stories& stories, GS::ObjectState& settings)
{
    const auto type = GetElemTypeId (element.header);
    if (type != API_StairID && type != API_RailingID && type != API_CurtainWallID && type != API_CurtainWallSegmentID) return {};
    API_ElementMemo memo = {};
    const GS::OnExit dispose ([&] () { ACAPI_DisposeElemMemoHdls (&memo); });
    const auto err = ACAPI_Element_GetMemo (element.header.guid, &memo, APIMemoMask_All);
    if (err != NoError) return CreateErrorResponse (err, "Failed to read native reference geometry.");
    if (type == API_CurtainWallSegmentID) { ReadCurtainWallMemo (element, memo, settings); return {}; }
    API_Coord** coords = type == API_StairID ? memo.stairBaseLine.coords : memo.coords;
    API_PolyArc** arcs = type == API_StairID ? memo.stairBaseLine.parcs : memo.parcs;
    GS::ObjectState geometry;
    const auto& points = geometry.AddList<GS::ObjectState> ("coordinates");
    const USize capacity = NativeHandleCount (coords);
    for (UIndex i = 1; i < capacity; ++i) points (Create2DCoordinateObjectState ((*coords)[i]));
    const auto& arcItems = geometry.AddList<GS::ObjectState> ("arcs");
    for (UIndex i = 0; i < NativeHandleCount (arcs); ++i) if ((*arcs)[i].begIndex >= 1 && (*arcs)[i].endIndex == (*arcs)[i].begIndex + 1 && std::abs ((*arcs)[i].arcAngle) >= 1e-9) arcItems (GS::ObjectState ("begIndex", (*arcs)[i].begIndex, "endIndex", (*arcs)[i].endIndex, "arcAngle", (*arcs)[i].arcAngle));
    geometry.Add ("floorIndex", element.header.floorInd);
    const double offset = type == API_StairID ? element.stair.basePlane.basePoint.z : type == API_RailingID ? element.railing.bottomOffset : element.curtainWall.storyRelLevel;
    geometry.Add ("zCoordinate", GetZPos (element.header.floorInd, offset, stories));
    if (type == API_RailingID) {
        const auto& heights = geometry.AddList<double> ("vertexHeights");
        for (UIndex i = 1; i < capacity; ++i) heights (i < NativeHandleCount (memo.polyZCoords) ? (*memo.polyZCoords)[i] : 0.0);
    }
    if (type == API_StairID) {
        const auto addData = [&] (const char* key, const auto* data, bool edge) {
            using T = typename std::remove_cv<typename std::remove_pointer<decltype (data)>::type>::type;
            if (data == nullptr || capacity < 2) return;
            const USize count = capacity - 1;
            const USize dataCapacity = BMGetPtrSize (reinterpret_cast<GSConstPtr> (data)) / sizeof (T);
            const UIndex start = dataCapacity > count ? 1 : 0;
            const USize expected = edge ? count - 1 : count;
            if (dataCapacity < expected + start) return;
            const auto& items = geometry.AddList<GS::ObjectState> (key);
            for (UIndex i = 0; i < expected; ++i) items (NativeCodec<T>::Read (data[i + start]));
        };
        addData ("edges", memo.stairBaseLine.edgeData, true);
        addData ("vertices", memo.stairBaseLine.vertexData, false);
    }
    settings.Add ("geometry", geometry);
    if (type == API_CurtainWallID) ReadCurtainWallMemo (element, memo, settings);
    return {};
}
}
#endif

#ifdef ServerMainVers_2900
CreateRailingsCommand::CreateRailingsCommand () : CreateElementsCommandBase ("CreateRailings", API_RailingID, "railingsData") {}
GS::Optional<GS::UniString> CreateRailingsCommand::GetInputParametersSchema () const {
    return R"({"type":"object","properties":{"railingsData":{"type":"array","items":{"type":"object","properties":{
        "favoriteName":{"type":"string"},"coordinates":{"type":"array","items":{"$ref":"#/Coordinate2D"},"minItems":2},
        "zCoordinate":{"type":"number"},"floorIndex":{"type":"integer"},"height":{"type":"number","exclusiveMinimum":0},
        "arcs":{"type":"array","items":{"$ref":"#/NativeReferenceArc"}},"vertexHeights":{"type":"array","items":{"type":"number"}},
        "nativeSettings":{"$ref":"#/NativeRailingSettings"}},"required":["coordinates","zCoordinate"],"additionalProperties":false}}},"required":["railingsData"],"additionalProperties":false})";
}
GS::Optional<GS::ObjectState> CreateRailingsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const {
    GS::ObjectState geometry;
    GS::Array<double> heights;
    GS::Array<GS::ObjectState> points, arcs;
    parameters.Get ("coordinates", points); geometry = GS::ObjectState ("coordinates", points);
    if (parameters.Get ("arcs", arcs)) geometry.Add ("arcs", arcs);
    if (NativeBinding::GetNativeNumbers (parameters, "vertexHeights", heights)) geometry.Add ("vertexHeights", heights);
    double z = 0; parameters.Get ("zCoordinate", z); geometry.Add ("zCoordinate", z);
    short floor = 0; if (parameters.Get ("floorIndex", floor)) geometry.Add ("floorIndex", floor);
    GS::ObjectState native ("elementType", "Railing", "geometry", geometry);
    API_Element mask = {}; UInt64 memoMask = 0; bool changed = false;
    if (auto error = NativeElements::Apply (element, mask, memo, memoMask, changed, stories, native, true); error.HasValue ()) return error;
    double height = 0;
    if (parameters.Get ("height", height)) element.railing.defSegment.height = height;
    return {};
}

ModifyNativeElementsCommandBase::ModifyNativeElementsCommandBase (const GS::String& name, API_ElemTypeID type) : CommandBase (CommonSchema::Used), name (name), type (type) {}
GS::String ModifyNativeElementsCommandBase::GetName () const { return name; }
GS::Optional<GS::UniString> ModifyNativeElementsCommandBase::GetInputParametersSchema () const {
    return R"({"type":"object","properties":{"elementsWithSettings":{"type":"array","minItems":1,"items":{"type":"object","properties":{
        "elementId":{"$ref":"#/ElementId"},"nativeSettings":{"$ref":"#/NativeElementSettings"}},
        "required":["elementId","nativeSettings"],"additionalProperties":false}}},"required":["elementsWithSettings"],"additionalProperties":false})";
}
GS::Optional<GS::UniString> ModifyNativeElementsCommandBase::GetRawResponseSchema () const {
    return R"({"type":"object","properties":{"executionResults":{"$ref":"#/ExecutionResults"}},"required":["executionResults"],"additionalProperties":false})";
}
GS::ObjectState ModifyNativeElementsCommandBase::Execute (const GS::ObjectState& parameters, GS::ProcessControl&) const {
    GS::Array<GS::ObjectState> items;
    if (!parameters.Get ("elementsWithSettings", items)) return CreateErrorResponse (APIERR_BADPARS, "elementsWithSettings is missing.");
    const Stories stories = GetStories ();
    GS::Array<GS::ObjectState> results;
    const auto commandError = ACAPI_CallUndoableCommand (GS::UniString (name), [&] () -> GSErrCode {
        for (const auto& item : items) {
            const auto* id = item.Get ("elementId"); const auto* settings = item.Get ("nativeSettings");
            if (id == nullptr || settings == nullptr) { results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "elementId and nativeSettings are required.")); continue; }
            API_Element element = {}; element.header.guid = GetGuidFromObjectState (*id);
            auto err = ACAPI_Element_Get (&element);
            if (err != NoError) { results.Push (CreateFailedExecutionResult (err, "Failed to read element.")); continue; }
            const auto actualType = GetElemTypeId (element.header);
            // Main commands also accept their family members; this permits changes to
            // a handrail, frame or stair tread without replacing the owner element.
            if (!NativeElements::IsSupported (actualType) ||
                (type == API_StairID && !(actualType == API_StairID || actualType == API_TreadID || actualType == API_RiserID || actualType == API_StairStructureID)) ||
                (type == API_CurtainWallID && !(actualType == API_CurtainWallID || actualType == API_CurtainWallSegmentID || actualType == API_CurtainWallFrameID || actualType == API_CurtainWallPanelID || actualType == API_CurtainWallJunctionID || actualType == API_CurtainWallAccessoryID)) ||
                (type == API_RailingID && (actualType == API_StairID || actualType == API_TreadID || actualType == API_RiserID || actualType == API_StairStructureID || actualType == API_CurtainWallID || actualType == API_CurtainWallSegmentID || actualType == API_CurtainWallFrameID || actualType == API_CurtainWallPanelID || actualType == API_CurtainWallJunctionID || actualType == API_CurtainWallAccessoryID))) {
                results.Push (CreateFailedExecutionResult (APIERR_BADID, "Element is not in this command's supported family.")); continue;
            }
            API_Element mask = {}; API_ElementMemo memo = {}; UInt64 memoMask = 0; bool changed = false;
            const GS::OnExit dispose ([&] () { ACAPI_DisposeElemMemoHdls (&memo); });
            if (settings->Contains ("geometry") || settings->Contains ("curtainWall")) {
                err = ACAPI_Element_GetMemo (element.header.guid, &memo, APIMemoMask_All);
                if (err != NoError) { results.Push (CreateFailedExecutionResult (err, "Failed to read reference geometry.")); continue; }
            }
            if (auto error = NativeElements::Apply (element, mask, memo, memoMask, changed, stories, *settings, false); error.HasValue ()) { results.Push (CreateFailedExecutionResult (error.Get ())); continue; }
            if (!changed) {
                bool hasFields = false;
                for (const char* key : {"parameters", "geometry", "curtainWall"}) {
                    const auto* section = settings->Get (key);
                    hasFields = hasFields || (section != nullptr && !section->IsEmpty ());
                }
                results.Push (hasFields ? CreateSuccessfulExecutionResult () : CreateFailedExecutionResult (APIERR_BADPARS, "No writable fields supplied.")); continue;
            }
            err = actualType == API_StairID && memoMask != 0 ? ACAPI_Element_ChangeExt (&element, &mask, &memo, memoMask, 0, nullptr, true, 0) : ACAPI_Element_Change (&element, &mask, memoMask != 0 ? &memo : nullptr, memoMask, true);
            if (err != NoError) { results.Push (CreateFailedExecutionResult (err, "Archicad rejected the native element change.")); continue; }
            API_Element observed = {}; observed.header.guid = element.header.guid;
            API_Element observedMask = {}; API_ElementMemo observedMemo = {}; UInt64 observedMemoMask = 0; bool mismatch = false;
            const GS::OnExit disposeObserved ([&] () { ACAPI_DisposeElemMemoHdls (&observedMemo); });
            err = ACAPI_Element_Get (&observed);
            if (err == NoError && (settings->Contains ("geometry") || settings->Contains ("curtainWall"))) err = ACAPI_Element_GetMemo (observed.header.guid, &observedMemo, APIMemoMask_All);
            if (err != NoError) { results.Push (CreateFailedExecutionResult (err, "Change submitted, but verification read failed; inspect before retrying.")); continue; }
            const auto validation = NativeElements::Apply (observed, observedMask, observedMemo, observedMemoMask, mismatch, stories, *settings, false);
            if (validation.HasValue () || mismatch) {
                results.Push (CreateFailedExecutionResult (APIERR_GENERAL, "Archicad accepted the call but the read-back differs from the requested settings. The element may be partially changed; inspect before retrying.")); continue;
            }
            results.Push (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });
    GS::ObjectState response; const auto& output = response.AddList<GS::ObjectState> ("executionResults");
    for (UIndex i = 0; i < items.GetSize (); ++i) {
        if (commandError != NoError) output (CreateFailedExecutionResult (commandError, "The undoable command failed; no change is confirmed."));
        else if (i < results.GetSize ()) output (results[i]);
        else output (CreateFailedExecutionResult (APIERR_GENERAL, "Missing execution result."));
    }
    return response;
}
ModifyStairsCommand::ModifyStairsCommand () : ModifyNativeElementsCommandBase ("ModifyStairs", API_StairID) {}
ModifyRailingsCommand::ModifyRailingsCommand () : ModifyNativeElementsCommandBase ("ModifyRailings", API_RailingID) {}
ModifyCurtainWallsCommand::ModifyCurtainWallsCommand () : ModifyNativeElementsCommandBase ("ModifyCurtainWalls", API_CurtainWallID) {}

GS::String ModifyStairsCommand::GetName () const { return "ModifyStairs"; }

GS::String ModifyRailingsCommand::GetName () const { return "ModifyRailings"; }

GS::String ModifyCurtainWallsCommand::GetName () const { return "ModifyCurtainWalls"; }
GS::Optional<GS::UniString> ModifyStairsCommand::GetInputParametersSchema () const {
    return R"({"type":"object","properties":{"elementsWithSettings":{"type":"array","minItems":1,"items":{"type":"object","properties":{"elementId":{"$ref":"#/ElementId"},"nativeSettings":{"$ref":"#/NativeStairFamilySettings"}},"required":["elementId","nativeSettings"],"additionalProperties":false}}},"required":["elementsWithSettings"],"additionalProperties":false})";
}

GS::Optional<GS::UniString> ModifyRailingsCommand::GetInputParametersSchema () const {
    return R"({"type":"object","properties":{"elementsWithSettings":{"type":"array","minItems":1,"items":{"type":"object","properties":{"elementId":{"$ref":"#/ElementId"},"nativeSettings":{"$ref":"#/NativeRailingFamilySettings"}},"required":["elementId","nativeSettings"],"additionalProperties":false}}},"required":["elementsWithSettings"],"additionalProperties":false})";
}

GS::Optional<GS::UniString> ModifyCurtainWallsCommand::GetInputParametersSchema () const {
    return R"({"type":"object","properties":{"elementsWithSettings":{"type":"array","minItems":1,"items":{"type":"object","properties":{"elementId":{"$ref":"#/ElementId"},"nativeSettings":{"$ref":"#/NativeCurtainWallFamilySettings"}},"required":["elementId","nativeSettings"],"additionalProperties":false}}},"required":["elementsWithSettings"],"additionalProperties":false})";
}


#endif

#ifdef ServerMainVers_2900
namespace {
template<class T> USize NativePtrCount (const T* data) {
    return data == nullptr ? 0 : BMGetPtrSize (reinterpret_cast<GSConstPtr> (data)) / sizeof (T);
}
template<class T> bool ReplaceNativePtr (T*& data, const GS::Array<T>& values) {
    T* replacement = nullptr;
    if (!values.IsEmpty ()) {
        replacement = reinterpret_cast<T*> (BMAllocatePtr (values.GetSize () * sizeof (T), ALLOCATE_CLEAR, 0));
        if (replacement == nullptr) return false;
        for (UIndex i = 0; i < values.GetSize (); ++i) replacement[i] = values[i];
    }
    if (data != nullptr) BMKillPtr (reinterpret_cast<GSPtr*> (&data));
    data = replacement; return true;
}
NativeError ApplyNativeCWPattern (const GS::ObjectState& os, API_CWSegmentPatternData& pattern, bool& changed) {
    if (auto error = CheckNativeKeys (os, {"parameters", "sizes", "flexibleIndices"}); error.HasValue ()) return error;
    if (const auto* parameters = os.Get ("parameters")) {
        API_CWSegmentPatternData mask = {};
        if (auto error = NativeCodec<API_CWSegmentPatternData>::Apply (*parameters, pattern, mask, changed); error.HasValue ()) return error;
    }
    if (os.Contains ("sizes")) {
        GS::Array<double> sizes;
        if (!GetNativeNumbers (os, "sizes", sizes) || sizes.IsEmpty ()) return NativeError ("Pattern sizes must be a non-empty number array.");
        for (double size : sizes) if (!std::isfinite (size) || size <= 0) return NativeError ("Pattern sizes must be finite and positive.");
        bool same = NativePtrCount (pattern.pattern) == sizes.GetSize () && pattern.nPattern == sizes.GetSize ();
        for (UIndex i = 0; same && i < sizes.GetSize (); ++i) same = sizes[i] == pattern.pattern[i];
        if (!same) {
            if (!ReplaceNativePtr (pattern.pattern, sizes)) return NativeError ("Unable to allocate pattern sizes.");
            pattern.nPattern = sizes.GetSize (); changed = true;
        }
    }
    if (pattern.nPattern == 0 || NativePtrCount (pattern.pattern) < pattern.nPattern) return NativeError ("Curtain wall pattern is empty or truncated.");
    if (os.Contains ("flexibleIndices")) {
        GS::Array<UInt32> indices;
        if (os.Contains ("flexibleIndices")) {
            GS::Array<double> numericIndices;
            if (!GetNativeNumbers (os, "flexibleIndices", numericIndices)) return NativeError ("flexibleIndices must be an integer array.");
            for (double index : numericIndices) {
                if (!std::isfinite (index) || index < 0 || index > std::numeric_limits<UInt32>::max () || index != std::floor (index)) return NativeError ("flexibleIndices must contain non-negative integers.");
                indices.Push (static_cast<UInt32> (index));
            }
        }
        GS::HashSet<UInt32> unique;
        for (UInt32 i : indices) {
            if (i >= pattern.nPattern || unique.Contains (i)) return NativeError ("Invalid or duplicate flexible pattern index.");
            unique.Add (i);
        }
        bool same = NativePtrCount (pattern.flexibleIDs) == indices.GetSize () && pattern.nFlexibleIDs == indices.GetSize ();
        for (UIndex i = 0; same && i < indices.GetSize (); ++i) same = indices[i] == pattern.flexibleIDs[i];
        if (!same) {
            if (!ReplaceNativePtr (pattern.flexibleIDs, indices)) return NativeError ("Unable to allocate flexible indices.");
            pattern.nFlexibleIDs = indices.GetSize (); changed = true;
        }
    }
    if (NativePtrCount (pattern.flexibleIDs) < pattern.nFlexibleIDs) return NativeError ("Pattern flexible-index array is truncated.");
    for (UIndex i = 0; i < pattern.nFlexibleIDs; ++i) if (pattern.flexibleIDs[i] >= pattern.nPattern) return NativeError ("Resizing this pattern requires explicit valid flexibleIndices.");
    if (pattern.logic == APICWSePL_NumberOfDivisions && pattern.nDivisions == 0) return NativeError ("NumberOfDivisions requires a positive nDivisions.");
    if (pattern.endWithID >= pattern.nPattern) return NativeError ("endWithID exceeds the pattern size; supply a valid endWithID explicitly.");
    return {};
}
GS::ObjectState ReadNativeCWPattern (const API_CWSegmentPatternData& pattern) {
    GS::ObjectState result ("parameters", NativeCodec<API_CWSegmentPatternData>::Read (pattern));
    const auto& sizes = result.AddList<double> ("sizes");
    for (UIndex i = 0; i < pattern.nPattern && i < NativePtrCount (pattern.pattern); ++i) sizes (pattern.pattern[i]);
    const auto& flexible = result.AddList<UInt32> ("flexibleIndices");
    for (UIndex i = 0; i < pattern.nFlexibleIDs && i < NativePtrCount (pattern.flexibleIDs); ++i) flexible (pattern.flexibleIDs[i]);
    return result;
}
template<class T> NativeError ApplyNativeCWClasses (const GS::ObjectState& os, const char* key, T*& classes,
    UInt32& count, UInt32& maskCount, const T& seed, UInt32 firstClass, bool& changed)
{
    if (!os.Contains (key)) return {};
    GS::Array<GS::ObjectState> items;
    if (!os.Get (key, items)) return NativeInvalid (key);
    if (NativePtrCount (classes) < count) return NativeError ("Curtain wall class array is truncated.");
    GS::Array<T> values;
    bool classChanged = false;
    for (UIndex i = 0; i < count; ++i) values.Push (classes[i]);
    GS::HashSet<UInt32> seen;
    for (const auto& item : items) {
        if (auto error = CheckNativeKeys (item, {"index", "name", "parameters"}); error.HasValue ()) return error;
        UInt32 index = 0;
        if (!item.Get ("index", index) || index > values.GetSize () || seen.Contains (index)) return NativeError ("Class indices must be unique; append classes consecutively.");
        seen.Add (index);
        const auto* parameters = item.Get ("parameters");
        if (parameters == nullptr) return NativeError ("Class parameters are required.");
        if (index == values.GetSize ()) {
            classChanged = true;
            values.Push (seed);
            values[index].classID = firstClass + index;
        }
        T classMask = {};
        if (auto error = NativeCodec<T>::Apply (*parameters, values[index], classMask, classChanged); error.HasValue ()) return error;
        GS::UniString name;
        if (item.Contains ("name")) {
            if (!item.Get ("name", name) || name.GetLength () > 255) return NativeError ("Class name must contain at most 255 characters.");
            if (name != GS::UniString (values[index].className)) {
                GS::ucscpy (values[index].className, name.ToUStr ().Get ()); classChanged = true;
            }
        }
    }
    if (!classChanged) return {};
    if (!ReplaceNativePtr (classes, values)) return NativeError ("Unable to allocate curtain wall classes.");
    count = values.GetSize (); MarkNative (maskCount, changed); return {};
}
NativeError ApplyCurtainWallMemo (API_Element& element, API_Element& mask, API_ElementMemo& memo, UInt64& memoMask, bool& changed, const GS::ObjectState& os) {
    if (auto error = CheckNativeKeys (os, {"primaryPattern", "secondaryPattern", "cells", "frameClasses", "panelClasses"}); error.HasValue ()) return error;
    const bool segment = GetElemTypeId (element.header) == API_CurtainWallSegmentID;
    if (segment && (os.Contains ("frameClasses") || os.Contains ("panelClasses"))) return NativeError ("Frame/panel classes belong to the owner CurtainWall.");
    bool classesChanged = false;
    if (!segment) {
    if (auto error = ApplyNativeCWClasses (os, "frameClasses", memo.cWallFrameDefaults, element.curtainWall.nFrameDefaults, mask.curtainWall.nFrameDefaults, element.curtainWall.boundaryFrameData, static_cast<UInt32> (APICWFrameClass_FirstCustomClass), classesChanged); error.HasValue ()) return error;
    if (classesChanged) { memoMask |= APIMemoMask_CWallFrameClasses; changed = true; }
    classesChanged = false;
    if (os.Contains ("panelClasses")) {
        if (memo.cWallPanelDefaults == nullptr || element.curtainWall.nPanelDefaults == 0) return NativeError ("A panel class is needed as a template for additional classes.");
        const auto seed = memo.cWallPanelDefaults[0];
        if (auto error = ApplyNativeCWClasses (os, "panelClasses", memo.cWallPanelDefaults, element.curtainWall.nPanelDefaults, mask.curtainWall.nPanelDefaults, seed, static_cast<UInt32> (APICWPanelClass_FirstCustomClass), classesChanged); error.HasValue ()) return error;
        if (classesChanged) { memoMask |= APIMemoMask_CWallPanelClasses; changed = true; }
    }
    }
    const UInt32 oldColumns = memo.cWSegPrimaryPattern.nPattern, oldRows = memo.cWSegSecondaryPattern.nPattern;
    if (const auto* pattern = os.Get ("primaryPattern")) {
        bool patternChanged = false;
        if (auto error = ApplyNativeCWPattern (*pattern, memo.cWSegPrimaryPattern, patternChanged); error.HasValue ()) return error;
        if (patternChanged) { memoMask |= APIMemoMask_CWSegPrimaryPattern; changed = true; }
    }
    if (const auto* pattern = os.Get ("secondaryPattern")) {
        bool patternChanged = false;
        if (auto error = ApplyNativeCWPattern (*pattern, memo.cWSegSecondaryPattern, patternChanged); error.HasValue ()) return error;
        if (patternChanged) { memoMask |= APIMemoMask_CWSegSecPattern; changed = true; }
    }
    const UInt64 total = static_cast<UInt64> (memo.cWSegPrimaryPattern.nPattern) * memo.cWSegSecondaryPattern.nPattern;
    if (total > 1000000) return NativeError ("Pattern exceeds the one-million-cell limit.");
    const USize count = static_cast<USize> (total);
    const bool resized = oldColumns != memo.cWSegPrimaryPattern.nPattern || oldRows != memo.cWSegSecondaryPattern.nPattern;
    if (resized || os.Contains ("cells")) {
        GS::Array<GS::ObjectState> items;
        if (!os.Get ("cells", items)) return NativeError ("Changing the grid dimensions requires explicit settings for every pattern cell.");
        if (resized && items.GetSize () != count) return NativeError ("Resized grids require exactly one entry for every cell.");
        GS::Array<API_CWSegmentPatternCellData> cells;
        bool cellsChanged = resized;
        if (!resized && NativePtrCount (memo.cWSegPatternCells) < count) return NativeError ("Existing pattern cells are truncated.");
        for (UIndex i = 0; i < count; ++i) cells.Push (resized ? API_CWSegmentPatternCellData {} : memo.cWSegPatternCells[i]);
        GS::HashSet<UInt32> seen;
        for (const auto& item : items) {
            if (auto error = CheckNativeKeys (item, {"index", "parameters"}); error.HasValue ()) return error;
            UInt32 index = 0; const auto* parameters = item.Get ("parameters");
            if (!item.Get ("index", index) || index >= count || seen.Contains (index) || parameters == nullptr) return NativeError ("Cell indices must be unique and within the current pattern.");
            seen.Add (index);
            if (resized && parameters->GetFieldCount () != 6) return NativeError ("New cells require all six API cell fields.");
            API_CWSegmentPatternCellData cellMask = {};
            if (auto error = NativeCodec<API_CWSegmentPatternCellData>::Apply (*parameters, cells[index], cellMask, cellsChanged); error.HasValue ()) return error;
        }
        if (cellsChanged) {
            if (!ReplaceNativePtr (memo.cWSegPatternCells, cells)) return NativeError ("Unable to allocate pattern cells.");
            memoMask |= APIMemoMask_CWSegPanelPattern; changed = true;
            if (segment) { element.cwSegment.patternCellNum = count; ACAPI_ELEMENT_MASK_SET (mask, API_CWSegmentType, patternCellNum); }
        }
    }
    return {};
}
void ReadCurtainWallMemo (const API_Element& element, const API_ElementMemo& memo, GS::ObjectState& settings) {
    GS::ObjectState cw ("primaryPattern", ReadNativeCWPattern (memo.cWSegPrimaryPattern), "secondaryPattern", ReadNativeCWPattern (memo.cWSegSecondaryPattern));
    const auto& cells = cw.AddList<GS::ObjectState> ("cells");
    for (UIndex i = 0; i < NativePtrCount (memo.cWSegPatternCells); ++i) cells (GS::ObjectState ("index", i, "parameters", NativeCodec<API_CWSegmentPatternCellData>::Read (memo.cWSegPatternCells[i])));
    const auto addClasses = [&] (const char* key, const auto* data, UInt32 count) {
        using T = typename std::remove_cv<typename std::remove_pointer<decltype (data)>::type>::type;
        const auto& classes = cw.AddList<GS::ObjectState> (key);
        for (UIndex i = 0; i < count && i < NativePtrCount (data); ++i) classes (GS::ObjectState ("index", i, "name", GS::UniString (data[i].className), "parameters", NativeCodec<T>::Read (data[i])));
    };
    if (GetElemTypeId (element.header) == API_CurtainWallID) {
        addClasses ("frameClasses", memo.cWallFrameDefaults, element.curtainWall.nFrameDefaults);
        addClasses ("panelClasses", memo.cWallPanelDefaults, element.curtainWall.nPanelDefaults);
    }
    settings.Add ("curtainWall", cw);
}
}
#endif
