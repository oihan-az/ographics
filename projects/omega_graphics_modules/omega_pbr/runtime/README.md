# PBR composition

Link omega_pbr::omega_pbr and register the combined runtime through register_pbr_runtime. The pipeline ID stays pbr. Existing scene and settings keys are unchanged.

Each shader-producing module needs a staging call. See [the demo](../../../omega_engine/examples/CMakeLists.txt) for the complete list. Shared include files are resolved during shader compilation.

See the [module map](../README.md).
