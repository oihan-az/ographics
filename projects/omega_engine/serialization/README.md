# Omega Serialization

**Reusable JSON serialization and persistent reference infrastructure for C++ applications.**

The module depends on Omega Engine Core, Omega ECS and nlohmann-json. It does not depend on Omega Engine, graphics, projects or concrete component/asset types.

- Validated JSON values and math conversion
- Type-registered component encoding and decoding
- Entity hierarchy capture and instantiation using ECS dependencies
- Persistent asset identity, reference callbacks and type-registered persistence adapters

Component serialization contexts use reference callbacks, so the same serializers work with project asset registries, prefab-local references or other reference providers. The persistent asset registry is directory-based and independent of project lifecycle. Concrete serialization implementations and project/scene orchestration remain in their owning engine modules.

## Building

From the workspace root:

```powershell
cmake --preset windows-serialization
cmake --build --preset windows-serialization-release
```

For tests, configure with `-DOMEGA_SERIALIZATION_BUILD_TESTS=ON`.
