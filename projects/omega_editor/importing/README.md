# Omega Importing

Source-asset tooling built on Omega Engine. Importing turns source files into native project assets for the Editor and other asset tools. Runtime applications load the resulting assets through Omega Engine.

- Source file dispatch is registered by output handle type and file extension
- Backend readers use the `read_<backend>_<asset>` naming convention, while `register_*_file_importer` functions register native output adapters
- Assimp scene reading invokes a per-material reader and shares texture decoding and caching across materials
- Shading-specific material readers and native material adapters are provided by modules such as [Omega PBR](../../omega_graphics_modules/omega_pbr/README.md)
- Model preparation creates processed sources on a worker. Finalization creates independent native assets and a prefab on the calling thread
- Prefab hierarchy components are encoded through the engine component serialization registry without creating ECS entities
- Material conversion and primitive serialization are registered independently
- Asset imports are transactional and persist the full batch through the project asset system

The editor imports models through the **Prefabs** asset tab. Mesh and texture imports remain available in their respective tabs.
