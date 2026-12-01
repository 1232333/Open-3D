# NewEngine C# scripts (NativeAOT)

The native C++ runtime loads one compiled NativeAOT shared library per C# script
asset. The library must export these C ABI entry points:

- `NewEngineScript_Create(ulong ownerEntityId) -> ulong`
- `NewEngineScript_Start(ulong instanceToken) -> int`
- `NewEngineScript_Activate(ulong instanceToken) -> int`
- `NewEngineScript_Deactivate(ulong instanceToken) -> int`
- `NewEngineScript_Update(ulong instanceToken, float deltaTime, double gameTime) -> void`
- `NewEngineScript_FixedUpdate(ulong instanceToken, float fixedDeltaTime, double gameTime) -> void`
- `NewEngineScript_Destroy(ulong instanceToken) -> int`

The project in `NewEngine.ManagedRuntime` provides the ABI exports and a sample
`INewEngineScript` implementation. Replace `GameScript` with the script class
for the asset, then publish for the target desktop runtime identifier.

Examples:

```sh
dotnet publish Gems/NewEngineScripting/Managed/NewEngine.ManagedRuntime/NewEngine.ManagedRuntime.csproj -c Release -r win-x64
dotnet publish Gems/NewEngineScripting/Managed/NewEngine.ManagedRuntime/NewEngine.ManagedRuntime.csproj -c Release -r linux-x64
```

The resulting native library path is supplied as `ScriptAsset.m_assetPath`
with language `CSharp`. Windows and Linux desktop targets are the initial
NativeAOT targets. Android requires a separate supported NativeAOT toolchain
and ABI validation; it is not claimed by this first implementation.

Each compiled script library is a separate native module. The current sample
builds one `GameScript` type per library and uses an opaque token for each
runtime instance. Exceptions are contained at the unmanaged boundary.

## Runtime integration notes

- Lua assets are loaded through O3DE FileIO and executed in isolated
  `AZ::ScriptContext` instances. Lifecycle globals are `owner_entity_id`,
  `delta_time`, `fixed_delta_time`, and `game_time`.
- Blueprint assets must be compiled Script Canvas runtime assets. Set both
  `ScriptAsset.m_assetId` and `ScriptAsset.m_assetPath` before loading.
- Lua and Script Canvas use O3DE BehaviorContext. The initial shared Core API
  exposes `NewEngine_GetDeltaTime`, `NewEngine_IsEntityActive`, and
  `NewEngine_GetEntityName`.
- C# uses the same native entity/time services through the versioned
  `NativeApiV1` function table. More API groups will be added through this
  versioned table and the shared BehaviorContext modules.

## Attaching a script to an entity

Enable the `NewEngineScripting` Gem (it is listed in the engine defaults), add
the `NewEngine Script` component to an entity, then select the language and
asset path. For Lua, use a FileIO-resolvable `.lua` path. For C#, use the
published NativeAOT shared-library path. For Blueprint, use the compiled
Script Canvas runtime asset path and its valid AssetId. The component loads,
creates, starts, and activates the script when its entity activates, then
deactivates and destroys the instance when the entity deactivates.
