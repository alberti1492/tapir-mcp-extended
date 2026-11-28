#include "TapirHost.hpp"
#include "NotificationCommands.hpp"
#include <memory>

class ComponentCommand final : public API_AddOnCommand {
public:
 GS::String GetNamespace() const override { return "ViewportComponents"; }
 GS::String GetName() const override { return "Execute"; }
 API_AddOnCommandExecutionPolicy GetExecutionPolicy() const override { return API_AddOnCommandExecutionPolicy::ScheduleForExecutionOnMainThread; }
 bool IsProcessWindowVisible() const override { return false; }
 GS::Optional<GS::UniString> GetSchemaDefinitions() const override { return {}; }
 GS::Optional<GS::UniString> GetInputParametersSchema() const override {
  return R"({"type":"object","properties":{"action":{"enum":["list","create","place","unique","explode","beginEdit","commitEdit","cancelEdit","select"]},"id":{"type":"string"},"name":{"type":"string"},"origin":{"type":"object","properties":{"x":{"type":"number"},"y":{"type":"number"},"z":{"type":"number"}},"required":["x","y","z"],"additionalProperties":false}},"required":["action"],"additionalProperties":false})";
 }
 GS::Optional<GS::UniString> GetResponseSchema() const override { return {}; }
 void OnResponseValidationFailed(const GS::ObjectState&) const override {}
 GS::ObjectState Execute(const GS::ObjectState& p,GS::ProcessControl&) const override { return VC::ExecuteJSON(p); }
};
static GSErrCode Menu (const API_MenuParams* p) {
 static const VC::Action commands[]={VC::Action::Create,VC::Action::List,VC::Action::Unique,VC::Action::Explode,VC::Action::BeginEdit,VC::Action::CommitEdit,VC::Action::CancelEdit};
 const auto i=p->menuItemRef.itemIndex;
 if(i>=1&&i<=7) VC::Queue({commands[i-1],{}, {}});
 return NoError;
}
namespace VC_Host {
GSErrCode RegisterInterface() {
 auto e=ACAPI_MenuItem_RegisterMenu(32740,0,MenuCode_UserDef,MenuFlag_Default);
 e|=ACAPI_AddOnAddOnCommunication_RegisterSupportedService(VC::ServiceID,1);
 return e;
}
GSErrCode Initialize() {
 GSErrCode e=ACAPI_MenuItem_InstallMenuHandler(32740,Menu);
 e|=ACAPI_AddOnIntegration_InstallModulCommandHandler(VC::ServiceID,1,VC::Service);
 e|=ACAPI_AddOnAddOnCommunication_InstallAddOnCommandHandler(GS::NewOwned<ComponentCommand>());
 e|=ACAPI_Notification_CatchSelectionChange(VC::SelectionChanged);
 // Tapir's handler forwards to VC and remains installed when MCP clients subscribe.
 e|=ACAPI_Element_CatchNewElement(nullptr,AddElementNotificationClientCommand::ElementEventHandlerProc);
 e|=ACAPI_Element_InstallElementObserver(AddElementNotificationClientCommand::ElementEventHandlerProc);
 e|=ACAPI_ProjectOperation_CatchProjectEvent(APINotify_New|APINotify_Open|APINotify_Close|APINotify_AllInputFinished,VC::ProjectChanged);
 VC::InstallNativeUI();return e;
}
void FreeData() { VC::Shutdown();VC::RemoveNativeUI(); }
}
