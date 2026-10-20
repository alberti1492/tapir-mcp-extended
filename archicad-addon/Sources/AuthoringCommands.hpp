#pragma once
#include "AdvancedNativeCommands.hpp"
class ViewOptionCommandBase : public AdvancedNativeCommandBase { public: GS::ObjectState Execute (const GS::ObjectState&, GS::ProcessControl&) const override; };
class GetViewDesignOptionsCommand : public ViewOptionCommandBase { public: GS::String GetName () const override; GS::Optional<GS::UniString> GetInputParametersSchema () const override; };
class SetViewDesignOptionsCommand : public ViewOptionCommandBase { public: GS::String GetName () const override; GS::Optional<GS::UniString> GetInputParametersSchema () const override; };
class OpenNavigatorViewCommand : public ViewOptionCommandBase { public: GS::String GetName () const override; GS::Optional<GS::UniString> GetInputParametersSchema () const override; };
class GDLAuthoringCommandBase : public AdvancedNativeCommandBase { public: GS::ObjectState Execute (const GS::ObjectState&, GS::ProcessControl&) const override; };
class CreateGDLObjectsCommand : public GDLAuthoringCommandBase { public: GS::String GetName () const override; GS::Optional<GS::UniString> GetInputParametersSchema () const override; };
class GetLibraryPartDefinitionCommand : public GDLAuthoringCommandBase { public: GS::String GetName () const override; GS::Optional<GS::UniString> GetInputParametersSchema () const override; };
class UpdateGDLScriptsCommand : public GDLAuthoringCommandBase { public: GS::String GetName () const override; GS::Optional<GS::UniString> GetInputParametersSchema () const override; };
class ZoneAuthoringCommandBase : public AdvancedNativeCommandBase { public: GS::ObjectState Execute (const GS::ObjectState&, GS::ProcessControl&) const override; };
class GetZoneSettingsCommand : public ZoneAuthoringCommandBase { public: GS::String GetName () const override; GS::Optional<GS::UniString> GetInputParametersSchema () const override; };
class SetZoneSettingsCommand : public ZoneAuthoringCommandBase { public: GS::String GetName () const override; GS::Optional<GS::UniString> GetInputParametersSchema () const override; };
class GetZoneLabelingSettingsCommand : public ZoneAuthoringCommandBase { public: GS::String GetName () const override; GS::Optional<GS::UniString> GetInputParametersSchema () const override; };
class SetZoneLabelingSettingsCommand : public ZoneAuthoringCommandBase { public: GS::String GetName () const override; GS::Optional<GS::UniString> GetInputParametersSchema () const override; };
