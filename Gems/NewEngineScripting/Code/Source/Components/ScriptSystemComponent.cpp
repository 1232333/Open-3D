#include "ScriptSystemComponent.h"

#include <AzCore/Serialization/SerializeContext.h>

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
        m_runtimeManager.InitializeAll();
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
