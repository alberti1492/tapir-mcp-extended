# macOS setup

Use the existing verified `.2` Mac add-on if already installed. Otherwise, install Xcode command-line tools, CMake and Python, obtain the matching Mac SDK from [Graphisoft releases](https://github.com/GRAPHISOFT/archicad-api-devkit/releases), then configure/build:

```sh
cmake -S archicad-addon -B build/mac-ac29 -G Xcode -DAC_VERSION=29 -DAC_API_DEVKIT_DIR=/absolute/path/to/DevKit/Support
cmake --build build/mac-ac29 --config RelWithDebInfo
```

The output is `build/mac-ac29/RelWithDebInfo/TapirAddOn_AC29_Mac.bundle`. Custom builds need appropriate local signing before loading. AC30 uses the matching SDK and `-DAC_VERSION=30`.

For the MCP server, with Python 3.12:

```sh
python3.12 -m venv mcp-server/.venv
mcp-server/.venv/bin/python -m pip install --require-hashes -r mcp-server/requirements.lock.txt
mcp-server/.venv/bin/python -m pip install --no-deps --no-build-isolation -e ./mcp-server
mcp-server/.venv/bin/python mcp-server/scripts/install_codex_config.py
```

The last command prints a configuration entry using this checkout's absolute paths. Add it to your MCP client and fully quit/reopen that client. Keep the intended Archicad instance open. Run `TestConnection`, `GetProjectInfo` and `GetAddOnVersion` to confirm the connection and build.
