"""Contract tests for native element schemas, independent of a running Archicad."""
import json
import unittest
from pathlib import Path

from jsonschema import Draft7Validator

ROOT = Path(__file__).resolve().parents[2]
COMMON = json.loads((ROOT / 'archicad-addon/Sources/RFIX/Images/CommonSchemaDefinitions.json').read_text())


def validator(name):
    schema = dict(COMMON)
    schema['$ref'] = '#/' + name
    return Draft7Validator(schema)


def settings(kind, parameters=None, **extra):
    return dict(elementType=kind, parameters=parameters or {}, **extra)


class NativeSchemaContracts(unittest.TestCase):
    def valid(self, name, value):
        errors = list(validator(name).iter_errors(value))
        self.assertEqual([], [e.message for e in errors])

    def invalid(self, name, value):
        self.assertFalse(validator(name).is_valid(value))

    def test_every_native_reference_resolves(self):
        def walk(node):
            if isinstance(node, dict):
                if '$ref' in node:
                    ref = node['$ref']
                    self.assertTrue(ref.startswith('#/'))
                    self.assertIn(ref[2:], COMMON)
                for value in node.values():
                    walk(value)
            elif isinstance(node, list):
                for value in node:
                    walk(value)
        for name, schema in COMMON.items():
            if name.startswith('Native'):
                Draft7Validator.check_schema(schema)
                walk(schema)

    def test_all_bound_element_kinds_have_unambiguous_settings(self):
        manifest = json.loads((ROOT / 'development/native-element-bindings.json').read_text())
        for kind in manifest['roots']:
            with self.subTest(kind=kind):
                self.valid('NativeElementSettings', settings(kind))
                if kind not in ('CurtainWall', 'CurtainWallSegment', 'CurtainWallFrame', 'CurtainWallPanel'):
                    self.valid('TypeSpecificDetails', {'nativeSettings': settings(kind), 'nativeMetadata': {}})

    def test_stair_components_and_rules(self):
        self.valid('NativeElementSettings', settings('Stair', {
            'flightWidth': 1.5, 'stepNum': 18,
            'rules': {'riserHeightMinApplied': True, 'riserHeightMinValue': 0.15},
            'tread': {'0': {'thickness': 0.04}},
            'structure': {'0': {'2': {'structType': 'APIST_Monolith', 'monolith': {'monolithThickness': 0.2}}}}
        }))

    def test_railing_nested_components(self):
        self.valid('NativeElementSettings', settings('Railing', {
            'defSegment': {'height': 1.1, 'defHandrails': {'visible': True, 'height': 0.9},
                'defPattern': {'distribution': {'type': 'APIDT_PatternLength', 'length': 1.2}}}
        }))

    def test_curtain_wall_partial_class_and_grid(self):
        self.valid('NativeElementSettings', settings('CurtainWall', {'height': 6.0}, curtainWall={
            'primaryPattern': {'sizes': [1.2], 'parameters': {'logic': 'APICWSePL_FixedSizes'}},
            'frameClasses': [{'index': 0, 'name': 'Frame A', 'parameters': {'w': 0.06, 'd': 0.1}}],
            'cells': [{'index': 0, 'parameters': {'leftPanelID': 0}}]
        }))

    def test_geometry(self):
        for kind in ('Stair', 'Railing', 'CurtainWall'):
            self.valid('NativeElementSettings', settings(kind, geometry={
                'coordinates': [{'x': 0, 'y': 0}, {'x': 2, 'y': 1}],
                'arcs': [{'begIndex': 1, 'endIndex': 2, 'arcAngle': 0.4}], 'zCoordinate': 3.2
            }))
        self.valid('NativeElementSettings', settings('Railing', geometry={
            'coordinates': [{'x': 0, 'y': 0}, {'x': 3, 'y': 0}], 'vertexHeights': [0, 1]
        }))

    def test_rejects_readonly_identity_and_unknown(self):
        for params in ({'owner': '00000000-0000-0000-0000-000000000000'}, {'treadNum': 10}, {'head': {}}, {'invented': 1}):
            self.invalid('NativeElementSettings', settings('Stair', params))

    def test_rejects_invalid_values(self):
        for params in ({'stepNum': -1}, {'stepNum': 2.5}, {'relativeTopStory': 40000}, {'finishVisible': 1}, {'flightWidth': '1.2'}, {'walkingLinePosition': 'Invented'}):
            self.invalid('NativeElementSettings', settings('Stair', params))

    def test_rejects_wrong_component_array_index(self):
        self.invalid('NativeElementSettings', settings('Stair', {'tread': {'2': {'thickness': 0.03}}}))

    def test_set_details_wrapper_is_unambiguous(self):
        self.valid('TypeSpecificSettings', {'nativeSettings': settings('Stair', {'flightWidth': 1.4})})
        self.invalid('NativeElementSettableDetails', {'nativeSettings': settings('Stair'), 'height': 3})

    def test_legacy_curtain_wall_output_remains_valid(self):
        self.valid('TypeSpecificDetails', {'height': 3.0, 'angle': 1.57, 'flipped': False})
        self.valid('TypeSpecificDetails', {'height': 3.0, 'angle': 1.57, 'flipped': False,
            'nativeSettings': settings('CurtainWall'), 'nativeMetadata': {}})

    def test_modify_family_rejects_wrong_element_kind(self):
        self.invalid('NativeStairFamilySettings', settings('Railing'))
        self.invalid('NativeCurtainWallFamilySettings', settings('Stair'))
        self.invalid('NativeRailingFamilySettings', settings('CurtainWallPanel'))
        self.valid('NativeStairFamilySettings', settings('Tread', {'thickness': 0.04}))
        self.valid('NativeRailingFamilySettings', settings('RailingHandrail', {'height': 0.9}))

    def test_type_discriminator_required(self):
        self.invalid('NativeElementSettings', {'parameters': {'height': 3}})


if __name__ == '__main__':
    unittest.main(verbosity=2)
