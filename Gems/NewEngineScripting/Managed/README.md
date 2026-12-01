# NewEngine C# scripts (NativeAOT)

The native C++ runtime loads one compiled NativeAOT shared library per C# script
asset. The library must export these C ABI entry points:

- `NewEngineScript_Create(ulong ownerEntityId) -> ulong`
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
