#include "Components/ScriptSystemComponent.h"
#include <NewEngine/Scripting/ScriptComponent.h>

#include <AzCore/Module/Module.h>

namespace NewEngine::Scripting
{
    class NewEngineScriptingModule final
        : public AZ::Module
    {
    public:
        AZ_RTTI(NewEngineScriptingModule, "{C7B0A3E1-9A54-4D70-8F16-3B2C5D6E7F80}", AZ::Module);

        NewEngineScriptingModule()
        {
            m_descriptors.insert(m_descriptors.end(), {
                ScriptSystemComponent::CreateDescriptor(),
                ScriptComponent::CreateDescriptor()
            });
        }

        AZ::ComponentTypeList GetRequiredSystemComponents() const override
        {
            return AZ::ComponentTypeList{
                azrtti_typeid<ScriptSystemComponent>()
            };
        }
    };
}

#if defined(O3DE_GEM_NAME)
AZ_DECLARE_MODULE_CLASS(AZ_JOIN(Gem_, O3DE_GEM_NAME), NewEngine::Scripting::NewEngineScriptingModule)
#else
AZ_DECLARE_MODULE_CLASS(Gem_NewEngineScripting, NewEngine::Scripting::NewEngineScriptingModule)
#endif
