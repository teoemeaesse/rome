# newton

Engine plugin.

## Layout

- `plugin.json` - plugin metadata
- `CMakeLists.txt` - standardized plugin build file
- `src/plugin.cpp` - required plugin entrypoints
- `src/` - plugin source files
- `include/` - plugin header files

## Build

With the SDK's tools:

```sh
tools/build_plugin.sh path/to/rome-newton              # Debug
tools/build_plugin.sh path/to/rome-newton --release    # Release
```

The plugin binary is written to `bin/`. Delete `build/` and `bin/` to clean.
