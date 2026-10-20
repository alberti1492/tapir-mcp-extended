# Native element API matrix

Base: `1a48a26ddd7d526a1e171f6a070f507fa5be47e4`; reviewed DevKit: `29.3000`.

Status: typed bindings generated; runtime behavior must be confirmed in a separate Archicad test project.

Read/write means an explicit JSON binding exists. It does not certify that every value is accepted by Archicad in every geometric context.

| API structure | Read/write fields | Protected/read-only fields |
|---|---|---|
| API_StairType | `totalHeight`, `topOffset`, `linkToSettings`, `relativeTopStory`, `flightWidth`, `stepNum`, `riserHeight`, `treadDepth`, `treadDepthLocked`, `totalHeightLocked`, `walkingLineOffset`, `walkingLinePosition`, `extraTopTread`, `extraBottomTread`, `finishVisible`, `baselinePosition`, `baselineOffset`, `rules`, `tread`, `riser`, `structure`, `stairDisplayType`, `fpdLayout`, `rcpdLayout`, `numberingType`, `inputDirection`, `uniformFinish`, `uniformMonolithAttributes`, `uniformLeftRightSideSupports`, `uniformDrainings`, `structureVisibility`, `structSymbData`, `monolithStructureSymbolData`, `structureVisibilityOnStories`, `walkLineSymbPos`, `stairHeadroomData` | `nFPDMarkers`, `nRCPDMarkers`, `treadNum` |
| API_LinkToSettings | `homeStoryDifference`, `newCreationMode` | — |
| API_StairRulesData | `riserHeightMinValue`, `riserHeightMaxValue`, `treadDepthMinValue`, `treadDepthMaxValue`, `ruleMinValue`, `ruleMaxValue`, `landingLengthMinValue`, `walkingLineOffsetMinValue`, `winderTurnOffsetMinValue`, `riserGoingRatioMinValue`, `riserGoingRatioMaxValue`, `riserPlusGoingMinValue`, `riserPlusGoingMaxValue`, `stairPitchMinValue`, `stairPitchMaxValue`, `riserHeightMinApplied`, `riserHeightMaxApplied`, `treadDepthMinApplied`, `treadDepthMaxApplied`, `ruleMinApplied`, `ruleMaxApplied`, `landingLengthMinApplied`, `walkingLineOffsetMinApplied`, `winderTurnOffsetMinApplied`, `riserGoingRatioMinApplied`, `riserGoingRatioMaxApplied`, `riserPlusGoingMinApplied`, `riserPlusGoingMaxApplied`, `stairPitchMinApplied`, `stairPitchMaxApplied` | — |
| API_StairTreadType | `isCustom`, `visible`, `nosingType`, `nosingValue`, `nosingSlant`, `offset`, `thickness`, `libId`, `zOffset` | `owner`, `sequenceNumber`, `subElemId`, `role` |
| API_StairRiserType | `riserPosition`, `crossSect`, `angle`, `offset`, `thickness`, `libId`, `visible` | `owner`, `sequenceNumber`, `subElemId`, `role` |
| API_StairStructureType | `libId`, `visible`, `structType`, `bottomType`, `horizontalThickness`, `thickness` | `owner`, `sequenceNumber`, `subElemId`, `isLanding`, `role`, `side` |
| API_StairLayoutData | `visibility`, `isAutoOnStoryVisibility`, `gridTypeAbove`, `gridTypeTop`, `gridTypeMiddle`, `gridTypeBottom`, `gridTypeBelow`, `storyVisibility`, `showWalkingLine`, `showNumbering`, `showUpDownText`, `showDescription`, `showStructure`, `breakLineAngle`, `breakLineAngleNumberOfGoings`, `breakLineAngleType`, `breakLineDistance`, `breakLinePositionType`, `upperBreakLineCustomPosition`, `lowerBreakLineCustomPosition`, `upperBreakLineNthRiserPosition`, `lowerBreakLineNthRiserPosition`, `overrideLineType`, `overridePen`, `pen`, `lineType`, `overrideSymbolFill`, `symbolFill`, `symbolFillPen`, `symbolFillBkgPen` | — |
| API_StoryVisibility | `showOnHome`, `showAllAbove`, `showAllBelow`, `showRelAbove`, `showRelBelow` | — |
| API_StairStructureSymbolData | `visibleLineType`, `visibleLinePen`, `hiddenLinePen`, `hiddenLineType`, `visibleFillType`, `visibleFillPen`, `visibleFillBackgroundPen`, `hiddenFillType`, `hiddenFillPen`, `hiddenFillBackgroundPen` | — |
| API_StairMonolithStructureSymbolData | `goingLineType`, `goingLinePen`, `goingNosingLinePen`, `goingNosingLineType`, `connectionLineType`, `connectionLinePen`, `connectionDetailLinePen`, `connectionDetailLineType`, `drainingFillType`, `drainingFillPen`, `drainingFillBackGroundPen`, `contourLineType`, `contourLinePen` | — |
| API_StairStructureComponentSettingsVisibility | `uniformSymbolRepresentationEnabled`, `structureVisibilityOnStories` | — |
| API_StairStructureComponentSettingsVisibilityOnStory | `structureVisibility`, `fillVisibility`, `monolithPartsVisibility` | — |
| API_MonolithPartsVisibilityData | `connectionVisible`, `drainingVisible`, `landingLineVisible`, `structureGoingVisible`, `structureGoingNosingVisible` | — |
| API_StairHeadroomData | `headroomMethod`, `headroomHeight`, `headroomLeftOffset`, `headroomRightOffset` | — |
| API_RailingType | `linkToSettings`, `defNode`, `defSegment`, `visibility`, `isAutoOnStoryVisibility`, `referenceLinePen`, `contourPen` | `nVertices`, `nNodes`, `nSegments`, `bottomOffset` |
| API_RailingNodeType | `visible`, `unifyPatterns`, `isStatic`, `defPost`, `defRailEnd`, `defHandrailEnd`, `defToprailEnd`, `defRailConnection`, `defHandrailConnection`, `defToprailConnection`, `elevation`, `postOffset`, `autoConnectionOffset`, `tiltedPost`, `connectionOffset`, `endingOffset` | `owner`, `visiblePostNum`, `nRailConnections`, `nRailEnds` |
| API_RailingPostType | `verticalPosition` | `owner`, `symbID` |
| API_RailingVerticalPosData | `bottomRailIndex`, `topRailIndex` | — |
| API_RailingRailEndType | `type`, `baseConnection`, `firstExtrusionOffset`, `firstExtrusionLength`, `filletRadius`, `fixtureConnection`, `arcAngleMode`, `arcAngle`, `arcRadius`, `secondExtrusionLength`, `thirdExtrusionLength`, `secondExtrusionMode`, `finishDef` | `owner`, `symbID` |
| API_RailingFinishType | — | `owner`, `symbID` |
| API_RailingRailConnectionType | `baseConnection`, `type`, `railEndOffset`, `railEndFillet`, `firstExtrusionLength`, `secondExtrusionLength`, `horizontalFillet`, `gooseneckFillet`, `gooseneckOffset`, `verticalBottomFillet`, `directFillet` | `owner`, `symbID` |
| API_RailingSegmentType | `visible`, `relativeSkewingAngle`, `refLineLocation`, `height`, `yOffset`, `zOffset`, `slantAngle`, `skewAngle`, `defPattern`, `defDefaultHandrail`, `defHandrails`, `defToprail`, `defDefaultRail`, `defRails` | `owner` |
| API_RailingPatternType | `distribution`, `defPanel`, `defBalusterSet`, `defInnerPost` | `owner`, `nPanels`, `nBalusterSets`, `nInnerPosts` |
| API_RailingDistributionData | `type`, `alignment`, `length`, `patternAmount` | — |
| API_RailingPanelType | `visible`, `frame` | `owner`, `symbID` |
| API_RailingFrameData | `yOffset`, `zTopOffset`, `zBottomOffset`, `xBeginOffset`, `xEndOffset`, `verticalPosition` | `placeIndex` |
| API_RailingBalusterSetType | `frame`, `distribution`, `defBaluster` | `owner`, `nBalusters` |
| API_RailingBalusterType | `horizontalPosition` | `owner`, `symbID` |
| API_RailingHorizontalPosData | `position`, `isStretchable` | — |
| API_RailingInnerPostType | `doublePostOffset`, `verticalPosition`, `horizontalPosition`, `postNum` | `owner`, `symbID` |
| API_RailingHandrailType | `visible`, `doubleHandrail`, `horizontalOffset`, `height` | `owner`, `symbID` |
| API_RailingToprailType | `visible` | `owner`, `symbID` |
| API_RailingRailType | `visible`, `relative`, `horizontalOffset`, `height` | `owner`, `symbID` |
| API_CurtainWallType | `zoneRel`, `pen`, `nominalWidth`, `flipped`, `offset`, `distanceInside`, `distanceOutside`, `boundaryFramePosition`, `linkToSettings`, `visibility`, `isAutoOnStoryVisibility`, `displayOption`, `cutProjectionMode`, `uncutProjectionMode`, `overheadProjectionMode`, `viewDepthLimitation`, `overheadLineType`, `overheadLinePen`, `uncutLinePen`, `uncutLineType`, `frameCutLineType`, `frameCutLinePen`, `panelCutLinePen`, `panelCutLineType`, `useFrameTypesAttributes`, `usePanelTypesAttributes`, `cutFillPen`, `cutFillBackgroundPen`, `segmentData`, `cornerFrameData`, `boundaryFrameData`, `junctionData`, `accessoryData`, `angle`, `height` | `storyRelLevel`, `placementMethod`, `planeOffset`, `nSegments`, `nFrames`, `nFrameDefaults`, `nPanels`, `nPanelDefaults`, `nJunctions`, `nAccessories` |
| API_CWSegmentType | `pen`, `category`, `gridAngle`, `negArc`, `segmentType`, `gridOrigin` | `owner`, `contourNum`, `patternCellNum`, `begC`, `endC`, `arcOrigin`, `extrusion` |
| API_CWFrameType | `pen`, `material`, `useOwnMaterial`, `buildingMaterial`, `cutLineType`, `cutLinePen`, `d`, `w`, `a1`, `a2`, `b1`, `b2`, `angle`, `objectType`, `connPriority`, `classID`, `deleteFlag`, `libInd`, `orientation` | `owner`, `symbolID`, `hasSymbol`, `defaultSubElem`, `segmentID`, `joinedCWFramesBegCNum`, `joinedCWFramesEndCNum`, `assocCWPanelsNum`, `auxPanelDirsNum`, `contourID`, `begC`, `endC` |
| API_CWJunctionType | `pen`, `category`, `flipped`, `clampFramesNum`, `clampFrameOrientsNum`, `clampPanelsNum`, `libInd` | `owner`, `symbolID`, `hasSymbol` |
| API_CWAccessoryType | `pen`, `category`, `flipped`, `libInd` | `owner`, `symbolID`, `hasSymbol`, `refFrame` |
| API_CWPanelType | `pen`, `outerSurfaceMaterial`, `innerSurfaceMaterial`, `cutSurfaceMaterial`, `buildingMaterial`, `cutLineType`, `cutLinePen`, `deleteFlag`, `objectType`, `thickness`, `hidden`, `libInd`, `classID` | `defaultSubElem`, `segmentID`, `owner`, `symbolID`, `hasSymbol`, `edgesNum`, `gridPolyIDsNum` |
| API_StairPolylineEdgeData | `type`, `geometryType`, `isTop`, `isBottom`, `isFront`, `isBack`, `segmentType`, `isLocked` | `subElemId`, `customId` |
| API_StairPolylineVertexData | `type`, `geometryType`, `isTop`, `isBottom`, `isFront`, `isBack`, `turnType`, `winderStepNumBackward`, `winderStepNumForward`, `symmetricalLandingOffset`, `minLandingStartEdgeOffset`, `minLandingEndEdgeOffset`, `currLandingStartEdgeOffset`, `currLandingEndEdgeOffset`, `innerWidthOffsetType`, `numOfWindersType`, `dividedLandingNumOfWindersType`, `dividedLandingFixedNumOfSteps`, `winderType` | `subElemId`, `customId` |
| API_SideStairStructData | `width`, `heightAboveTread`, `heightMeasure` | — |
| API_MonolithStairStructData | `thinning`, `materialsChained`, `sideFill`, `buildingMaterial`, `monolithThickness`, `bottomOversize`, `topMaterial`, `leftMaterial`, `rightMaterial`, `bottomMaterial`, `cutLineType`, `cutLinePen`, `pen`, `lineType`, `cutFillPen`, `cutFillBackgroundPen`, `surfaceMaterial`, `uniformDrainings`, `draining` | — |
| API_StairStructureDrainingData | `enabled`, `width`, `offset`, `horizontalDepth`, `verticalDepth`, `material`, `surfaceType` | — |
| API_Coord | `x`, `y` | — |
| API_Coord3D | `x`, `y`, `z` | — |
| API_CWSegmentPatternData | `logic`, `gridOriginType`, `nDivisions`, `infillPanelID`, `endWithID` | `nPattern`, `nFlexibleIDs` |
| API_CWSegmentPatternCellData | `crossingFrameType`, `leftPanelID`, `rightPanelID`, `leftFrameID`, `bottomFrameID`, `crossingFrameID` | — |
| API_AssemblySegmentData | `modelElemStructureType`, `buildingMaterial`, `circleBased`, `profileAttr`, `profileType`, `isHomogeneous`, `nominalWidth`, `nominalHeight`, `isWidthAndHeightLinked`, `endWidth`, `endHeight`, `isEndWidthAndHeightLinked` | `relativeHomeStoryLevel` |
| API_ColumnSegmentType | `assemblySegmentData`, `extrusionSurfaceMaterial`, `endsMaterial`, `materialsChained`, `venBuildingMaterial`, `venType`, `venThick` | `owner` |
| API_BeamSegmentType | `assemblySegmentData`, `leftMaterial`, `topMaterial`, `rightMaterial`, `bottomMaterial`, `endsMaterial`, `extrusionMaterial`, `materialsChained` | `owner` |
| API_AssemblySegmentCutData | `cutType`, `customAngle` | — |
| API_AssemblySegmentSchemeData | `lengthType`, `fixedLength`, `lengthProportion` | — |
| API_StairBoundaryEdgeData | `type`, `geometryType`, `isTop`, `isBottom`, `isFront`, `isBack`, `visible` | `subElemId`, `customId` |
| API_StairBoundaryVertexData | `type`, `geometryType`, `isTop`, `isBottom`, `isFront`, `isBack`, `zValue` | `subElemId`, `customId` |
| API_Tranmat | `tmx` | — |
| API_ExtrudedShellData | `slantAngle`, `shapePlaneTilt`, `begPlaneTilt`, `endPlaneTilt`, `begC`, `extrusionVector`, `shapeDirection` | — |
| API_RevolvedShellData | `slantAngle`, `revolutionAngle`, `distortionAngle`, `segmentedSurfaces`, `segmentType`, `segmentsByArc`, `segmentsByCircle`, `axisBase`, `distortionVector`, `begAngle` | — |
| API_RuledShellData | `plane1`, `plane2`, `morphingRule` | — |
| API_ZoneType | `pen`, `catInd`, `useStampPens`, `refLineFlag`, `show_found_poly`, `roomBaseLev`, `roomHeight`, `roomTopOffset`, `roomFlThick`, `roomLSize`, `reducePercent`, `material`, `stampAngle`, `fixedAngle`, `oneMat`, `floorFillPen`, `floorFillInd`, `floorFillBGPen`, `floorContLPen`, `floorContLType`, `useContourLine`, `useLocalOrigo`, `use3DHatching`, `useFloorFill`, `linkToSettings`, `relativeTopStory`, `pos`, `refPos`, `locOrigo`, `fillAngle` | — |

## Geometry and relationships

- Stair baseline: points, arcs, edge segment settings, vertex turning/landing settings.
- Railing reference: points, arcs, per-vertex heights; tool defaults/favorites supply components.
- Curtain wall: reference points/arcs at creation; reference-point edits preserve the vertex count; changing existing topology is explicitly rejected pending live verification.
- Curtain-wall patterns, all cell fields, and frame/panel class updates or appends are handled as typed variable-length memo data. Grid resizing requires a complete cell specification.
- Host-associative railing creation is not exposed by a public write API found in the reviewed AC29 headers. No association is fabricated.
- Existing stair baseline/walking/custom/center lines and left/right boundaries are available through GetElementGeometry/SetElementGeometry, preserving point counts and IDs. Boundary edge/vertex settings include writable zValue fields.
- Curtain-wall segment contours are readable/editable in local 2D coordinates. Segment frame context is returned separately. Raw grid-mesh topology and insertion/removal of vertices remain unimplemented.
- Column/beam segment data, cuts and length schemes are exposed by GetAssemblySegmentSettings/SetAssemblySegmentSettings; existing segment topology is preserved.
- Profile Manager: GetProfileSettings/SetProfileSettings expose stretch zones, anchors, dimension tools, parameter names and new edge-offset definitions; scalar modifier solving and deletion remain unimplemented.
- SplitAssemblySegments splits homogeneous, non-profiled Column/Beam segments with consistent cuts and length schemes; preserves existing child IDs and verifies read-back.
- Roof contour/pivot polygons and existing Shell profiles/contours, coordinate planes and extruded/revolved/ruled parameters are exposed via GetElementGeometry/SetElementGeometry; point counts and topology IDs remain fixed.
- GDL authoring: create embedded scripted objects, read definitions and update script sections; scalar defaults and scripts are read back, but GDL execution is not certified without a model test.
- Saved-view Design Option combinations can be read/set and activated through OpenNavigatorView; FilterElements supports IsVisibleByDesignOption on AC29+.
- Zone fixed parameters, names/numbers and existing manual polygons can be read/patched; automatic Zone labeling is a separate favorite-based global setting. Full stamp-specific coverage remains unverified.
- Native schedule criteria/column authoring is not implemented; existing views can be opened and prepared Publisher sets executed.
- Element identity, ownership, counters, padding and generated topology are never writable; class IDs and library-part indices are editable settings.
- Attribute indices are project-local; GUIDs identifying library parts are distinct from element GUIDs.
- Fixed API arrays use objects with zero-based numeric keys to allow partial edits without overwriting other entries.
- Stair roles: 0=run, 1=landing; structure sides: 0=left, 1=right, 2=underside.
- Enum values use exact DevKit names, not unchecked numeric casts. Distances are metres; angles are radians.
