#include <NewEngine/Scripting/ScriptRuntimeManager.h>

#include <algorithm>

namespace NewEngine::Scripting
{
    namespace
    {
        ScriptResult MissingRuntime(ScriptLanguage language)
        {
            const char* name = "unknown";
            switch (language)
            {
            case ScriptLanguage::Lua: name = "Lua"; break;
            case ScriptLanguage::CSharp: name = "C#"; break;
            case ScriptLanguage::Blueprint: name = "Blueprint"; break;
            }
            return ScriptResult::Failure(AZStd::string::format("No runtime is registered for %s.", name));
        }
    }

    ScriptRuntimeManager::~ScriptRuntimeManager()
    {
        ShutdownAll();
    }

    bool ScriptRuntimeManager::RegisterRuntime(std::unique_ptr<IScriptRuntime> runtime)
    {
        if (!runtime || m_initialized)
        {
            return false;
        }

        const ScriptLanguage language = runtime->GetLanguage();
        const auto duplicate = std::find_if(
            m_runtimes.begin(), m_runtimes.end(),
            [language](const std::unique_ptr<IScriptRuntime>& existing)
            {
                return existing && existing->GetLanguage() == language;
            });

        if (duplicate != m_runtimes.end())
        {
            return false;
        }

        m_runtimes.push_back(std::move(runtime));
        return true;
    }

    IScriptRuntime* ScriptRuntimeManager::FindRuntime(ScriptLanguage language) const
    {
        const auto found = std::find_if(
            m_runtimes.begin(), m_runtimes.end(),
            [language](const std::unique_ptr<IScriptRuntime>& runtime)
            {
                return runtime && runtime->GetLanguage() == language;
            });

        return found == m_runtimes.end() ? nullptr : found->get();
    }

    ScriptResult ScriptRuntimeManager::InitializeAll()
    {
        if (m_initialized)
        {
            return ScriptResult::Success();
        }

        m_initializedCount = 0;
        for (const std::unique_ptr<IScriptRuntime>& runtime : m_runtimes)
        {
            if (!runtime)
            {
                ShutdownAll();
                return ScriptResult::Failure("A registered script runtime is null.");
            }

            ScriptResult result = runtime->Initialize();
            if (!result.m_success)
            {
                runtime->Shutdown();
                ShutdownAll();
                return result;
            }
            ++m_initializedCount;
        }

        m_initialized = true;
        return ScriptResult::Success();
    }

    void ScriptRuntimeManager::ShutdownAll()
    {
        while (m_initializedCount > 0)
        {
            --m_initializedCount;
            m_runtimes[m_initializedCount]->Shutdown();
        }
        m_initialized = false;
    }

    ScriptResult ScriptRuntimeManager::Load(const ScriptAsset& asset)
    {
        if (!m_initialized)
        {
            return ScriptResult::Failure("Script runtimes are not initialized.");
        }
        IScriptRuntime* runtime = FindRuntime(asset.m_language);
        return runtime ? runtime->Load(asset) : MissingRuntime(asset.m_language);
    }

    ScriptResult ScriptRuntimeManager::Unload(const ScriptAsset& asset)
    {
        if (!m_initialized)
        {
            return ScriptResult::Failure("Script runtimes are not initialized.");
        }
        IScriptRuntime* runtime = FindRuntime(asset.m_language);
        return runtime ? runtime->Unload(asset) : MissingRuntime(asset.m_language);
    }

    ScriptResult ScriptRuntimeManager::CreateInstance(
        const ScriptAsset& asset, AZ::EntityId owner, ScriptInstanceHandle& outHandle)
    {
        outHandle.Reset();
        if (!m_initialized)
        {
            return ScriptResult::Failure("Script runtimes are not initialized.");
        }
        IScriptRuntime* runtime = FindRuntime(asset.m_language);
        return runtime ? runtime->CreateInstance(asset, owner, outHandle) : MissingRuntime(asset.m_language);
    }

    ScriptResult ScriptRuntimeManager::ActivateInstance(ScriptLanguage language, ScriptInstanceHandle handle)
    {
        if (!m_initialized)
        {
            return ScriptResult::Failure("Script runtimes are not initialized.");
        }
        IScriptRuntime* runtime = FindRuntime(language);
        return runtime ? runtime->Activate(handle) : MissingRuntime(language);
    }

    void ScriptRuntimeManager::DeactivateInstance(ScriptLanguage language, ScriptInstanceHandle handle)
    {
        if (m_initialized)
        {
            if (IScriptRuntime* runtime = FindRuntime(language))
            {
                runtime->Deactivate(handle);
            }
        }
    }

    void ScriptRuntimeManager::DestroyInstance(ScriptLanguage language, ScriptInstanceHandle handle)
    {
        if (m_initialized)
        {
            if (IScriptRuntime* runtime = FindRuntime(language))
            {
                runtime->DestroyInstance(handle);
            }
        }
    }

    void ScriptRuntimeManager::UpdateAll(const ScriptContext& context)
    {
        if (!m_initialized || context.m_isPaused)
        {
            return;
        }

        for (const std::unique_ptr<IScriptRuntime>& runtime : m_runtimes)
        {
            if (runtime)
            {
                runtime->Update(context);
            }
        }
    }

    void ScriptRuntimeManager::FixedUpdateAll(const ScriptContext& context)
    {
        if (!m_initialized || context.m_isPaused)
        {
            return;
        }

        for (const std::unique_ptr<IScriptRuntime>& runtime : m_runtimes)
        {
            if (runtime)
            {
                runtime->FixedUpdate(context);
            }
        }
    }

    bool ScriptRuntimeManager::IsInitialized() const
    {
        return m_initialized;
    }

    size_t ScriptRuntimeManager::GetRuntimeCount() const
    {
        return m_runtimes.size();
    }
}
