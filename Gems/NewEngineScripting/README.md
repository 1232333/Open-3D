# NewEngineScripting

NewEngine's shared gameplay scripting layer for O3DE 2.8.x.

## Runtime layout

| Language | Runtime implementation | Asset input |
|---|---|---|
| Lua | O3DE `AZ::ScriptContext`, one isolated context per script instance | FileIO-resolvable Lua source path |
| C# | .NET 8 NativeAOT shared-library ABI | Published native library path |
| Blueprint | O3DE Script Canvas `RuntimeAsset` and `Executor` | Compiled Script Canvas asset path + valid AssetId |

The Gem reuses O3DE's Lua and Script Canvas execution systems. It does not
replace either VM or graph engine.

## Entity workflow

1. Add the `NewEngine Script` component to an entity.
2. Select Lua, C#, or Blueprint.
3. Set the script asset path.
4. For Blueprint, also set the compiled Script Canvas AssetId.
5. Entity activation loads the asset and creates an instance. Lua and C# then
   receive `OnCreate`, `OnStart`, and `OnActivate`; Blueprint starts its
   compiled Script Canvas graph through `Executor::Execute`.
6. Entity deactivation calls Lua/C# `OnDeactivate` and `OnDestroy`, stops the
   Blueprint executor, and releases the instance.

The required `ScriptSystemComponent` is installed by the Gem module and
drives per-frame and fixed-step updates through O3DE TickBus.

## Shared Core API

Lua and Script Canvas receive these BehaviorContext global methods:

- `NewEngine_GetDeltaTime()`
- `NewEngine_IsEntityActive(entityId)`
- `NewEngine_GetEntityName(entityId)`

C# receives the equivalent `NewEngineApi.GetDeltaTime()`,
`NewEngineApi.IsEntityActive(entityId)`, and
`NewEngineApi.GetEntityName(entityId)` functions through the versioned
native API table.

The API registry is designed for additional versioned modules such as
Transform, Input, Physics, Audio, Animation, and UI. Those modules are not
implemented yet.

## C# build

See [Managed/README.md](Managed/README.md). The checked-in .NET 8 project
publishes a NativeAOT shared library. Linux x64 publishing is covered by CI.
Windows is an intended desktop target but has not yet been validated here.
Android C# packaging/AOT is not implemented or claimed yet.

NativeAOT libraries are native code loaded into the engine process. Only load
trusted script libraries.

## Validation status

The repository CI checks Gem metadata/source registration and builds the C#
NativeAOT library for Linux x64. These checks do not compile the O3DE C++
Gem. A full O3DE C++ configure/build and runtime test in the Editor/game are
still required before treating the Gem as production-ready.
