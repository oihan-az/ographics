# Opaque Material

Link omega_opaque_material::omega_opaque_material. The module provides the base color, texture, alpha mask, renderable data, GPU layout and asset persistence. It requires only Omega Graphics among the engine modules.

Use register_opaque_material_runtime once per registry. The editor plugin omega.opaque_material owns authoring and inspection. Other material importers can reuse the Assimp reader and model import helper without selecting a shading model.

See [notices](NOTICE.md).
