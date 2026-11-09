#pragma once
#include "APIEnvir.h"
#include "ACAPinc.h"
#include "ObjectState.hpp"
#include "ComponentCore.hpp"
#include "BuildIdentity.hpp"

namespace VC {
constexpr GSType DeveloperID=VC_DEVELOPER_ID;
constexpr GSType LocalID=VC_LOCAL_ID;
constexpr GSType ServiceID='VCEX';
enum class Action { List, Create, Place, Unique, Explode, BeginEdit, CommitEdit, CancelEdit, Select, Refresh };
struct Request { Action action=Action::List;std::string id, name; Point origin{};bool explicitOrigin=false; };
struct Row { std::string definitionId, instanceId, name, detail; bool definition=false; };
void Queue (Request request);
GSErrCode Service (GSHandle, GSPtr, bool);
GSErrCode SelectionChanged (const API_Neig*);
GSErrCode ElementChanged (const API_NotifyElementType*);
GSErrCode ProjectChanged (API_NotifyEventID, Int32);
GS::ObjectState ExecuteJSON (const GS::ObjectState& parameters);
void Refresh ();
void Shutdown ();
void InstallNativeUI ();
void RemoveNativeUI ();
void DisplayLibrary (const std::vector<Row>& rows, const std::string& status, bool show);
void SelectionState (bool componentSelected, bool modelWindow);
void ShowMessage (const std::string& message, bool error);
}
