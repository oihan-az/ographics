# Omega Project

Omega Project owns project creation, opening and saving, the project manifest, path validation, and the project directory layout. It exposes the asset directory and the startup scene path for the host to use.

The module builds with Omega Engine Core and nlohmann-json. Engine and Editor use its project API to coordinate loading asset and scene content.

Configure the workspace with `-DOGRAPHICS_MODULE=omega_project -DOMEGA_PROJECT_BUILD_TESTS=ON` to build the standalone project tests.
