using System.Collections.Concurrent;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace NewEngine.ManagedRuntime;

public interface INewEngineScript
{
    void OnCreate(ulong ownerEntityId) { }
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
    public void OnCreate(ulong ownerEntityId) { }
    public void OnActivate() { }
    public void OnDeactivate() { }
    public void OnUpdate(float deltaTime, double gameTime) { }
    public void OnFixedUpdate(float fixedDeltaTime, double gameTime) { }
    public void OnDestroy() { }
}

public static class NewEngineScriptExports
{
    private static readonly ConcurrentDictionary<ulong, INewEngineScript> Instances = new();
    private static long _nextToken;

    [UnmanagedCallersOnly(EntryPoint = "NewEngineScript_Create")]
    public static ulong Create(ulong ownerEntityId)
    {
        try
        {
            ulong token = unchecked((ulong)Interlocked.Increment(ref _nextToken));
            if (token == 0) return 0;
            var instance = new GameScript();
            instance.OnCreate(ownerEntityId);
            return Instances.TryAdd(token, instance) ? token : 0;
        }
        catch { return 0; }
    }

    [UnmanagedCallersOnly(EntryPoint = "NewEngineScript_Activate")]
    public static int Activate(ulong token) => Invoke(token, script => script.OnActivate());

    [UnmanagedCallersOnly(EntryPoint = "NewEngineScript_Deactivate")]
    public static int Deactivate(ulong token) => Invoke(token, script => script.OnDeactivate());

    [UnmanagedCallersOnly(EntryPoint = "NewEngineScript_Update")]
    public static void Update(ulong token, float deltaTime, double gameTime)
    {
        if (Instances.TryGetValue(token, out var script))
        {
            try { script.OnUpdate(deltaTime, gameTime); } catch { }
        }
    }

    [UnmanagedCallersOnly(EntryPoint = "NewEngineScript_FixedUpdate")]
    public static void FixedUpdate(ulong token, float fixedDeltaTime, double gameTime)
    {
        if (Instances.TryGetValue(token, out var script))
        {
            try { script.OnFixedUpdate(fixedDeltaTime, gameTime); } catch { }
        }
    }

    [UnmanagedCallersOnly(EntryPoint = "NewEngineScript_Destroy")]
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
