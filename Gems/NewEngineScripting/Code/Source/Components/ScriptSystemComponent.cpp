#include "ScriptSystemComponent.h"

#include <AzCore/Serialization/SerializeContext.h>
#include <AzCore/Debug/Trace.h>

namespace NewEngine::Scripting
{
    void ScriptSystemComponent::Reflect(AZ::ReflectContext* context)
    {
        if (auto* serializeContext = azrtti_cast<AZ::SerializeContext*>(context))
        {
            serializeContext->Class<ScriptSystemComponent, AZ::Component>()
                ->Version(1);
        }
    }

    void ScriptSystemComponent::GetProvidedServices(AZ::ComponentDescriptor::DependencyArrayType& services)
    {
        services.push_back(AZ_CRC_CE("NewEngineScriptingService"));
    }

    void ScriptSystemComponent::GetIncompatibleServices(AZ::ComponentDescriptor::DependencyArrayType& services)
    {
        services.push_back(AZ_CRC_CE("NewEngineScriptingService"));
    }

    void ScriptSystemComponent::Activate()
    {
        const ScriptResult result = m_runtimeManager.InitializeAll();
        AZ_Error("NewEngineScripting", result.m_success,
            "Script runtime initialization failed: %s", result.m_message.c_str());
    }

    void ScriptSystemComponent::Deactivate()
    {
        m_runtimeManager.ShutdownAll();
        m_instanceRegistry.Clear();
    }

    ScriptInstanceRegistry& ScriptSystemComponent::GetInstanceRegistry()
    {
        return m_instanceRegistry;
    }

    ScriptRuntimeManager& ScriptSystemComponent::GetRuntimeManager()
    {
        return m_runtimeManager;
    }
}
