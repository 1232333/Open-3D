using System.Collections.Concurrent;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Text;

namespace NewEngine.ManagedRuntime;

[StructLayout(LayoutKind.Sequential)]
public unsafe struct NativeApiV1
{
    public uint Version;
    public delegate* unmanaged[Cdecl]<float> GetDeltaTime;
    public delegate* unmanaged[Cdecl]<ulong, int> IsEntityActive;
    public delegate* unmanaged[Cdecl]<ulong, byte*, uint, uint> GetEntityName;
}

public static unsafe class NewEngineApi
{
    private static delegate* unmanaged[Cdecl]<float> _getDeltaTime;
    private static delegate* unmanaged[Cdecl]<ulong, int> _isEntityActive;
    private static delegate* unmanaged[Cdecl]<ulong, byte*, uint, uint> _getEntityName;

    internal static void Bind(NativeApiV1* api)
    {
        if (api == null || api->Version != 1) return;
        _getDeltaTime = api->GetDeltaTime;
        _isEntityActive = api->IsEntityActive;
        _getEntityName = api->GetEntityName;
    }

    public static float GetDeltaTime() => _getDeltaTime == null ? 0.0f : _getDeltaTime();
    public static bool IsEntityActive(ulong entityId) =>
        _isEntityActive != null && _isEntityActive(entityId) != 0;

    public static string GetEntityName(ulong entityId)
    {
        if (_getEntityName == null) return string.Empty;
        byte* buffer = stackalloc byte[256];
        uint length = _getEntityName(entityId, buffer, 256);
        return Encoding.UTF8.GetString(new ReadOnlySpan<byte>(buffer, (int)length));
    }
}

public interface INewEngineScript
{
    void OnCreate(ulong ownerEntityId) { }
    void OnStart() { }
    void OnActivate() { }
    void OnDeactivate() { }
    void OnUpdate(float deltaTime, double gameTime) { }
    void OnFixedUpdate(float fixedDeltaTime, double gameTime) { }
    void OnDestroy() { }
}

// A compiled C# script library implements this class. Replace the sample
// implementation with the game-specific script before publishing NativeAOT.
public sealed class GameScript : INewEngineScript
{
    private ulong _ownerEntityId;

    public void OnCreate(ulong ownerEntityId)
    {
        _ownerEntityId = ownerEntityId;
    }

    public void OnStart() { }
    public void OnActivate() { }
    public void OnDeactivate() { }

    public void OnUpdate(float deltaTime, double gameTime)
    {
        if (NewEngineApi.IsEntityActive(_ownerEntityId))
        {
            string entityName = NewEngineApi.GetEntityName(_ownerEntityId);
        }
    }

    public void OnFixedUpdate(float fixedDeltaTime, double gameTime) { }
    public void OnDestroy() { }
}

public static class NewEngineScriptExports
{
    private static readonly ConcurrentDictionary<ulong, INewEngineScript> Instances = new();
    private static long _nextToken;

    [UnmanagedCallersOnly(EntryPoint = "NewEngineScript_Create", CallConvs = new[] { typeof(CallConvCdecl) })]
    public static unsafe ulong Create(ulong ownerEntityId, NativeApiV1* api)
    {
        try
        {
            NewEngineApi.Bind(api);
            ulong token = unchecked((ulong)Interlocked.Increment(ref _nextToken));
            if (token == 0) return 0;
            var instance = new GameScript();
            instance.OnCreate(ownerEntityId);
            return Instances.TryAdd(token, instance) ? token : 0;
        }
        catch { return 0; }
    }

    [UnmanagedCallersOnly(EntryPoint = "NewEngineScript_Start", CallConvs = new[] { typeof(CallConvCdecl) })]
    public static int Start(ulong token) => Invoke(token, script => script.OnStart());

    [UnmanagedCallersOnly(EntryPoint = "NewEngineScript_Activate", CallConvs = new[] { typeof(CallConvCdecl) })]
    public static int Activate(ulong token) => Invoke(token, script => script.OnActivate());

    [UnmanagedCallersOnly(EntryPoint = "NewEngineScript_Deactivate", CallConvs = new[] { typeof(CallConvCdecl) })]
    public static int Deactivate(ulong token) => Invoke(token, script => script.OnDeactivate());

    [UnmanagedCallersOnly(EntryPoint = "NewEngineScript_Update", CallConvs = new[] { typeof(CallConvCdecl) })]
    public static void Update(ulong token, float deltaTime, double gameTime)
    {
        if (Instances.TryGetValue(token, out var script))
        {
            try { script.OnUpdate(deltaTime, gameTime); } catch { }
        }
    }

    [UnmanagedCallersOnly(EntryPoint = "NewEngineScript_FixedUpdate", CallConvs = new[] { typeof(CallConvCdecl) })]
    public static void FixedUpdate(ulong token, float fixedDeltaTime, double gameTime)
    {
        if (Instances.TryGetValue(token, out var script))
        {
            try { script.OnFixedUpdate(fixedDeltaTime, gameTime); } catch { }
        }
    }

    [UnmanagedCallersOnly(EntryPoint = "NewEngineScript_Destroy", CallConvs = new[] { typeof(CallConvCdecl) })]
    public static int Destroy(ulong token)
    {
        if (!Instances.TryRemove(token, out var script)) return 0;
        try { script.OnDestroy(); return 1; } catch { return 0; }
    }

    private static int Invoke(ulong token, Action<INewEngineScript> callback)
    {
        if (!Instances.TryGetValue(token, out var script)) return 0;
        try { callback(script); return 1; } catch { return 0; }
    }
}
