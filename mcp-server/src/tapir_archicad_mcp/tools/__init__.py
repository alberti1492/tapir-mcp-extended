from . import generated
from .custom import element_queries

from tapir_archicad_mcp.extensions.registration import register_extended_tools
from tapir_archicad_mcp.extensions import status

register_extended_tools()

from tapir_archicad_mcp.extensions.batch import register_batch
register_batch()
from tapir_archicad_mcp.extensions import schemas
from .custom import functions
