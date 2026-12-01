#pragma once

#include <NewEngine/Scripting/IScriptRuntime.h>

#include <ScriptCanvas/Asset/RuntimeAsset.h>
#include <ScriptCanvas/Execution/Executor.h>

#include <memory>
#include <string>
#include <unordered_map>

namespace NewEngine::Scripting
{
    // Runtime adapter for O3DE Script Canvas compiled graph assets.
    // Script Canvas remains the graph editor/compiler/execution engine;
    // NewEngine owns its lifecycle and exposes the same entity-safe handles.
    class ScriptCanvasRuntime final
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
            std::unique_ptr<ScriptCanvas::Executor> m_executor;
            AZ::EntityId m_owner;
            bool m_active = false;
        };

        Instance* FindInstance(ScriptInstanceHandle handle);

        std::unordered_map<std::string, ScriptCanvas::RuntimeAssetPtr> m_loadedAssets;
        std::unordered_map<AZ::u64, Instance> m_instances;
        AZ::u64 m_nextInstanceId = 1;
        AZ::u64 m_generation = 1;
        bool m_initialized = false;
    };
}
