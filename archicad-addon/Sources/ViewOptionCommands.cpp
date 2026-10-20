#include "AuthoringCommands.hpp"
#ifdef ServerMainVers_2900
#include "ACAPI/DesignOptionManager.hpp"
#include "ACAPI/View.hpp"
#endif
GS::String GetViewDesignOptionsCommand::GetName () const { return "GetViewDesignOptions"; }
GS::Optional<GS::UniString> GetViewDesignOptionsCommand::GetInputParametersSchema () const { return R"({"type":"object","properties":{"navigatorItemIds":{"type":"array","minItems":1,"items":{"type":"object","properties":{"navigatorItemId":{"$ref":"#/NavigatorItemId"}},"required":["navigatorItemId"],"additionalProperties":false}}},"required":["navigatorItemIds"],"additionalProperties":false})"; }
GS::String SetViewDesignOptionsCommand::GetName () const { return "SetViewDesignOptions"; }
GS::Optional<GS::UniString> SetViewDesignOptionsCommand::GetInputParametersSchema () const { return R"({"type":"object","properties":{"viewsWithOptions":{"type":"array","minItems":1,"items":{"type":"object","properties":{"navigatorItemId":{"$ref":"#/NavigatorItemId"},"mode":{"type":"string","enum":["MainModelOnly","Standard"]},"combinationId":{"$ref":"#/DesignOptionCombinationId"}},"required":["navigatorItemId","mode"],"additionalProperties":false,"allOf":[{"if":{"properties":{"mode":{"const":"Standard"}}},"then":{"required":["combinationId"]}}]}}},"required":["viewsWithOptions"],"additionalProperties":false})"; }
GS::String OpenNavigatorViewCommand::GetName () const { return "OpenNavigatorView"; }
GS::Optional<GS::UniString> OpenNavigatorViewCommand::GetInputParametersSchema () const { return R"({"type":"object","properties":{"navigatorItemId":{"$ref":"#/NavigatorItemId"}},"required":["navigatorItemId"],"additionalProperties":false})"; }
GS::ObjectState ViewOptionCommandBase::Execute (const GS::ObjectState& input, GS::ProcessControl&) const {
#ifndef ServerMainVers_2900
 return CreateErrorResponse (APIERR_NOTSUPPORTED, "Requires Archicad 29 or later.");
#else
 using namespace ACAPI::DesignOptions;
 GS::ObjectState response; const auto& results = response.AddList<GS::ObjectState> ("results");
 if (GetName () == "OpenNavigatorView") {
  const auto id = GetGuidFromNavigatorItemIdArrayItem (input);
  const auto text = APIGuidToString (id).ToCStr ();
  const auto error = id == APINULLGuid ? APIERR_BADID : ACAPI_View_GoToView (text.Get ());
  auto result = error == NoError ? CreateSuccessfulExecutionResult () : CreateFailedExecutionResult (error, "Cannot open the saved navigator view.");
  result.Add ("navigatorItemId", CreateGuidObjectState (id)); results (result); return response;
 }
 auto manager = CreateDesignOptionManager ();
 if (manager.IsErr ()) return CreateErrorResponse (manager.UnwrapErr ().kind, "Cannot get Design Option manager.");
 const bool writing = GetName () == "SetViewDesignOptions"; GS::Array<GS::ObjectState> items;
 input.Get (writing ? "viewsWithOptions" : "navigatorItemIds", items);
 for (const auto& item : items) {
  auto view = ACAPI::ModelViews::FindViewByGuid (GetGuidFromNavigatorItemIdArrayItem (item));
  if (view.IsErr ()) { results (CreateFailedExecutionResult (view.UnwrapErr ().kind, "Invalid view.")); continue; }
  auto settings = manager->GetDesignOptionCombinationSettingsOf (*view);
  if (settings.IsErr ()) { results (CreateFailedExecutionResult (settings.UnwrapErr ().kind, "Cannot read saved view combination.")); continue; }
  GS::UniString requested; item.Get ("mode", requested); API_Guid combinationGuid = GetGuidFromArrayItem ("combinationId", item);
  if (writing) {
   GSErrCode error = NoError;
   if (requested == "MainModelOnly" && item.Contains ("combinationId")) error = APIERR_BADPARS;
   else if (requested == "MainModelOnly") error = ACAPI_CallUndoableCommand ("Set view to main model", [&] () -> GSErrCode { const auto change = settings->SetMainModelOnly (); return change.IsErr () ? change.UnwrapErr ().kind : NoError; });
   else if (requested == "Standard") {
    auto combinations = manager->GetDesignOptionCombinations ();
    if (combinations.IsErr ()) error = combinations.UnwrapErr ().kind;
    else {
     bool found = false;
     for (const auto& combination : *combinations) if (GSGuid2APIGuid (combination.GetGuid ()) == combinationGuid) {
      found = true; error = ACAPI_CallUndoableCommand ("Set view Design Option combination", [&] () -> GSErrCode { const auto change = settings->SetStandardCombination (combination); return change.IsErr () ? change.UnwrapErr ().kind : NoError; }); break;
     }
     if (!found) error = APIERR_BADID;
    }
   } else error = APIERR_BADPARS;
   if (error != NoError) { results (CreateFailedExecutionResult (error, "Cannot set saved view combination.")); continue; }
  }
  // Fetch fresh settings; changing a saved view does not activate that view.
  auto observed = manager->GetDesignOptionCombinationSettingsOf (*view);
  if (observed.IsErr ()) { results (CreateFailedExecutionResult (observed.UnwrapErr ().kind, "Cannot read back view settings.")); continue; }
  const auto status = observed->GetStatus ();
  if (status.IsErr ()) { results (CreateFailedExecutionResult (status.UnwrapErr ().kind, "Cannot read view status.")); continue; }
  GS::UniString mode = "Missing"; API_Guid actual = APINULLGuid;
  using Settings = DesignOptionCombinationViewSettings;
  if (std::holds_alternative<Settings::MainModelOnly> (*status)) mode = "MainModelOnly";
  if (const auto* value = std::get_if<Settings::Standard> (&*status)) { mode = "Standard"; actual = GSGuid2APIGuid (value->combination.GetGuid ()); }
  if (const auto* value = std::get_if<Settings::Custom> (&*status)) { mode = "Custom"; actual = GSGuid2APIGuid (value->combination.GetGuid ()); }
  const bool verified = !writing || (mode == requested && (mode == "MainModelOnly" || actual == combinationGuid));
  auto result = verified ? CreateSuccessfulExecutionResult () : CreateFailedExecutionResult (APIERR_GENERAL, "Saved view differs after update; inspect before retrying.");
  result.Add ("navigatorItemId", CreateGuidObjectState (view->GetGuid ())); result.Add ("mode", mode);
  if (actual != APINULLGuid) result.Add ("combinationId", CreateGuidObjectState (actual));
  if (writing) result.Add ("verified", verified); results (result);
 }
 return response;
#endif
}
