# Omega Importing

Optional source-asset tooling built on Omega Engine. Runtime applications can load native project assets without linking Assimp or stb.

- Source file dispatch is registered by output handle type and file extension
- Backend readers use the `read_<backend>_<asset>` naming convention, while `register_*_file_importer` functions register native output adapters
- Assimp scene reading invokes a per-material reader and shares texture decoding and caching across materials
- Base opaque material reading and native material creation are reusable by different shading models
- Model preparation creates processed sources on a worker; finalization creates independent native assets and a prefab on the calling thread
- Prefab hierarchy components are encoded through the engine component serialization registry without creating ECS entities
- Material conversion and primitive serialization are registered independently
- Asset imports are transactional and persist the full batch through the project asset system

The editor imports models through the **Prefabs** asset tab. Mesh and texture imports remain available in their respective tabs.
