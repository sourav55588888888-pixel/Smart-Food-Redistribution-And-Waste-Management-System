# Architecture and refactoring notes

## Source and preservation choices

Primary input: `FoodBridge_PBL_Project.zip`, SHA-256:
`2B2FE81CE73846373693BF7D8C7203FB519F11A2A9C58AB1F0DFAC554D80223F`.

The original archive contains 14 files: five backend headers, backend main and tests, three frontend files, two launch scripts, a Makefile and README. See the generated inventory for the authoritative file list.

The approximate 40% retention request was treated as a design guideline, not a line-replacement quota. The handwritten data structures, OOP behavior, markup, styling, chart logic, fixtures and tests were intentionally preserved where sound. Much of that implementation remains recognizable after extraction. No exact 40/60 code-retention ratio is claimed; third-party header size alone would make a raw byte percentage misleading. The work changes boundaries and ownership of responsibilities rather than rewriting correct algorithms to inflate a diff.

## Backend flow

`main` parses configuration, loads or seeds an `App`, and starts either the console demo or HTTP server. `App` owns the inventory, NGOs, queue, transaction stack, predictor, graph, store, matching engine and request mutex.

The HTTP server registers six route groups. Each handler uses the shared JSON/error wrapper and the same application mutex, preserving the original serialized mutation behavior. Domain classes know nothing about HTTP. Service headers expose the original PBL algorithms; `food_service.cpp` coordinates creation, inventory insertion, history and saving. Cross-layer entity convenience methods live in `domain/relationships.cpp`, so domain headers can use forward declarations instead of including all services.

`DataStore` owns the existing six text-file formats. Serialization remains on domain objects. Headers are self-contained through explicit includes, and non-inline orchestration functions are compiled in source files. Bundled third-party code is isolated under `vendor` and treated as system includes by CMake.

## Frontend flow

The entry module first loads the bundled page and dialog templates, then binds events. Native ES imports connect four screen controllers to shared state, presentation helpers, the same-origin API client and router. No window globals or frontend build tool are needed.

The router serializes refreshes and queues another refresh when navigation occurs during a request. Page functions retain existing rendering and filtering behavior. The shared action module handles navigation, removal and transaction advancement. The chart renderer is reused across canteen/admin; food badges, lifetime bars, formatting and feedback are reusable components. CSS is split into ordered files while preserving the existing rules and appearance.

## Meaningful behavior fixes

- CMake tracks source/header dependencies, replacing launch scripts that could reuse stale binaries.
- CLI parsing reports invalid/unknown options and missing values cleanly; data/static locations are configurable for isolated runs.
- Body/query numeric parsing rejects trailing text, non-finite values and integer overflow/fractions where integers are required. Domain setters also reject non-finite quantities/prices/capacities.
- Request bodies must be JSON objects. Existing error responses remain JSON with an `error` field.
- Storage streams report failures instead of silently reporting a successful save. Unknown food record types are skipped with an error instead of being treated as prepared food.
- Form controls use `elements.namedItem` where names can collide with form properties.
- Follow-up page reloads after mutations are awaited within their error boundaries.
- Dialog return values are cleared before opening, preventing Escape from reusing a previous successful submission result.
- Localhost is the default binding; LAN binding remains available through `--host`. The frontend is served from the same origin, so wildcard CORS headers are no longer needed.

## Dependency changes

Runtime technologies and third-party header versions are unchanged. CMake is the new required build orchestrator. Node.js is optional test tooling; `package.json` provides convenient test scripts and ES-module semantics with no npm packages. No cloud service, database, authentication library, secret or asset download was added.

## Verification scope

The original tests establish a baseline. Additional tests cover module linkage, selectors/templates, presentation helpers, malformed numbers, failed persistence, and save/reload behavior. The API suite exercises the real executable through HTTP with disposable state. Browser checks cover real page initialization and navigation. See `VERIFICATION.md` for actual results and platform limits.
