#pragma once
#include "MigrationHelper.hpp"

// Existing Tapir UpdateZones bridge. Keep reserved bytes deterministic:
// Archicad must not interpret stack garbage as extra update switches.
struct API_RoomUpdateParams {
    bool keepStampPos = true;
    bool undoTopTrim = false;
    bool undoBotTrim = false;
    bool filler_1[5] = {};
};
enum API_InternalID {
    APIInternal_UpdateRoomsID = 'UPDR',
    APIInternal_PostCommandIdID = 'ESPC'
};
extern "C" GSErrCode ACAPI_Internal (API_InternalID code, void* par1 = nullptr, void* par2 = nullptr, void* par3 = nullptr);

namespace ZoneRecalculation {
inline bool AffectsQuantities (const GS::ObjectState& patch) {
    if (patch.Contains ("polygon")) return true;
    const auto* parameters = patch.Get ("parameters");
    if (parameters == nullptr) return false;
    for (const char* key : {"roomHeight", "roomBaseLev", "roomFlThick", "roomTopOffset", "relativeTopStory", "reducePercent", "refPos", "refLineFlag", "show_found_poly"})
        if (parameters->Contains (key)) return true;
    return false;
}

// UpdateRooms uses the current selection to decide what to update. A selected
// manual zone did NOT recalculate in the AC29 regression; empty selection did.
// Preserve individual/partial selection and the marquee, including failure paths.
class SelectionGuard {
    API_SelectionInfo original = {};
    GS::Array<API_Neig> neigs;
    bool cleared = false;
public:
    ~SelectionGuard () {
        if (cleared) Restore ();
        if (original.marquee.coords != nullptr) BMKillHandle (reinterpret_cast<GSHandle*> (&original.marquee.coords));
    }
    GSErrCode Clear () {
        const auto error = ACAPI_Selection_Get (&original, &neigs, false, false);
        if (error == APIERR_NOSEL) return NoError;
        if (error != NoError) return error;
        if (original.typeID == API_SelEmpty) return NoError;
        cleared = true;
        auto result = ACAPI_Selection_DeselectAll ();
        if (result == NoError && original.marquee.coords != nullptr) {
            API_SelectionInfo empty = {}; empty.typeID = API_SelEmpty;
            result = ACAPI_Selection_SetMarquee (&empty);
        }
        return result;
    }
    GSErrCode Restore () {
        if (!cleared) return NoError;
        GSErrCode result = NoError;
        if (original.marquee.coords != nullptr) result = ACAPI_Selection_SetMarquee (&original);
        if (result == NoError && !neigs.IsEmpty ()) result = ACAPI_Selection_Select (neigs, true);
        if (result == NoError) cleared = false;
        return result;
    }
};
inline GSErrCode Update () {
    API_RoomUpdateParams parameters = {};
    return ACAPI_Internal (APIInternal_UpdateRoomsID, &parameters);
}
}
