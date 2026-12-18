# Omega Assets

Omega Assets provides runtime storage for generational asset handles. The typed pool keeps record addresses stable while slots grow and invalidates handles when a slot is reused.

The graphics asset system uses the pool through its own typed and erased lookup adapter. Residency, dependencies, and ownership policy belong to the consumers.

Configure the workspace with `-DOGRAPHICS_MODULE=omega_assets -DOMEGA_ASSETS_BUILD_TESTS=ON` to build the standalone asset pool test.
