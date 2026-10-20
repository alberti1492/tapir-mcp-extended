"""Schema contract checks for the 1.8.0 memo/default interfaces (no Archicad)."""
import json
from pathlib import Path
import unittest
from jsonschema import Draft7Validator
ROOT = Path(__file__).resolve().parents[2]
COMMON = json.loads((ROOT/'archicad-addon/Sources/RFIX/Images/CommonSchemaDefinitions.json').read_text())

class AdvancedSchemas(unittest.TestCase):
    def check_value(self, name, value, accepted=True):
        schema={'$ref':'#/'+name, **COMMON}
        self.assertEqual(Draft7Validator(schema).is_valid(value), accepted, (name,value))

    def test_definitions_compile(self):
        for key in ('NativeMemoPolyline','NativeAdvancedGeometry','NativeAssemblySettings','NativeToolSettings'):
            Draft7Validator.check_schema(COMMON[key])

    def test_defaults_are_tool_settings_not_placed_geometry(self):
        self.check_value('NativeToolSettings',{'elementType':'Stair','parameters':{'flightWidth':1.4}})
        self.check_value('NativeToolSettings',{'elementType':'CurtainWall','curtainWall':{'primaryPattern':{'sizes':[1.2]}}})
        self.check_value('NativeToolSettings',{'elementType':'Stair','geometry':{'zCoordinate':2}},False)
        self.check_value('NativeToolSettings',{'elementType':'Tread','parameters':{'thickness':0.04}},False)

    def test_common_reference_is_not_an_exclusive_union(self):
        self.check_value('NativeAdvancedGeometry',{'reference':{'coordinates':[{'x':0,'y':0},{'x':3,'y':0}]}})
        self.check_value('NativeAdvancedGeometry',{'reference':{'vertexHeights':[0,0.5]}})

    def test_contour_polygon_contract(self):
        self.check_value('NativeAdvancedGeometry',{'contours':[{'index':0,'polygon':{'coordinates':[{'x':0,'y':0},{'x':4,'y':0},{'x':4,'y':3},{'x':0,'y':0}],'polygonEnds':[4]}}]})
        self.check_value('NativeAdvancedGeometry',{'contours':[{'index':-1,'polygon':{}}]},False)
        self.check_value('NativeMemoPolyline',{'vertexIDs':[1,2]},False)
        self.check_value('NativeAdvancedGeometry',{'rawBytes':'not allowed'},False)

    def test_boundary_data_protects_identity(self):
        self.check_value('NativeAPI_StairBoundaryVertexData',{'zValue':2.5})
        self.check_value('NativeAPI_StairBoundaryVertexData',{'subElemId':42},False)
        self.check_value('NativeAPI_StairBoundaryEdgeData',{'customId':42},False)

    def test_assembly_segment_settings(self):
        self.check_value('NativeAssemblySettings',{'columnSegments':[{'index':0,'parameters':{'assemblySegmentData':{'profileAttr':7,'nominalWidth':0.4,'isHomogeneous':False,'endWidth':0.3,'endHeight':0.3},'venThick':0.02}}]})
        self.check_value('NativeAssemblySettings',{'beamSegments':[{'index':0,'parameters':{'leftMaterial':{'overridden':True,'value':5}}}],'cuts':[{'index':0,'parameters':{'cutType':'APIAssemblySegmentCut_Custom','customAngle':0.2}}],'schemes':[{'index':0,'parameters':{'lengthType':'APIAssemblySegment_Fixed','fixedLength':2}}]})
        self.check_value('NativeAPI_BeamSegmentType',{'owner':'00000000-0000-0000-0000-000000000000'},False)
        self.check_value('NativeAPI_AssemblySegmentData',{'relativeHomeStoryLevel':2},False)

    def test_segment_pattern_route(self):
        self.check_value('NativeCurtainWallFamilySettings',{'elementType':'CurtainWallSegment','curtainWall':{'primaryPattern':{'sizes':[1.5]},'cells':[{'index':0,'parameters':{'leftPanelID':1}}]}})

    def test_profile_settings_contract(self):
        self.check_value('NativeProfileSettings', {'stretch': {'horizontal': {'enabled': True, 'minimum': -0.2, 'maximum': 0.2}, 'vertical': {'enabled': False}}})
        self.check_value('NativeProfileSettings', {'stretch': {'horizontal': {'enabled': True, 'minimum': 0}}}, False)
        self.check_value('NativeProfileSettings', {'anchors': [{'id': '12345678-1234-1234-1234-123456789001', 'type': 3, 'position': {'x': 0, 'y': 1}}]})
        self.check_value('NativeProfileSettings', {'anchors': [{'id': '12345678-1234-1234-1234-123456789001', 'type': 12}]}, False)
        self.check_value('NativeProfileSettings', {'rawImage': 'forbidden'}, False)
        self.check_value('NativeProfileSettings', {'dimensionTools': [{'id': 'a', 'beginAnchorId': 'b', 'endAnchorId': 'c', 'parameterId': 'd', 'direction': 'horizontal'}]})
        self.check_value('NativeProfileSettings', {'newEdgeOffsetParameters': [{'id': 'a', 'setupId': 'b', 'dimensionToolId': 'c', 'name': 'Width', 'edges': []}]}, False)

    def test_roof_shell_geometry_contract(self):
        self.check_value('NativeAdvancedGeometry', {'roofContour': {'coordinates': [{'x': 0, 'y': 0}, {'x': 2, 'y': 0}]}, 'roofPivot': {'arcs': []}})
        self.check_value('NativeAdvancedGeometry', {'shellShapes': [{'index': 1, 'polygon': {'arcs': []}}], 'ruledShell': {'plane2': {'tmx': {'3': 2}}}, 'shellBasePlane': {'tmx': {'11': 4}}, 'shellIsFlipped': True})
        self.check_value('NativeAdvancedGeometry', {'shellShapes': [{'index': 2, 'polygon': {}}]}, False)
        self.check_value('NativeAdvancedGeometry', {'shellContours': [{'index': 0, 'height': 0, 'plane': {'tmx': {'0': 1}}}]})
        self.check_value('NativeAdvancedGeometry', {'shellContours': [{'index': 0, 'id': 3}]}, False)
        self.check_value('NativeAPI_Tranmat', {'tmx': {'12': 1}}, False)
        self.check_value('NativeAPI_ExtrudedShellData', {'extrusionVector': {'x': 0, 'y': 4, 'z': 0}})
        self.check_value('NativeAPI_RevolvedShellData', {'shellShape': {'nCoords': 2}}, False)

    def test_gdl_object_definition(self):
        fixture=json.loads((ROOT/'archicad-addon/Examples/manual_tests/parametric_table.json').read_text())
        self.check_value('NativeGDLObject', fixture['objects'][0])
        self.check_value('NativeGDLParameter', {'name':'leg_count','type':'Integer','value':4})
        self.check_value('NativeGDLParameter', {'name':'leg_count','type':'Integer','value':4.5}, False)
        self.check_value('NativeGDLParameter', {'name':'label','type':'String','value':4}, False)
        self.check_value('NativeGDLScripts', {'script3D':'BLOCK A, B, zzyzx\n','parameters':'VALUES "leg_count" 2, 4, 6, 8\n'})
        self.check_value('NativeGDLScripts', {'arbitraryBinary':'forbidden'}, False)

    def test_zone_settings(self):
        self.check_value('NativeZoneSettings', {'name':'Büro','number':'101','parameters':{'roomHeight':2.9,'roomBaseLev':0.1,'pos':{'x':2,'y':3},'fixedAngle':True}})
        self.check_value('NativeZoneSettings', {'parameters':{'stampGuid':'forbidden'}}, False)
        self.check_value('NativeZoneSettings', {'parameters':{'libInd':42}}, False)
        self.check_value('NativeZoneSettings', {'polygon':{'arcs':[]}})

if __name__=='__main__': unittest.main(verbosity=2)
