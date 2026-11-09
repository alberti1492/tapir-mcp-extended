from . import custom, generated

from tapir_archicad_mcp.extensions.registration import register_extended_tools
from tapir_archicad_mcp.extensions import status  # noqa: F401

register_extended_tools()

from tapir_archicad_mcp.extensions.batch import register_batch
register_batch()
from tapir_archicad_mcp.extensions import schemas
