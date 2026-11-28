import copy
from concurrent.futures import ThreadPoolExecutor
from threading import Event
from types import SimpleNamespace
from unittest.mock import Mock

import pytest
from jsonschema import Draft7Validator
from pydantic import ValidationError

import tapir_archicad_mcp.tools  # noqa: F401
from tapir_archicad_mcp.extensions.registration import DELETE_ALIASES, commands, native_call, parameter_model
from tapir_archicad_mcp.tools.tool_registry import TOOL_CALLABLE_REGISTRY, TOOL_DISCOVERY_CATALOG, get_tool_input_schema


def key_for(title):
    return next(k for k, entry in TOOL_DISCOVERY_CATALOG.items() if entry['title'] == title and TOOL_CALLABLE_REGISTRY[k].callable.__module__.endswith('extensions.registration'))


def test_native_commands_and_deletion_aliases_are_registered():
    native = [entry for entry in TOOL_CALLABLE_REGISTRY.values() if entry.callable.__module__.endswith('extensions.registration')]
    official = [entry for entry in TOOL_CALLABLE_REGISTRY.values() if '.generated.official.' in entry.callable.__module__]
    assert {TOOL_DISCOVERY_CATALOG[k]['title'] for k,v in TOOL_CALLABLE_REGISTRY.items() if v.callable.__module__.endswith('extensions.registration')} == {c['name'] for c in commands()}
    assert len(official) == 54 - len(DELETE_ALIASES)
    for command in commands():
        key = key_for(command['name'])
        Draft7Validator.check_schema(get_tool_input_schema(key))


def test_native_zone_label_alias_and_existing_parameter_names():
    model = parameter_model('SetZoneLabelingSettings')
    assert model.model_validate({'enabled': True}).root == {'enabled': True}
    assert model.model_validate({'automaticLabeling': False}).root == {'automaticLabeling': False}
    with pytest.raises(ValidationError):
        model.model_validate({'enabled': True, 'automaticLabeling': False})
    with pytest.raises(ValidationError):
        model.model_validate({'enabled': 'yes'})
    for name, array in [('CreateStairs', 'stairsData'), ('CreateCurtainWalls', 'curtainWallsData')]:
        props = parameter_model(name).model_json_schema()['properties'][array]['items']['properties']
        assert 'nativeSettings' in props and 'id' in props


def test_payload_validation_and_serialization_preserve_json_values():
    args = {'libraryParts': [{'name': 'Table.gsm', 'scripts': {'3d': 'BLOCK 1,2,3'}}]}
    model = parameter_model('SetLibraryPartScripts')
    validated = model.model_validate(args)
    assert validated.model_dump(mode='json', by_alias=True, exclude_none=True) == args
    header = SimpleNamespace(core=SimpleNamespace(post_tapir_command=Mock(return_value={'success': True})))
    native_call('SetLibraryPartScripts')(header, validated)
    header.core.post_tapir_command.assert_called_once_with(command='SetLibraryPartScripts', parameters=args)
    with pytest.raises(ValidationError) as error:
        model.model_validate({'secret-unexpected-field': 'PRIVATE-TEXT-DO-NOT-ECHO'})
    # Pydantic itself can retain input internally; the user-facing error message must not include it.
    assert 'PRIVATE-TEXT-DO-NOT-ECHO' not in error.value.errors(include_input=False)[0]['msg']


def test_image_and_pagination_metadata_survives_native_schema_override():
    assert TOOL_CALLABLE_REGISTRY[key_for('GetElementPreviewImage')].image_field == 'previewImage'
    assert TOOL_CALLABLE_REGISTRY[key_for('GetRoomImage')].image_field == 'roomImage'
    profile_key = next(k for k, entry in TOOL_DISCOVERY_CATALOG.items() if entry['title'] == 'GetProfileAttributePreview')
    assert TOOL_CALLABLE_REGISTRY[profile_key].image_list_field == 'previewImages'
    assert TOOL_CALLABLE_REGISTRY[key_for('GetDetailsOfElements')].pagination_field == 'detailsOfElements'


def test_zone_recheck_dispatches_write_once_and_only_reads(monkeypatch):
    monkeypatch.setattr('tapir_archicad_mcp.extensions.zone_verification.time.sleep', lambda _: None)
    parameters = {'zonesWithSettings': [{'elementId': {'guid': 'A1234567-1234-1234-1234-123456789ABC'}, 'settings': {'parameters': {'reducePercent': 10}}}]}
    native_response = {'results': [{'success': False, 'quantitiesVerified': False, 'error': {'code': -2130313215}, 'actualSettings': copy.deepcopy(parameters['zonesWithSettings'][0]['settings']), 'manual': True, 'footprint': {'area': 14, 'perimeter': 20}}]}
    calls = []
    def post(command, parameters):
        calls.append(command)
        if command == 'SetZoneSettings':
            return native_response
        if command == 'GetQuantitiesOfElements':
            return {'quantitiesOfElements': [{'quantities': {'area': 14, 'perimeter': 20, 'calculatedArea': 12.6, 'volume': 39.2}}]}
        if command == 'GetZoneSettings':
            return {'results': [{'success': True, 'settings': {'parameters': {'reducePercent': 10}}}]}
        raise AssertionError(command)
    header = SimpleNamespace(core=SimpleNamespace(post_tapir_command=post))
    result = native_call('SetZoneSettings')(header, parameter_model('SetZoneSettings').model_validate(parameters))
    assert result['results'][0]['quantitiesVerified'] is True
    assert calls == ['SetZoneSettings', 'GetQuantitiesOfElements', 'GetZoneSettings']
    assert native_response['results'][0]['success'] is False


def test_teamwork_project_location_does_not_expose_connection_credentials():
    response = {'isTeamwork': True, 'projectName': 'Project', 'projectLocation': 'teamwork://user:PRIVATE-TOKEN@bim-server/project'}
    header = SimpleNamespace(core=SimpleNamespace(post_tapir_command=Mock(return_value=response)))
    result = native_call('GetProjectInfo')(header)
    assert result['projectLocation'] == 'teamwork://bim-server/project'
    assert 'PRIVATE-TOKEN' not in str(result)
    assert 'PRIVATE-TOKEN' in response['projectLocation']


def test_same_port_dispatch_is_serialized_but_other_ports_can_run():
    from tapir_archicad_mcp.tools.custom.functions import _dispatch_command
    entered, release, second_entered, other_entered = Event(), Event(), Event(), Event()
    def first():
        entered.set()
        assert release.wait(3)
    first_entry = SimpleNamespace(callable=first)
    second_entry = SimpleNamespace(callable=second_entered.set)
    other_entry = SimpleNamespace(callable=other_entered.set)
    with ThreadPoolExecutor(max_workers=3) as pool:
        one = pool.submit(_dispatch_command, 'first', first_entry, {}, 19723)
        assert entered.wait(1)
        two = pool.submit(_dispatch_command, 'second', second_entry, {}, 19723)
        three = pool.submit(_dispatch_command, 'other', other_entry, {}, 19724)
        try:
            assert other_entered.wait(1)
            assert not second_entered.wait(.05)
        finally:
            release.set()
        one.result(); two.result(); three.result()
    assert second_entered.is_set()


def test_filtered_discovery_finds_custom_names_without_full_catalog():
    from tapir_archicad_mcp.tools.custom.functions import archicad_list_commands
    for command in ['SetZoneSettings', 'CreateRailings', 'GetProfileSettings', 'CreateGDLObjects']:
        found = archicad_list_commands(query=command, limit=3)
        assert len(found) <= 3
        assert TOOL_DISCOVERY_CATALOG[found[0].name]['title'] == command
    assert archicad_list_commands(query='zzzznoresultzzzz') == []
    assert len(archicad_list_commands(limit=2)) == 2


def test_curtain_wall_formats_are_both_valid_and_mutually_exclusive():
    model = parameter_model('ModifyCurtainWalls')
    element_id = {'guid': 'A1234567-1234-1234-1234-123456789ABC'}
    native = {'elementsWithSettings': [
        {'elementId': element_id, 'nativeSettings': {
            'elementType': 'CurtainWall', 'parameters': {'height': 3.5}
        }}
    ]}
    upstream = {'curtainWallsWithDetails': [{'elementId': element_id, 'height': 3.5}]}
    for params in [native, upstream]:
        assert model.model_validate(params).root == params
    with pytest.raises(ValidationError):
        model.model_validate({**native, **upstream})
    with pytest.raises(ValidationError):
        model.model_validate({})
