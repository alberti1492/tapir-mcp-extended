# Tapir 2.0.0 coverage against our 99.0 fork

Comparison uses the official Tapir 2.0.0 tag at `bb71abf12f37273f47a9ea0f3daeabae0578225d` and custom build `99.0-20261105.1`. Upstream documents 789 commands across Archicad versions. The merged catalog contains all 789 plus 17 fork-only command names. It adds 146 commands to our previous 660. The MCP exposes 806 Tapir commands, 54 official Archicad wrappers and one batch dispatcher, for 861 dispatch keys. Individual commands can require a specific Archicad version.

| Area | Coverage and retained extension |
| --- | --- |
| Curtain walls, railings and stairs | Upstream expands direct editing, especially curtain-wall settings and stair settings. Our detailed native families and memo geometry remain available. Each of the three Modify commands accepts its upstream `…WithDetails` format or `elementsWithSettings`. Use one per call. |
| Profiles, beams and columns | Upstream covers profile creation and more standard settings. Our detailed profile settings, native geometry, assembly segment reads and writes, and assembly segment splitting remain available. |
| GDL | Upstream can create embedded scripted library parts with parameter definitions and update scripts. We retain the custom GDL authoring and definition contracts for existing workflows. |
| Design options | Upstream can read and set a saved view's combination or show the main model. We retain custom view-option commands and read-back checks. |
| Zones and stamps | Upstream adds zone settings and overlap checks. Our typed zone and stamp controls and deferred quantity verification remain available. Call upstream `UpdateZones` individually and read back later. |
| Schedules | `GetSchedules` lists existing schedules. `PublishPublisherSet` can export a schedule already configured in a publisher set. Direct schedule creation, editing and reading of row data are outside this API coverage. |
| Split and layout edits | Upstream adds `SplitElements` for supported walls, beams, lines, slabs, meshes, fills and polylines, plus align, distribute and resize. The supported split types exclude curtain walls, railings and stairs. |
| MCP and Components | The upstream MCP release is still v0.6.8. The fork retains bulk schema lookup, prepared batches, cross-process locks, exact build checks, jobs, paging and image output. The Mac Components prototype is carried forward, with its existing edit, unique, explode and CMD+K limitations. Windows contains the Tapir commands and omits that Mac interface. |

[Tapir 2.0.0 release](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/tag/2.0.0) · [MCP v0.6.8 release](https://github.com/SzamosiMate/tapir-archicad-MCP/releases/tag/v0.6.8)
