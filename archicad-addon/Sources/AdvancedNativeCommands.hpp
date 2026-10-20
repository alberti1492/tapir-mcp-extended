#pragma once
#include "NativeElementCommands.hpp"
class AdvancedNativeCommandBase : public CommandBase {
public:
    AdvancedNativeCommandBase () : CommandBase (CommonSchema::Used) {}
    GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    GS::ObjectState Execute (const GS::ObjectState&, GS::ProcessControl&) const override;
};
class GetNativeToolDefaultsCommand : public AdvancedNativeCommandBase {
public:
 GS::String GetName () const override;
 GS::Optional<GS::UniString> GetInputParametersSchema () const override;
};
class SetNativeToolDefaultsCommand : public AdvancedNativeCommandBase {
public:
 GS::String GetName () const override;
 GS::Optional<GS::UniString> GetInputParametersSchema () const override;
};
class GetElementGeometryCommand : public AdvancedNativeCommandBase {
public:
 GS::String GetName () const override;
 GS::Optional<GS::UniString> GetInputParametersSchema () const override;
};
class SetElementGeometryCommand : public AdvancedNativeCommandBase {
public:
 GS::String GetName () const override;
 GS::Optional<GS::UniString> GetInputParametersSchema () const override;
};
class GetAssemblySegmentSettingsCommand : public AdvancedNativeCommandBase {
public:
 GS::String GetName () const override;
 GS::Optional<GS::UniString> GetInputParametersSchema () const override;
};
class SetAssemblySegmentSettingsCommand : public AdvancedNativeCommandBase {
public:
 GS::String GetName () const override;
 GS::Optional<GS::UniString> GetInputParametersSchema () const override;
};
class SplitAssemblySegmentsCommand : public AdvancedNativeCommandBase {
public:
 GS::String GetName () const override;
 GS::Optional<GS::UniString> GetInputParametersSchema () const override;
 GS::ObjectState Execute (const GS::ObjectState&, GS::ProcessControl&) const override;
};
