#pragma once

#include <NewEngine/Scripting/IScriptApiModule.h>

#include <AzCore/std/string/string_view.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace NewEngine::Scripting
{
    // Owns API modules and controls their initialization, reflection and shutdown order.
    // Registration and reflection are expected to run on the engine startup thread.
    class ScriptApiRegistry final
    {
    public:
        ScriptApiRegistry() = default;
        ~ScriptApiRegistry();

        ScriptApiRegistry(const ScriptApiRegistry&) = delete;
        ScriptApiRegistry& operator=(const ScriptApiRegistry&) = delete;

        bool RegisterModule(std::unique_ptr<IScriptApiModule> module);
        IScriptApiModule* FindModule(const std::string& moduleName) const;
        void ReflectAll(AZ::BehaviorContext& behaviorContext);
        void ShutdownAll();

        size_t GetModuleCount() const;

    private:
        std::unordered_map<std::string, std::unique_ptr<IScriptApiModule>> m_modules;
        std::vector<std::string> m_registrationOrder;
    };
}
