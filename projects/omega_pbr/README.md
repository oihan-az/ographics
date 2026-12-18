# Omega PBR

Omega PBR provides the built-in PBR and Unlit pipelines, renderables, materials, lights, shadows, atmosphere, and their shaders and serializers. Both pipelines consume the same renderable type.

Applications link `omega_pbr::omega_pbr` and supply `register_pbr_runtime` to their runtime registration path. The shader bundle builds with the module and is staged by the Editor and demo.
