#pragma once
#include "NativeElementCodecs.hpp"
#include "AuthoringVerification.hpp"
#ifdef ServerMainVers_2900
namespace AdvancedGeometry {
using namespace NativeBinding;
template<class T> USize HandleSize (T** data) { return data == nullptr ? 0 : BMGetHandleSize (reinterpret_cast<GSHandle> (data)) / sizeof (T); }
// Independent check of a manual zone's measured (unreduced) footprint. Holes
// are subtracted regardless of winding; arc segments retain their signed area.
inline bool MeasurePolygon (const API_Polygon& poly, API_Coord** coords, Int32** ends, API_PolyArc** arcs, double& area, double& perimeter) {
    area = perimeter = 0;
    if (poly.nSubPolys < 1 || poly.nCoords < 4 || HandleSize (coords) <= static_cast<USize> (poly.nCoords) || HandleSize (ends) <= static_cast<USize> (poly.nSubPolys) || HandleSize (arcs) < static_cast<USize> (poly.nArcs)) return false;
    Int32 first = 1;
    for (Int32 contour = 1; contour <= poly.nSubPolys; ++contour) {
        const Int32 last = (*ends)[contour];
        if (last <= first + 2 || last > poly.nCoords) return false;
        double signedArea = 0;
        const auto origin = (*coords)[first];
        for (Int32 i = first; i < last; ++i) {
            const auto p = (*coords)[i], q = (*coords)[i + 1];
            const double chord = std::hypot (q.x - p.x, q.y - p.y);
            signedArea += ((p.x - origin.x) * (q.y - origin.y) - (q.x - origin.x) * (p.y - origin.y)) / 2;
            double length = chord;
            for (Int32 j = 0; j < poly.nArcs; ++j) if ((*arcs)[j].begIndex == i && (*arcs)[j].endIndex == i + 1) {
                const double angle = (*arcs)[j].arcAngle;
                if (!std::isfinite (angle) || std::abs (angle) < 1e-9) return false;
                const double radius = chord / (2 * std::abs (std::sin (angle / 2)));
                signedArea += radius * radius * (angle - std::sin (angle)) / 2;
                length = radius * std::abs (angle);
            }
            perimeter += length;
        }
        area += (contour == 1 ? 1 : -1) * std::abs (signedArea);
        first = last + 1;
    }
    return std::isfinite (area) && std::isfinite (perimeter) && area > 0;
}
inline bool IsInvertible (const API_Tranmat& matrix) {
    const auto* m = matrix.tmx;
    for (UIndex i = 0; i < 12; ++i) if (!std::isfinite (m[i])) return false;
    const double determinant = m[0]*(m[5]*m[10]-m[6]*m[9])-m[1]*(m[4]*m[10]-m[6]*m[8])+m[2]*(m[4]*m[9]-m[5]*m[8]);
    return std::isfinite (determinant) && std::abs (determinant) > 1e-12;
}
inline GS::ObjectState ReadPolygon (const API_Polygon& poly, API_Coord** coords, Int32** pends, API_PolyArc** arcs) {
    GS::ObjectState result;
    const auto& points = result.AddList<GS::ObjectState> ("coordinates");
    for (UIndex i = 1; i <= static_cast<USize> (poly.nCoords) && i < HandleSize (coords); ++i) points (GS::ObjectState ("x", (*coords)[i].x, "y", (*coords)[i].y));
    const auto& ends = result.AddList<Int32> ("polygonEnds");
    for (UIndex i = 1; i <= static_cast<USize> (poly.nSubPolys) && i < HandleSize (pends); ++i) ends ((*pends)[i]);
    const auto& curves = result.AddList<GS::ObjectState> ("arcs");
    for (UIndex i = 0; i < static_cast<USize> (poly.nArcs) && i < HandleSize (arcs); ++i) curves (GS::ObjectState ("begIndex", (*arcs)[i].begIndex, "endIndex", (*arcs)[i].endIndex, "arcAngle", (*arcs)[i].arcAngle));
    return result;
}
inline NativeError PatchPolygon (const GS::ObjectState& input, API_Polygon& poly, API_Coord** coords, Int32** ends, API_PolyArc**& arcs, bool& changed, bool verifying = false) {
    if (auto error = CheckNativeKeys (input, {"coordinates", "polygonEnds", "arcs", "edges", "vertices"}); error.HasValue ()) return error;
    GS::Array<GS::ObjectState> points;
    if (input.Contains ("coordinates")) {
        if (!input.Get ("coordinates", points) || points.GetSize () < 2 || points.GetSize () != static_cast<USize> (poly.nCoords) || HandleSize (coords) <= points.GetSize ()) return NativeError ("Coordinates must retain the existing polygon vertex count and IDs.");
        for (UIndex i = 0; i < points.GetSize (); ++i) {
            double x = 0, y = 0;
            if (auto error = CheckNativeKeys (points[i], {"x", "y"}); error.HasValue ()) return error;
            if (!points[i].Get ("x", x) || !points[i].Get ("y", y) || !std::isfinite (x) || !std::isfinite (y)) return NativeError ("Polygon coordinates must be finite x/y pairs.");
            const auto& actual = (*coords)[i + 1];
            if (verifying ? (!AuthoringVerification::SameReal (actual.x, x) || !AuthoringVerification::SameReal (actual.y, y)) : (actual.x != x || actual.y != y)) { (*coords)[i + 1] = {x, y}; changed = true; }
        }
    }
    if (input.Contains ("polygonEnds")) {
        GS::Array<double> values;
        if (!GetNativeNumbers (input, "polygonEnds", values) || values.GetSize () != static_cast<USize> (poly.nSubPolys) || HandleSize (ends) <= values.GetSize ()) return NativeError ("Polygon contour count must be preserved.");
        for (UIndex i = 0; i < values.GetSize (); ++i) if (values[i] != (*ends)[i + 1]) return NativeError ("Polygon endings/contour topology must be preserved.");
    }
    if (input.Contains ("arcs")) {
        GS::Array<GS::ObjectState> values;
        if (!input.Get ("arcs", values) || values.GetSize () > static_cast<USize> (poly.nCoords)) return NativeError ("Invalid polygon arc array.");
        GS::HashSet<Int32> seen;
        GS::Array<API_PolyArc> parsed;
        bool same = values.GetSize () == static_cast<USize> (poly.nArcs) && HandleSize (arcs) >= values.GetSize ();
        for (UIndex i = 0; i < values.GetSize (); ++i) {
            API_PolyArc arc = {};
            if (auto error = CheckNativeKeys (values[i], {"begIndex", "endIndex", "arcAngle"}); error.HasValue ()) return error;
            if (!values[i].Get ("begIndex", arc.begIndex) || !values[i].Get ("endIndex", arc.endIndex) || !values[i].Get ("arcAngle", arc.arcAngle) || arc.begIndex < 1 || arc.endIndex != arc.begIndex + 1 || arc.endIndex > poly.nCoords || !std::isfinite (arc.arcAngle) || std::abs (arc.arcAngle) < 1e-9 || std::abs (arc.arcAngle) >= 6.283185307179586 || seen.Contains (arc.begIndex)) return NativeError ("Invalid or duplicate polygon arc.");
            seen.Add (arc.begIndex); parsed.Push (arc);
            same = same && (*arcs)[i].begIndex == arc.begIndex && (*arcs)[i].endIndex == arc.endIndex && (verifying ? AuthoringVerification::SameReal ((*arcs)[i].arcAngle, arc.arcAngle) : (*arcs)[i].arcAngle == arc.arcAngle);
        }
        if (!same) {
            API_PolyArc** replacement = nullptr;
            if (!parsed.IsEmpty ()) {
                replacement = reinterpret_cast<API_PolyArc**> (BMAllocateHandle (sizeof (API_PolyArc) * parsed.GetSize (), ALLOCATE_CLEAR, 0));
                if (replacement == nullptr) return NativeError ("Cannot allocate arcs.");
                for (UIndex i = 0; i < parsed.GetSize (); ++i) (*replacement)[i] = parsed[i];
            }
            if (arcs != nullptr) BMKillHandle (reinterpret_cast<GSHandle*> (&arcs));
            arcs = replacement; poly.nArcs = parsed.GetSize (); changed = true;
        }
    }
    return {};
}
}
#endif
