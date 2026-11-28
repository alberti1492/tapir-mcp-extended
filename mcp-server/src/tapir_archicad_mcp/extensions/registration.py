"""Native schemas override generated Tapir input models, retaining images and paging."""
import json
import logging
from pathlib import Path
import re
from functools import lru_cache
from typing import Any, ClassVar
from urllib.parse import urlsplit, urlunsplit

from jsonschema import Draft7Validator
from pydantic import RootModel, model_validator

from tapir_archicad_mcp.extensions.catalog import CATALOG_VERSION, tapir_commands
from tapir_archicad_mcp.extensions.zone_verification import verify_zone_quantities

log = logging.getLogger(__name__)

# Keep the Graphisoft wrapper names as compatibility aliases for the Tapir commands.
DELETE_ALIASES = {
    "DeleteAttributeFolders": "attributes_delete_attribute_folders",
    "DeleteAttributes": "attributes_delete_attributes",
    "DeleteNavigatorItems": "navigator_delete_navigator_items",
}


class NativeParameters(RootModel[dict[str, Any]]):
    """Keep JSON values unchanged; validate using the exact native command schema."""

    native_schema: ClassVar[dict]
    native_validator: ClassVar[Draft7Validator]

    @model_validator(mode="before")
    @classmethod
    def validate_native(cls, value):
        error = next(cls.native_validator.iter_errors(value), None)
        if error is not None:
            location = ".".join(map(str, error.absolute_path)) or "params"
            # Do not include rejected payload values in messages or logs.
            raise ValueError(f"Invalid native parameters at {location} ({error.validator}).")
        return value

    @classmethod
    def __get_pydantic_json_schema__(cls, core_schema, handler):
        return json.loads(json.dumps(cls.native_schema))


@lru_cache(maxsize=None)
def parameter_model(name: str):
    command = next(c for c in commands() if c["name"] == name)
    return type(
        name + "NativeParameters",
        (NativeParameters,),
        {
            "__module__": __name__,
            "native_schema": command["schema"],
            "native_validator": Draft7Validator(command["schema"]),
        },
    )


@lru_cache(maxsize=1)
def commands():
    return tapir_commands(include_upstream=False)


def _sanitize_project_info(response):
    if not isinstance(response, dict) or not response.get("isTeamwork"):
        return response
    response = dict(response)
    location = response.get("projectLocation")
    if isinstance(location, str):
        parts = urlsplit(location)
        response["projectLocation"] = urlunsplit(parts._replace(netloc=parts.netloc.rsplit("@", 1)[-1]))
    return response


def native_call(name):
    def execute(conn_header, params=None):
        parameters = params.root if params is not None else {}
        # Never retry a mutation. Deferred Zone verification only reads quantities/settings.
        response = conn_header.core.post_tapir_command(command=name, parameters=parameters)
        if name == "SetZoneSettings":
            def read(command, arguments):
                if command not in {"GetQuantitiesOfElements", "GetZoneSettings"}:
                    raise ValueError("Zone verification may only read quantities and settings.")
                return conn_header.core.post_tapir_command(command=command, parameters=arguments)
            response = verify_zone_quantities(parameters, response, read)
        if name == "GetProjectInfo":
            response = _sanitize_project_info(response)
        return response
    return execute


def register_extended_tools():
    from tapir_archicad_mcp.tools.tool_registry import (
        TOOL_CALLABLE_REGISTRY,
        TOOL_DISCOVERY_CATALOG,
        _TOOL_INPUT_SCHEMA_CACHE,
        register_tool_for_dispatch,
    )
    # Only replace native wrappers. Official API wrappers keep their own models/dispatch.
    existing = {
        metadata["title"]: (key, TOOL_CALLABLE_REGISTRY[key])
        for key, metadata in TOOL_DISCOVERY_CATALOG.items()
        if TOOL_CALLABLE_REGISTRY[key].callable.__module__.startswith(
            "tapir_archicad_mcp.tools.generated.tapir."
        )
    }
    legacy_keys = json.loads(Path(__file__).with_name("legacy_keys.json").read_text(encoding="utf-8"))
    pagination = json.loads(Path(__file__).with_name("pagination_v069.json").read_text(encoding="utf-8"))
    replaced = added = 0
    for command in commands():
        name = command["name"]
        previous = existing.get(name)
        if previous:
            key, entry = previous
            options = {
                "pagination_field": entry.pagination_field,
                "image_field": entry.image_field,
                "image_list_field": entry.image_list_field,
            }
            replaced += 1
        else:
            key = "tapir_" + re.sub(r"(?<!^)(?=[A-Z][a-z])|(?<=[a-z0-9])(?=[A-Z])", "_", name).lower()
            if key in TOOL_CALLABLE_REGISTRY:
                raise ValueError(f"Extended command key collision: {key}")
            options = {"image_list_field": "images"} if name == "ConvertImages" else {}
            added += 1
        if CATALOG_VERSION == "99.0" and name in pagination:
            options["pagination_field"] = pagination[name]
        canonical_key = legacy_keys.get(name, key)
        if canonical_key != key and canonical_key in TOOL_CALLABLE_REGISTRY:
            raise ValueError(f"Legacy command key collision: {canonical_key}")
        if previous:
            TOOL_DISCOVERY_CATALOG.pop(key, None)
        # Empty native input remains optional, consistent with upstream's no-parameter tools.
        schema = command["schema"]
        has_parameters = bool(schema.get("properties") or schema.get("required") or schema.get("oneOf") or schema.get("allOf"))
        _TOOL_INPUT_SCHEMA_CACHE.pop(key, None)
        TOOL_CALLABLE_REGISTRY.pop(key, None)
        dispatch_keys = list(dict.fromkeys([canonical_key, key]))
        if CATALOG_VERSION == "99.0" and name in DELETE_ALIASES:
            dispatch_keys.append(DELETE_ALIASES[name])
        for dispatch_key in dispatch_keys:
            _TOOL_INPUT_SCHEMA_CACHE.pop(dispatch_key, None)
            TOOL_CALLABLE_REGISTRY.pop(dispatch_key, None)
            register_tool_for_dispatch(
                native_call(name), name=dispatch_key, title=name,
                description=command["description"] + f" Native schema: extended Tapir {CATALOG_VERSION}.",
                params_model=parameter_model(name) if has_parameters else None,
                **options,
            )
    log.info("Extended Tapir %s: %s native commands (%s updated, %s added)", CATALOG_VERSION, len(commands()), replaced, added)
