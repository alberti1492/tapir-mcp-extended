"""Bounded cached build checks prevent 99.0 inputs reaching an older native add-on."""
import json
import time
from tapir_archicad_mcp.extensions.catalog import CATALOG_VERSION, HERE

_verified = {}


def ensure_matching_build(header):
    if CATALOG_VERSION != "99.0":
        return
    now = time.monotonic()
    key = id(header.core)
    cached = _verified.get(key)
    if cached is not None and cached[0] is header.core and now - cached[1] < 5:
        return
    expected = json.loads((HERE / "CATALOG_ORIGIN.json").read_text())
    actual = header.core.post_tapir_command(command="GetAddOnVersion", parameters={})
    if (not isinstance(actual, dict) or actual.get("version") != expected["version"]
            or actual.get("buildId") != expected["buildId"]):
        raise ValueError("Tapir build does not match the 99.0 catalog. Load the supplied 99.0 add-on, "
                         "then rediscover Archicad. No requested model command was dispatched.")
    if len(_verified) > 64:
        _verified.clear()
    _verified[key] = (header.core, now)
