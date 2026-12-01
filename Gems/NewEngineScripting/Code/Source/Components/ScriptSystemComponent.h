#pragma once

#include <AzCore/Component/Component.h>
#include <NewEngine/Scripting/ScriptInstanceRegistry.h>
#include <NewEngine/Scripting/ScriptRuntimeManager.h>

namespace NewEngine::Scripting
{
    class ScriptSystemComponent final
        : public AZ::Component
    {
    public:
        AZ_COMPONENT(ScriptSystemComponent, "{A21B3E5D-46F1-4D89-9C2A-1E0B4C6D8F10}");

        static void Reflect(AZ::ReflectContext* context);
        static void GetProvidedServices(AZ::ComponentDescriptor::DependencyArrayType& services);
        static void GetIncompatibleServices(AZ::ComponentDescriptor::DependencyArrayType& services);

        void Activate() override;
        void Deactivate() override;

        ScriptInstanceRegistry& GetInstanceRegistry();
        ScriptRuntimeManager& GetRuntimeManager();

    private:
        ScriptInstanceRegistry m_instanceRegistry;
        ScriptRuntimeManager m_runtimeManager;
    };
}
