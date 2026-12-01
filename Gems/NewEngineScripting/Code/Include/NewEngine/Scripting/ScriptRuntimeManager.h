#pragma once

#include <NewEngine/Scripting/IScriptRuntime.h>

#include <memory>
#include <vector>

namespace NewEngine::Scripting
{
    // Owns one runtime per language and provides deterministic lifecycle
    // dispatch. Runtime implementations remain independent of each other.
    class ScriptRuntimeManager final
    {
    public:
        ScriptRuntimeManager() = default;
        ~ScriptRuntimeManager();

        ScriptRuntimeManager(const ScriptRuntimeManager&) = delete;
        ScriptRuntimeManager& operator=(const ScriptRuntimeManager&) = delete;

        bool RegisterRuntime(std::unique_ptr<IScriptRuntime> runtime);
        IScriptRuntime* FindRuntime(ScriptLanguage language) const;

        ScriptResult InitializeAll();
        void ShutdownAll();

        ScriptResult Load(const ScriptAsset& asset);
        ScriptResult Unload(const ScriptAsset& asset);
        ScriptResult CreateInstance(const ScriptAsset& asset, AZ::EntityId owner, ScriptInstanceHandle& outHandle);
        ScriptResult ActivateInstance(ScriptLanguage language, ScriptInstanceHandle handle);
        void DeactivateInstance(ScriptLanguage language, ScriptInstanceHandle handle);
        void DestroyInstance(ScriptLanguage language, ScriptInstanceHandle handle);

        void UpdateAll(const ScriptContext& context);
        void FixedUpdateAll(const ScriptContext& context);

        bool IsInitialized() const;
        size_t GetRuntimeCount() const;

    private:
        std::vector<std::unique_ptr<IScriptRuntime>> m_runtimes;
        size_t m_initializedCount = 0;
        bool m_initialized = false;
    };
}
