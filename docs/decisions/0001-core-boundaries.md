# ADR 0001: Keep the simulation core independent

- Status: Accepted
- Decision: Core domain objects and routing must not depend directly on Oracle, HTTP or dashboard code.
- Reason: Deterministic unit tests should run without external services; adapters can evolve independently.
- Consequences: Add explicit persistence and monitoring interfaces when those modules are implemented; integration tests will exercise adapters against real services.
