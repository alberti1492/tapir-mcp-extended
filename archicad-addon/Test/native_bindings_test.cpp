#include "NativeElementCodecs.hpp"
#include "AdvancedNativeGeometry.hpp"
#include "AssemblySegmentGeometry.hpp"
#include "GDLAuthoring.hpp"
#include "ZoneRecalculation.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace NativeBinding;
static unsigned checks = 0;
static void Check (bool ok, const char* name) {
    ++checks;
    if (!ok) { std::cerr << "FAILED: " << name << '\n'; std::exit (1); }
}
int main () {
    Check (ZoneRecalculation::AffectsQuantities (GS::ObjectState ("polygon", GS::ObjectState ())), "manual geometry requires native room recalculation");
    Check (ZoneRecalculation::AffectsQuantities (GS::ObjectState ("parameters", GS::ObjectState ("reducePercent", 10))), "area reduction requires native room recalculation");
    Check (ZoneRecalculation::AffectsQuantities (GS::ObjectState ("parameters", GS::ObjectState ("refPos", GS::ObjectState ("x", 1, "y", 2)))), "automatic reference point requires native room recalculation");
    Check (!ZoneRecalculation::AffectsQuantities (GS::ObjectState ("name", "Office", "parameters", GS::ObjectState ("stampAngle", 0.2))), "stamp-only batch avoids global recalculation");
    API_RoomUpdateParams updateParameters;
    Check (updateParameters.keepStampPos && !updateParameters.undoTopTrim && !updateParameters.undoBotTrim, "native room update preserves stamps and trims");
    Check (!updateParameters.filler_1[0] && !updateParameters.filler_1[1] && !updateParameters.filler_1[2] && !updateParameters.filler_1[3] && !updateParameters.filler_1[4], "native room update reserved flags initialized");
    Check (AuthoringVerification::SameReal (46.00000000000001, 46.0), "write-back coordinate rounding accepted");
    Check (!AuthoringVerification::SameReal (46.0001, 46.0), "material coordinate discrepancy rejected");
    Check (!AuthoringVerification::SameReal (1e9 + 0.01, 1e9), "survey coordinates cannot hide centimetre errors");
    Check (!AuthoringVerification::SameReal (std::numeric_limits<double>::quiet_NaN (), 0), "non-finite read-back rejected");
    Check (AuthoringVerification::SameParameterName ("ZZYZX", "zzyzx"), "GDL height lookup ignores case");
    Check (AuthoringVerification::SameParameterName ("leg_count", "LEG_COUNT"), "custom GDL lookup ignores case");
    Check (!AuthoringVerification::SameParameterName ("A", "AA"), "GDL parameter prefix is not a match");
    {
        API_Polygon polygon = {}; polygon.nCoords = 10; polygon.nSubPolys = 2;
        auto coords = reinterpret_cast<API_Coord**> (BMAllocateHandle (11 * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
        auto ends = reinterpret_cast<Int32**> (BMAllocateHandle (3 * sizeof (Int32), ALLOCATE_CLEAR, 0));
        const API_Coord points[] = {{0,0},{40,6},{45,6},{45,9},{40,9},{40,6},{41,7},{41,8},{42,8},{42,7},{41,7}};
        for (int i = 0; i < 11; ++i) (*coords)[i] = points[i];
        (*ends)[1] = 5; (*ends)[2] = 10;
        API_PolyArc** arcs = nullptr; double area = 0, perimeter = 0;
        Check (AdvancedGeometry::MeasurePolygon (polygon, coords, ends, arcs, area, perimeter) && AuthoringVerification::SameReal (area, 14) && AuthoringVerification::SameReal (perimeter, 20), "manual zone measured area and hole perimeter");
        (*coords)[2].x = (*coords)[3].x = 46;
        Check (AdvancedGeometry::MeasurePolygon (polygon, coords, ends, arcs, area, perimeter) && AuthoringVerification::SameReal (area, 17) && AuthoringVerification::SameReal (perimeter, 22), "manual zone enlargement invalidates previous area expectation");
        for (int i = 1; i <= 10; ++i) { (*coords)[i].x += 1e8; (*coords)[i].y += 1e8; }
        Check (AdvancedGeometry::MeasurePolygon (polygon, coords, ends, arcs, area, perimeter) && AuthoringVerification::SameReal (area, 17), "footprint calculation stable at survey coordinates");
        arcs = reinterpret_cast<API_PolyArc**> (BMAllocateHandle (sizeof (API_PolyArc), ALLOCATE_CLEAR, 0));
        polygon.nArcs = 1; (*arcs)[0].begIndex = 1; (*arcs)[0].endIndex = 2; (*arcs)[0].arcAngle = std::acos (-1.0);
        Check (AdvancedGeometry::MeasurePolygon (polygon, coords, ends, arcs, area, perimeter) && AuthoringVerification::SameReal (area, 17 + 4.5 * std::acos (-1.0)) && AuthoringVerification::SameReal (perimeter, 16 + 3 * std::acos (-1.0)), "curved manual zone includes circular segment area and arc length");
        BMKillHandle (reinterpret_cast<GSHandle*> (&arcs));
        BMKillHandle (reinterpret_cast<GSHandle*> (&coords)); BMKillHandle (reinterpret_cast<GSHandle*> (&ends));
    }
    API_StairType stair = {}, mask = {};
    stair.flightWidth = 1.2; stair.totalHeight = 3.0;
    stair.tread[0].thickness = 0.03; stair.tread[1].thickness = 0.04;
    stair.head.guid = APIGuidFromString ("fce2f312-25bd-4ec6-8229-1b855559de04");
    const auto originalGuid = stair.head.guid;
    bool changed = false;
    Check (!NativeCodec<API_StairType>::Apply (GS::ObjectState ("flightWidth", 1.5), stair, mask, changed).HasValue (), "scalar patch accepted");
    Check (changed && stair.flightWidth == 1.5 && stair.totalHeight == 3.0 && stair.head.guid == originalGuid, "omitted values and identity preserved");
    Check (ACAPI_ELEMENT_MASK_CHECK (mask, API_StairType, flightWidth) && !ACAPI_ELEMENT_MASK_CHECK (mask, API_StairType, totalHeight), "only supplied scalar masked");
    GS::ObjectState run ("0", GS::ObjectState ("thickness", 0.08));
    Check (!NativeCodec<API_StairType>::Apply (GS::ObjectState ("tread", run), stair, mask, changed).HasValue (), "indexed component patch accepted");
    Check (stair.tread[0].thickness == 0.08 && stair.tread[1].thickness == 0.04, "other array entries preserved");
    Check (NativeCodec<API_StairType>::Apply (GS::ObjectState ("owner", "bad"), stair, mask, changed).HasValue (), "unknown root field rejected");
    Check (NativeCodec<API_StairType>::Apply (GS::ObjectState ("treadNum", 10), stair, mask, changed).HasValue (), "derived counter rejected");
    Check (NativeCodec<API_StairType>::Apply (GS::ObjectState ("tread", GS::ObjectState ("2", GS::ObjectState ("thickness", 0.1))), stair, mask, changed).HasValue (), "fixed array out of range rejected");
    Check (NativeCodec<API_StairType>::Apply (GS::ObjectState ("stepNum", -1), stair, mask, changed).HasValue (), "negative unsigned value rejected");
    Check (NativeCodec<API_StairType>::Apply (GS::ObjectState ("relativeTopStory", 32768), stair, mask, changed).HasValue (), "narrow integer overflow rejected");
    Check (NativeCodec<API_StairType>::Apply (GS::ObjectState ("totalHeight", std::numeric_limits<double>::infinity ()), stair, mask, changed).HasValue (), "nonfinite number rejected");
    Check (NativeCodec<API_StairType>::Apply (GS::ObjectState ("walkingLinePosition", "APILP_Invented"), stair, mask, changed).HasValue (), "unknown enum rejected");
    Check (!NativeCodec<API_StairType>::Apply (GS::ObjectState ("walkingLinePosition", "APILP_Center"), stair, mask, changed).HasValue (), "valid enum accepted");
    GS::ObjectState read = NativeCodec<API_StairType>::Read (stair);
    Check (!read.Contains ("head") && !read.Contains ("treadNum") && read.Contains ("tread"), "readable settings exclude identity and derived data");
    API_StairType roundtrip = stair, roundMask = {}; bool roundChanged = false;
    const auto roundError = NativeCodec<API_StairType>::Apply (read, roundtrip, roundMask, roundChanged);
    if (roundError.HasValue ()) std::cerr << roundError.Get ().ToCStr ().Get () << "\n";
    Check (!roundError.HasValue (), "settings read-write roundtrip accepted");
    Check (roundtrip.totalHeight == stair.totalHeight && roundtrip.flightWidth == stair.flightWidth && roundtrip.tread[0].thickness == stair.tread[0].thickness, "roundtrip retains critical values");
    API_RailingType railing = {}, railMask = {}; railing.defSegment.height = 1.0; railing.defNode.postOffset = 0.1;
    Check (!NativeCodec<API_RailingType>::Apply (GS::ObjectState ("defSegment", GS::ObjectState ("height", 1.1)), railing, railMask, changed).HasValue (), "nested railing patch accepted");
    Check (railing.defSegment.height == 1.1 && railing.defNode.postOffset == 0.1, "railing node preserved");
    API_StairStructureType structure = {}, structureMask = {}; structure.structType = APIST_Side;
    Check (NativeCodec<API_StairStructureType>::Apply (GS::ObjectState ("monolith", GS::ObjectState ("monolithThickness", 0.2)), structure, structureMask, changed).HasValue (), "inactive union branch rejected");
    API_CWPanelType panel = {}, panelMask = {};
    Check (!NativeCodec<API_CWPanelType>::Apply (GS::ObjectState ("outerSurfaceMaterial", GS::ObjectState ("overridden", true, "value", 25)), panel, panelMask, changed).HasValue (), "material override enabled");
    Check (panel.outerSurfaceMaterial.hasValue && GetAttributeIndex (panel.outerSurfaceMaterial.value) == 25, "material override value retained");
    Check (NativeCodec<API_CWPanelType>::Apply (GS::ObjectState ("outerSurfaceMaterial", GS::ObjectState ("overridden", false, "value", 25)), panel, panelMask, changed).HasValue (), "contradictory override rejected");
    API_StairType atomic = {}, atomicMask = {}; atomic.flightWidth = 1.2; bool atomicChanged = false;
    const auto badPatch = GS::ObjectState ("flightWidth", 1.8, "stepNum", -5);
    Check (NativeCodec<API_StairType>::Apply (badPatch, atomic, atomicMask, atomicChanged).HasValue (), "invalid multi-field patch rejected");
    Check (atomic.flightWidth == 1.2 && !atomicChanged && !ACAPI_ELEMENT_MASK_CHECK (atomicMask, API_StairType, flightWidth), "failed patch does not partially mutate values or masks");
    Check (NativeCodec<API_StairType>::Apply (GS::ObjectState ("stepNum", 2.5), atomic, atomicMask, atomicChanged).HasValue (), "fractional integer rejected");
    Check (NativeCodec<API_StairType>::Apply (GS::ObjectState ("finishVisible", 1), atomic, atomicMask, atomicChanged).HasValue (), "numeric boolean rejected");
    Check (NativeCodec<API_StairType>::Apply (GS::ObjectState ("flightWidth", "1.2"), atomic, atomicMask, atomicChanged).HasValue (), "numeric string rejected");
    API_CWPanelType optionalPanel = {}, optionalMask = {}; optionalPanel.outerSurfaceMaterial = ACAPI_CreateAttributeIndex (20);
    Check (!NativeCodec<API_CWPanelType>::Apply (GS::ObjectState ("outerSurfaceMaterial", GS::ObjectState ("value", 21)), optionalPanel, optionalMask, changed).HasValue (), "partial active material override accepted");
    Check (ACAPI_ELEMENT_MASK_CHECK (optionalMask, API_CWPanelType, outerSurfaceMaterial), "material override atomic mask set");
    API_RailingType visibleRail = {}, visibleMask = {};
    Check (!NativeCodec<API_RailingType>::Apply (GS::ObjectState ("visibility", GS::ObjectState ("showRelAbove", 2)), visibleRail, visibleMask, changed).HasValue (), "partial story visibility accepted");
    Check (ACAPI_ELEMENT_MASK_CHECK (visibleMask, API_RailingType, visibility), "story visibility aggregate mask set");
    GS::Array<Int32> integerHeights; integerHeights.Push (0); integerHeights.Push (1);
    GS::Array<double> numericHeights;
    const GS::ObjectState numericList ("values", integerHeights);
    Check (GetNativeNumbers (numericList, "values", numericHeights) && numericHeights.GetSize () == 2 && numericHeights[1] == 1.0, "integer JSON arrays convert to numeric heights");
    GS::Array<bool> booleanList; booleanList.Push (true);
    GS::Array<GS::UniString> stringList; stringList.Push ("1");
    GS::Array<GS::ObjectState> objectList; objectList.Push (GS::ObjectState ("x", 1));
    Check (!GetNativeNumbers (GS::ObjectState ("values", booleanList), "values", numericHeights), "boolean height list rejected");
    Check (!GetNativeNumbers (GS::ObjectState ("values", stringList), "values", numericHeights), "string height list rejected");
    Check (!GetNativeNumbers (GS::ObjectState ("values", objectList), "values", numericHeights), "object height list rejected");
    {
        API_Polygon polygon = {}; polygon.nCoords = 2; polygon.nSubPolys = 1;
        auto coords = reinterpret_cast<API_Coord**> (BMAllocateHandle (3 * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
        auto ends = reinterpret_cast<Int32**> (BMAllocateHandle (2 * sizeof (Int32), ALLOCATE_CLEAR, 0));
        API_PolyArc** arcs = nullptr;
        (*coords)[1] = {0, 0}; (*coords)[2] = {3, 0}; (*ends)[1] = 2;
        bool dirty = false;
        auto snapshot = AdvancedGeometry::ReadPolygon (polygon, coords, ends, arcs);
        Check (!AdvancedGeometry::PatchPolygon (snapshot, polygon, coords, ends, arcs, dirty).HasValue () && !dirty, "memo polygon unchanged roundtrip is a no-op");
        GS::Array<GS::ObjectState> points; points.Push (GS::ObjectState ("x", 0, "y", 0)); points.Push (GS::ObjectState ("x", 4, "y", 0));
        Check (!AdvancedGeometry::PatchPolygon (GS::ObjectState ("coordinates", points), polygon, coords, ends, arcs, dirty).HasValue () && dirty && (*coords)[2].x == 4, "memo polygon coordinate patch applies");
        points.Push (GS::ObjectState ("x", 5, "y", 0));
        Check (AdvancedGeometry::PatchPolygon (GS::ObjectState ("coordinates", points), polygon, coords, ends, arcs, dirty).HasValue (), "memo topology replacement rejected");
        Check (AdvancedGeometry::PatchPolygon (GS::ObjectState ("vertexIDs", 1), polygon, coords, ends, arcs, dirty).HasValue (), "memo identity fields rejected");
        GS::Array<GS::ObjectState> curves; curves.Push (GS::ObjectState ("begIndex", 1, "endIndex", 2, "arcAngle", 0.5));
        Check (!AdvancedGeometry::PatchPolygon (GS::ObjectState ("arcs", curves), polygon, coords, ends, arcs, dirty).HasValue () && polygon.nArcs == 1, "memo arc insertion accepted");
        curves[0] = GS::ObjectState ("begIndex", 1, "endIndex", 2, "arcAngle", 0.0);
        Check (AdvancedGeometry::PatchPolygon (GS::ObjectState ("arcs", curves), polygon, coords, ends, arcs, dirty).HasValue () && (*arcs)[0].arcAngle == 0.5, "invalid arc rejected without overwriting previous arcs");
        GS::Array<Int32> badEnds; badEnds.Push (1);
        Check (AdvancedGeometry::PatchPolygon (GS::ObjectState ("polygonEnds", badEnds), polygon, coords, ends, arcs, dirty).HasValue (), "contour endings must preserve topology");
        BMKillHandle (reinterpret_cast<GSHandle*> (&coords)); BMKillHandle (reinterpret_cast<GSHandle*> (&ends)); BMKillHandle (reinterpret_cast<GSHandle*> (&arcs));
    }
    {
        API_Tranmat matrix = {}; matrix.tmx[0] = matrix.tmx[5] = matrix.tmx[10] = 1;
        Check (AdvancedGeometry::IsInvertible (matrix), "identity transform accepted");
        matrix.tmx[3] = 15; matrix.tmx[7] = -4;
        Check (AdvancedGeometry::IsInvertible (matrix), "translated transform accepted");
        matrix.tmx[0] = 0;
        Check (!AdvancedGeometry::IsInvertible (matrix), "singular shell transform rejected");
        matrix.tmx[0] = std::numeric_limits<double>::infinity ();
        Check (!AdvancedGeometry::IsInvertible (matrix), "nonfinite shell transform rejected");
        API_RevolvedShellData shell = {}, shellMask = {}; shell.revolutionAngle = 1;
        bool dirty = false;
        Check (NativeCodec<API_RevolvedShellData>::Apply (GS::ObjectState ("shellShape", 3), shell, shellMask, dirty).HasValue (), "shell topology counters protected");
        Check (!NativeCodec<API_RevolvedShellData>::Apply (GS::ObjectState ("revolutionAngle", 2), shell, shellMask, dirty).HasValue () && shell.revolutionAngle == 2, "shell revolution angle applied");
    }
    {
        using namespace AssemblyGeometry;
        API_AssemblySegmentSchemeData source = {}, left = {}, right = {};
        source.lengthType = APIAssemblySegment_Fixed; source.fixedLength = 8;
        Check (!SplitScheme (source, 0.25, left, right).HasValue () && left.fixedLength == 2 && right.fixedLength == 6, "fixed split conserves assigned length");
        source.lengthType = APIAssemblySegment_Proportional; source.lengthProportion = 0.8;
        Check (!SplitScheme (source, 0.25, left, right).HasValue () && std::abs (left.lengthProportion + right.lengthProportion - 0.8) < 1e-12, "proportional split conserves proportion");
        Check (SplitScheme (source, 0, left, right).HasValue (), "zero split fraction rejected");
        Check (SplitScheme (source, 1, left, right).HasValue (), "unit split fraction rejected");
        Check (SplitScheme (source, std::numeric_limits<double>::quiet_NaN (), left, right).HasValue (), "nonfinite split fraction rejected");
        source.lengthProportion = -1;
        Check (SplitScheme (source, 0.5, left, right).HasValue (), "negative source scheme rejected");
        auto segments = Allocate<API_ColumnSegmentType> (2);
        auto cuts = Allocate<API_AssemblySegmentCutData> (3);
        auto schemes = Allocate<API_AssemblySegmentSchemeData> (2);
        for (UIndex i = 0; i < 2; ++i) {
            segments[i].head.guid = GSGuid2APIGuid (GS::Guid (i == 0 ? "12345678-1234-1234-1234-123456789001" : "12345678-1234-1234-1234-123456789002"));
            segments[i].assemblySegmentData.isHomogeneous = true;
            segments[i].assemblySegmentData.modelElemStructureType = API_BasicStructure;
            segments[i].assemblySegmentData.nominalWidth = 0.3 + i;
            schemes[i].lengthType = APIAssemblySegment_Fixed; schemes[i].fixedLength = 8 + i;
        }
        cuts[0].customAngle = 0.1; cuts[1].customAngle = 0.2; cuts[2].customAngle = 0.3;
        API_ColumnSegmentType* target = nullptr; API_AssemblySegmentCutData* newCuts = nullptr; API_AssemblySegmentSchemeData* newSchemes = nullptr;
        Check (!Split (segments, 2, cuts, schemes, 0, 0.25, target, newCuts, newSchemes).HasValue (), "production column split applies");
        Check (Capacity (target) == 3 && Capacity (newCuts) == 4 && Capacity (newSchemes) == 3, "all split memo arrays resized consistently");
        Check (target[0].head.guid == segments[0].head.guid && target[1].head.guid == APINULLGuid && target[2].head.guid == segments[1].head.guid, "split preserves old IDs and requests new child ID");
        Check (target[0].assemblySegmentData.nominalWidth == 0.3 && target[1].assemblySegmentData.nominalWidth == 0.3 && target[2].assemblySegmentData.nominalWidth == 1.3, "split preserves both copied and untouched sections");
        Check (newCuts[0].customAngle == 0.1 && newCuts[1].cutType == APIAssemblySegmentCut_Horizontal && newCuts[2].customAngle == 0.2 && newCuts[3].customAngle == 0.3, "split inserts one cut and preserves existing cuts");
        Check (newSchemes[0].fixedLength == 2 && newSchemes[1].fixedLength == 6 && newSchemes[2].fixedLength == 9, "split updates target scheme and preserves next scheme");
        BMKillPtr (reinterpret_cast<GSPtr*> (&target)); BMKillPtr (reinterpret_cast<GSPtr*> (&newCuts)); BMKillPtr (reinterpret_cast<GSPtr*> (&newSchemes));
        segments[0].assemblySegmentData.isHomogeneous = false;
        Check (Split (segments, 2, cuts, schemes, 0, 0.5, target, newCuts, newSchemes).HasValue () && target == nullptr, "tapered split rejected before allocation");
        segments[0].assemblySegmentData.isHomogeneous = true; segments[0].assemblySegmentData.modelElemStructureType = API_ProfileStructure;
        Check (Split (segments, 2, cuts, schemes, 0, 0.5, target, newCuts, newSchemes).HasValue (), "custom profile split rejected before remapping");
        Check (Split (segments, 2, cuts, schemes, 2, 0.5, target, newCuts, newSchemes).HasValue (), "missing segment index rejected");
        BMKillPtr (reinterpret_cast<GSPtr*> (&segments)); BMKillPtr (reinterpret_cast<GSPtr*> (&cuts)); BMKillPtr (reinterpret_cast<GSPtr*> (&schemes));
    }
    {
        API_AddParType p = {};
        Check (!GDLAuthoring::Parameter (GS::ObjectState ("name", "leg_count", "type", "Integer", "value", 4), p).HasValue () && p.typeID == APIParT_Integer && p.value.real == 4, "GDL integer definition preserves type and value");
        Check (GDLAuthoring::Parameter (GS::ObjectState ("name", "leg_count", "type", "Integer", "value", 4.5), p).HasValue (), "GDL fractional integer rejected");
        Check (GDLAuthoring::Parameter (GS::ObjectState ("name", "A", "type", "Length", "value", 1), p).HasValue (), "GDL predefined A cannot be duplicated");
        Check (GDLAuthoring::Parameter (GS::ObjectState ("name", "2bad", "type", "Length", "value", 1), p).HasValue (), "GDL invalid parameter identifier rejected");
        Check (GDLAuthoring::Parameter (GS::ObjectState ("name", "size", "type", "Length", "value", std::numeric_limits<double>::infinity ()), p).HasValue (), "GDL nonfinite default rejected");
        Check (GDLAuthoring::Parameter (GS::ObjectState ("name", "enabled", "type", "Boolean", "value", 1), p).HasValue (), "GDL boolean rejects numeric surrogate");
        Check (!GDLAuthoring::Parameter (GS::ObjectState ("name", "enabled", "type", "Boolean", "value", true), p).HasValue () && p.value.real == 1, "GDL boolean default supported");
        Check (!GDLAuthoring::Parameter (GS::ObjectState ("name", "caption", "type", "String", "value", "Tisch"), p).HasValue () && GS::UniString (p.value.uStr) == "Tisch", "GDL Unicode string storage supported");
        API_ZoneType zone = {}, mask = {}; zone.roomHeight = 2.7; bool changed = false;
        Check (!NativeCodec<API_ZoneType>::Apply (GS::ObjectState ("roomHeight", 3.1, "pos", GS::ObjectState ("x", 2, "y", 4)), zone, mask, changed).HasValue () && zone.roomHeight == 3.1 && zone.pos.y == 4, "Zone height and stamp position are typed writable values");
        Check (NativeCodec<API_ZoneType>::Apply (GS::ObjectState ("stampGuid", "forbidden"), zone, mask, changed).HasValue (), "Zone generated stamp identity protected");
        Check (NativeCodec<API_ZoneType>::Apply (GS::ObjectState ("poly", GS::ObjectState ("nCoords", 5)), zone, mask, changed).HasValue (), "Zone topology counters protected");
    }
    #include "native_roundtrip_cases.inc"
    std::cout << checks << " native binding checks passed.\n";
}
