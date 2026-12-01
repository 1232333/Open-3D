#pragma once

#include <NewEngine/Scripting/IScriptRuntime.h>

#include <AzCore/Module/DynamicModuleHandle.h>
#include <AzCore/std/smart_ptr/unique_ptr.h>

#include <memory>
#include <string>
#include <unordered_map>

namespace NewEngine::Scripting
{
    struct NativeApiV1
    {
        AZ::u32 m_version;
        float (*m_getDeltaTime)();
        int (*m_isEntityActive)(AZ::u64 entityId);
        AZ::u32 (*m_getEntityName)(AZ::u64 entityId, char* buffer, AZ::u32 capacity);
    };

    // Loads ahead-of-time compiled .NET NativeAOT shared libraries.
    // This keeps the engine ABI C-compatible and avoids embedding CoreCLR
    // into the O3DE process. Android support is a separate toolchain target.
    class CSharpScriptRuntime final
        : public IScriptRuntime
    {
    public:
        ScriptLanguage GetLanguage() const override;
        ScriptResult Initialize() override;
        void Shutdown() override;
        ScriptResult Load(const ScriptAsset& asset) override;
        ScriptResult Unload(const ScriptAsset& asset) override;
        ScriptResult CreateInstance(const ScriptAsset& asset, AZ::EntityId owner, ScriptInstanceHandle& outHandle) override;
        void DestroyInstance(ScriptInstanceHandle handle) override;
        ScriptResult Activate(ScriptInstanceHandle handle) override;
        void Deactivate(ScriptInstanceHandle handle) override;
        void Update(const ScriptContext& context) override;
        void FixedUpdate(const ScriptContext& context) override;

    private:
        using CreateFunction = AZ::u64(*)(AZ::u64 ownerEntityId, const NativeApiV1* api);
        using InstanceFunction = int(*)(AZ::u64 instanceToken);
        using UpdateFunction = void(*)(AZ::u64 instanceToken, float deltaTime, double gameTime);

        struct Module
        {
            AZStd::unique_ptr<AZ::DynamicModuleHandle> m_library;
            CreateFunction m_create = nullptr;
            InstanceFunction m_start = nullptr;
            InstanceFunction m_activate = nullptr;
            InstanceFunction m_deactivate = nullptr;
            InstanceFunction m_destroy = nullptr;
            UpdateFunction m_update = nullptr;
            UpdateFunction m_fixedUpdate = nullptr;
        };

        struct Instance
        {
            Module* m_module = nullptr;
            AZ::u64 m_managedToken = 0;
            bool m_active = false;
            bool m_started = false;
        };

        Instance* FindInstance(ScriptInstanceHandle handle);

        std::unordered_map<std::string, Module> m_modules;
        std::unordered_map<AZ::u64, Instance> m_instances;
        AZ::u64 m_nextInstanceId = 1;
        AZ::u64 m_generation = 1;
        bool m_initialized = false;
    };
}
