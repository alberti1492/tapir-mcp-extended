from types import SimpleNamespace
from unittest.mock import Mock

import pytest

from tapir_archicad_mcp.extensions.registration import DELETE_ALIASES
from tapir_archicad_mcp.tools.tool_registry import TOOL_CALLABLE_REGISTRY, TOOL_DISCOVERY_CATALOG


@pytest.mark.parametrize(("title", "items"), [
    ("DeleteAttributes", "attributesToDelete"),
    ("DeleteAttributeFolders", "attributeFolders"),
    ("DeleteNavigatorItems", "navigatorItemIds"),
])
def test_legacy_delete_routes_to_tapir_with_dry_run(title, items):
    entry = TOOL_CALLABLE_REGISTRY[DELETE_ALIASES[title]]
    payload = {items: [], "dryRun": True}
    params = entry.params_model.model_validate(payload)
    core = Mock()
    entry.callable(conn_header=SimpleNamespace(core=core), params=params)
    core.post_tapir_command.assert_called_once_with(command=title, parameters=payload)


@pytest.mark.parametrize(("title", "field"), [
    ("FindLibraryParts", "libraryParts"),
    ("GetElementsByCriteria", "elements"),
    ("GetMissingAttributes", "missingAttributes"),
    ("GetFavoriteDetails", None),
])
def test_v069_pagination_rules(title, field):
    key = next(key for key, item in TOOL_DISCOVERY_CATALOG.items() if item["title"] == title)
    assert TOOL_CALLABLE_REGISTRY[key].pagination_field == field
