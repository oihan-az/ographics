# Omega Assets

Omega Assets provides runtime storage for generational asset handles. The typed pool keeps record addresses stable while slots grow and invalidates handles when a slot is reused.

Graphics uses the pool through its typed and erased lookup adapter. Prefabs use it directly and retain their own dependency and ownership rules. The pool supports extracting a record after invalidating its handle, so a consumer can release its dependencies after removal.

Configure the workspace with `-DOGRAPHICS_MODULE=omega_assets -DOMEGA_ASSETS_BUILD_TESTS=ON` to build the standalone asset pool test.
