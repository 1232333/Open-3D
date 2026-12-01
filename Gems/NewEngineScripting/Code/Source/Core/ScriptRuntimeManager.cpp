#include <NewEngine/Scripting/ScriptRuntimeManager.h>

#include <algorithm>

namespace NewEngine::Scripting
{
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
                // Include the failing runtime in cleanup: Initialize may have
                // acquired resources before reporting failure.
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
