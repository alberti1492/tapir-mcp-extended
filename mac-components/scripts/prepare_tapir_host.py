#!/usr/bin/env python3
"""Stage an isolated Tapir fork with Viewport Components; never modify the input."""
import argparse
import shutil
from pathlib import Path

parser=argparse.ArgumentParser()
parser.add_argument('--tapir',type=Path,required=True,help='Existing archicad-addon source directory')
parser.add_argument('--output',type=Path,required=True,help='Empty output directory')
args=parser.parse_args()
root=Path(__file__).resolve().parents[1]
out=args.output.resolve()
if out.exists():
    raise SystemExit('Output already exists; choose a new staging directory.')
shutil.copytree(args.tapir,out,ignore=shutil.ignore_patterns('.git','build','Build','dist','__pycache__'))
vc=out/'Sources'/'ViewportComponents'
vc.mkdir()
for name in ['ComponentCore.hpp','Components.hpp','Components.cpp','NativeUI.mm']:
    shutil.copy2(root/'Sources'/name,vc/name)
for name in ['TapirHost.hpp','TapirHost.cpp']:
    shutil.copy2(root/'Integration'/name,vc/name)
# The integrated module is part of Tapir, using Tapir's existing identity.
(vc/'BuildIdentity.hpp').write_text('#pragma once\n#define VC_DEVELOPER_ID 826567491\n#define VC_LOCAL_ID 368333322\n#define VC_USING_DEMO_IDS 0\n#define VC_HOST_TAPIR 1\n')
p=out/'Sources'/'AddOnMain.cpp'
s=p.read_text()
s='#include "ViewportComponents/TapirHost.hpp"\n'+s
start=s.index('GSErrCode RegisterInterface (void)')
end=s.index('GSErrCode Initialize (void)',start)
block=s[start:end].replace('    return err;','    err |= VC_Host::RegisterInterface ();\n    return err;')
s=s[:start]+block+s[end:]
start=s.index('GSErrCode Initialize (void)')
end=s.index('GSErrCode FreeData (void)',start)
block=s[start:end].replace('    return err;','    err |= VC_Host::Initialize ();\n    return err;')
s=s[:start]+block+s[end:]
s=s.replace('    ScriptUIPalette::Release ();','    VC_Host::FreeData ();\n    ScriptUIPalette::Release ();')
p.write_text(s)
p=out/'Sources'/'NotificationCommands.cpp'
s=p.read_text()
s='#include "ViewportComponents/Components.hpp"\n'+s
needle='AddElementNotificationClientCommand::ElementEventHandlerProc (const API_NotifyElementType *elemType)\n{'
assert needle in s
s=s.replace(needle,needle+'\n    VC::ElementChanged (elemType);\n    if (clients.empty ()) return NoError;')
p.write_text(s)
p=out/'Sources'/'AddOnVersion.hpp'
s=p.read_text().replace('1.8.0-zone-fix-20261017.2','1.8.0-components-20261021.4')
p.write_text(s)
p=out/'Sources'/'RINT'/'AddOn.grc'
s=p.read_text()
menu=(root/'Sources'/'RINT'/'AddOn.grc').read_text().split("'STR#' 32501",1)[1]
p.write_text(s+"\n'STR#' 32740"+menu)
p=out/'CMakeLists.txt'
s=p.read_text()
s+='''
# Viewport Components host integration (macOS prototype).
if(NOT APPLE)
  message(FATAL_ERROR "This hosted prototype currently requires macOS")
endif()
enable_language(OBJCXX)
target_sources(AddOn PRIVATE Sources/ViewportComponents/NativeUI.mm)
target_include_directories(AddOn PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Sources" "${CMAKE_CURRENT_SOURCE_DIR}/Sources/ViewportComponents")
set_target_properties(AddOn PROPERTIES OBJCXX_STANDARD 20 OBJCXX_STANDARD_REQUIRED YES)
target_compile_options(AddOn PRIVATE "$<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>")
target_link_libraries(AddOn "-framework AppKit")
'''
p.write_text(s)
print(out)
