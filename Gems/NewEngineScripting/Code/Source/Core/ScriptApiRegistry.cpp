#include <NewEngine/Scripting/ScriptApiRegistry.h>

namespace NewEngine::Scripting
{
    ScriptApiRegistry::~ScriptApiRegistry()
    {
        ShutdownAll();
    }

    bool ScriptApiRegistry::RegisterModule(std::unique_ptr<IScriptApiModule> module)
    {
        if (!module)
        {
            return false;
        }

        const AZStd::string_view moduleNameView = module->GetModuleName();
        if (moduleNameView.empty())
        {
            return false;
        }

        const std::string moduleName(moduleNameView.data(), moduleNameView.size());
        if (m_modules.find(moduleName) != m_modules.end())
        {
            return false;
        }

        if (!module->Initialize())
        {
            module->Shutdown();
            return false;
        }

        m_registrationOrder.push_back(moduleName);
        m_modules.emplace(moduleName, std::move(module));
        return true;
    }

    IScriptApiModule* ScriptApiRegistry::FindModule(const std::string& moduleName) const
    {
        const auto found = m_modules.find(moduleName);
        return found == m_modules.end() ? nullptr : found->second.get();
    }

    void ScriptApiRegistry::ReflectAll(AZ::BehaviorContext& behaviorContext)
    {
        for (const std::string& moduleName : m_registrationOrder)
        {
            const auto found = m_modules.find(moduleName);
            if (found != m_modules.end())
            {
                found->second->RegisterBindings(behaviorContext);
            }
        }
    }

    void ScriptApiRegistry::ShutdownAll()
    {
        for (auto it = m_registrationOrder.rbegin(); it != m_registrationOrder.rend(); ++it)
        {
            const auto found = m_modules.find(*it);
            if (found != m_modules.end())
            {
                found->second->Shutdown();
            }
        }

        m_registrationOrder.clear();
        m_modules.clear();
    }

    size_t ScriptApiRegistry::GetModuleCount() const
    {
        return m_modules.size();
    }
}
