#pragma once

#include <NewEngine/Scripting/IScriptRuntime.h>

#include <AzCore/RTTI/BehaviorContext.h>
#include <AzCore/Script/ScriptContext.h>

#include <memory>
#include <string>
#include <unordered_map>

namespace NewEngine::Scripting
{
    // Lua runtime backed by O3DE's built-in AZ::ScriptContext (Lua VM).
    // Each script instance receives an isolated VM so globals cannot leak
    // between entities. Script paths are resolved through O3DE FileIO.
    class LuaScriptRuntime final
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
        struct Instance
        {
            std::unique_ptr<AZ::ScriptContext> m_context;
            AZ::EntityId m_owner;
            bool m_active = false;
            bool m_started = false;
        };

        bool ExecuteCallback(Instance& instance, const char* callback, const ScriptContext* frameContext = nullptr);
        Instance* FindInstance(ScriptInstanceHandle handle);

        AZ::BehaviorContext* m_behaviorContext = nullptr;
        std::unordered_map<std::string, std::string> m_loadedScripts;
        std::unordered_map<AZ::u64, Instance> m_instances;
        AZ::u64 m_nextInstanceId = 1;
        AZ::u64 m_generation = 1;
        bool m_initialized = false;
    };
}
