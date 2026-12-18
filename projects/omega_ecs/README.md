# Omega ECS

**Data-oriented entity and component management for C++ applications.**

Omega ECS depends on Omega Engine Core for generic sparse sets and typed event queues. It does not depend on Omega Engine, rendering, serialization or editor systems.

- Generational entity handles and deferred entity lifetime
- Typed component storage, dependencies and component change events
- Deferred hierarchical relationships, cycle prevention and subtree destruction
- Generic hierarchy change notifications without spatial or transform policies

Applications supply an event system and control the order of entity, hierarchy and component updates. Spatial behavior such as preserving world transforms when reparenting belongs to the engine's transform system.

## Building

From the workspace root:

```powershell
cmake --preset windows-ecs
cmake --build --preset windows-ecs-release
```

For tests, configure with `-DOMEGA_ECS_BUILD_TESTS=ON`.
