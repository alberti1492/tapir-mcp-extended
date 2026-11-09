#pragma once
#include "ElementCreationCommands.hpp"

// The fixed-field API and memo geometry share one implementation across create,
// modify and SetDetailsOfElements. All mutations preserve omitted fields.
namespace NativeElements {
bool IsSupported (API_ElemTypeID type);
GS::ObjectState ReadToolSettings (const API_Element&, const API_ElementMemo&);
GS::Optional<GS::ObjectState> AddDetails (const API_Element& element, const Stories& stories, GS::ObjectState& details);
GS::Optional<GS::ObjectState> Apply (API_Element& element, API_Element& mask, API_ElementMemo& memo,
    UInt64& memoMask, bool& changed, const Stories& stories, const GS::ObjectState& settings, bool creating);
}

class ModifyNativeElementsCommandBase : public CommandBase {
public:
    ModifyNativeElementsCommandBase (const GS::String& name, API_ElemTypeID type);
    GS::String GetName () const override;
    GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    GS::ObjectState Execute (const GS::ObjectState&, GS::ProcessControl&) const override;
private:
    GS::String name;
    API_ElemTypeID type;
};
class ModifyNativeStairsCommand : public ModifyNativeElementsCommandBase {
public: ModifyNativeStairsCommand ();
    GS::String GetName () const override;
    GS::Optional<GS::UniString> GetInputParametersSchema () const override;
};
class ModifyNativeRailingsCommand : public ModifyNativeElementsCommandBase {
public: ModifyNativeRailingsCommand ();
    GS::String GetName () const override;
    GS::Optional<GS::UniString> GetInputParametersSchema () const override;
};
class ModifyNativeCurtainWallsCommand : public ModifyNativeElementsCommandBase {
public: ModifyNativeCurtainWallsCommand ();
    GS::String GetName () const override;
    GS::Optional<GS::UniString> GetInputParametersSchema () const override;
};
