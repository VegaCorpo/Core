# Data flow between modules: commands up, state down

Every state has one owner that publishes it; other modules change it only by sending a command to its owner. Core routes commands by receiver and relays state, without reading render or UI details.

## Commands (up)

```mermaid
flowchart LR
    classDef plugin fill:#dbeafe,stroke:#1d4ed8,color:#0f172a
    classDef core fill:#f1f5f9,stroke:#475569,color:#0f172a
    classDef thread fill:#dcfce7,stroke:#15803d,color:#0f172a
    classDef later fill:#ffffff,stroke:#9ca3af,stroke-dasharray:5 5,color:#4b5563

    INPUTS["Inputs<br/>poll()"]:::plugin
    R_ACT["Renderer<br/>handleActions()"]:::plugin
    UI_POLL["UI<br/>pollCommands()"]:::plugin
    ROUTE{"Core<br/>_routeCommands()"}:::core
    CATALOG["Core · BodyCatalog<br/>validates, allocates ids"]:::core
    CLOCK["Core · clock<br/>timeScale"]:::core
    R_CMD["Renderer<br/>handleCommand()"]:::plugin
    PHYSICS(["Physics engine<br/>physics thread"]):::thread
    MERGES["Physics pollBodyEdits()<br/>merges, later"]:::later

    INPUTS -->|"InputAction"| R_ACT
    UI_POLL -->|"UICommand"| ROUTE
    ROUTE -->|"BodyEdit"| CATALOG
    ROUTE -->|"SimulationCommand"| CLOCK
    ROUTE -->|"RenderCommand, opaque"| R_CMD
    MERGES -.->|"BodyEdit"| CATALOG
    CATALOG -->|"LockedQueue#lt;BodyEdit#gt;"| PHYSICS
    CLOCK -->|"atomics"| PHYSICS
```

## State (down)

```mermaid
flowchart LR
    classDef plugin fill:#dbeafe,stroke:#1d4ed8,color:#0f172a
    classDef core fill:#f1f5f9,stroke:#475569,color:#0f172a
    classDef thread fill:#dcfce7,stroke:#15803d,color:#0f172a
    classDef buffer fill:#fef3c7,stroke:#b45309,color:#0f172a

    PHYSICS(["Physics engine<br/>physics thread"]):::thread
    SNAP["TripleBuffering#lt;Snapshot#gt;<br/>WorldState"]:::buffer
    CORE["Core<br/>interpolation, catalogue, clock"]:::core
    RENDERER["Renderer<br/>owns camera follow"]:::plugin
    UI["UI<br/>shows state, never keeps a copy"]:::plugin

    PHYSICS -->|"publish()"| SNAP
    SNAP -->|"tryConsume()"| CORE
    CORE -->|"interpolated WorldState<br/>SpecificDataRender on change"| RENDERER
    CORE -->|"WorldState, PublishedDataCore<br/>SpecificDataUI on change"| UI
    RENDERER -->|"PublishedDataRender<br/>relayed by Core"| UI
```
