#pragma once
#include "AdvancedNativeCommands.hpp"
class ProfileControlCommandBase : public AdvancedNativeCommandBase {
public:
 GS::ObjectState Execute (const GS::ObjectState&, GS::ProcessControl&) const override;
};
class GetProfileSettingsCommand : public ProfileControlCommandBase {
public:
 GS::String GetName () const override;
 GS::Optional<GS::UniString> GetInputParametersSchema () const override;
};
class SetProfileSettingsCommand : public ProfileControlCommandBase {
public:
 GS::String GetName () const override;
 GS::Optional<GS::UniString> GetInputParametersSchema () const override;
};
