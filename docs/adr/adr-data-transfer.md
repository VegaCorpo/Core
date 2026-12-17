# ADR: Data transfer between modules — commands up, state down (proposed, 2026-12-17)

- Context: every datum crossing modules got its own path: body edits through `pollEdits` and the `BodyEdit` queue (Core #47, #49), time scale through a `SpecificDataUI` field read by Core (2026-12-17), camera focus through `syncUIData`, keyboard through `handleActions`. `SpecificDataUI` mixes Core-to-UI lists with UI-to-others state; `camFocusEnt` already has two writers (the Renderer when the followed body disappears, the UI when the entity list changes); `entityAsked`/`spawnRequested` are never read; display options exist in Common (#50) but no interface carries them; `CHANGE_SELECTION` reaches Core and is dropped. Flows from Core, Renderer, Inputs and Physics to the UI have no path at all.
- Options: (1) one path per datum (status quo); (2) a generic string-key settings channel; (3) a templated state relay in Core; (4) one state struct published by the UI plus new alternatives in `BodyEdit`; (5) commands up, state down: one state struct per owning module, one command variant per receiver, Core routes by receiver.
- Choice: option 5.
- Reason: option 4 keeps two writers (keyboard T and UI for trails, Renderer and UI for camera focus), turns `BodyEdit` into a catch-all that reaches the physics queue and `_publishBodies`, and only covers UI-to-others; options 2 and 3 lose typing or keep a Common change per datum. With option 5 the number of paths equals the number of producer-to-consumer pairs, fixed now: a new datum is a field, a new command is a variant alternative.
- Accepted consequences:
  - Ownership is binding: time scale, pause, simulated time, overload -> Core; body catalogue and ids -> Core; kinematics -> Physics; camera follow, display options -> Renderer; keyboard capture -> UI. A module never displays its own copy of state it does not own.
  - `BodyEdit` stays body-only; other commands go to `SimulationCommand` and `RenderCommand`, wrapped in `UICommand`.
  - New interface methods, so a Common bump (0.7.0); all modules migrate together on `commands` branches and must be rebuilt together, because Core does not check the Common version of plugins.
  - Commands are applied after `render()`: one frame of latency.
  - No event goes through the snapshot; pause lives in Core, not in the physics engines.
  - Supersedes the uncommitted time-scale wiring of 2026-12-17: the SetTimeScale handler in SimulationControl replaces it.
  - Implemented first: the command envelope, routing, the time scale and the camera follow; the other owners' commands and states are added when a feature needs them.
