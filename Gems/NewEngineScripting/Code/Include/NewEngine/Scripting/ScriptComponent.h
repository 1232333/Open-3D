#pragma once

#include <AzCore/Component/Component.h>
#include <NewEngine/Scripting/ScriptTypes.h>

namespace NewEngine::Scripting
{
    class ScriptComponent final
        : public AZ::Component
    {
    public:
        AZ_COMPONENT(ScriptComponent, "{5C67DAB3-12F9-4D1A-8B4C-9A2D6F01E5B7}");

        static void Reflect(AZ::ReflectContext* context);
        static void GetRequiredServices(AZ::ComponentDescriptor::DependencyArrayType& services);

        void Activate() override;
        void Deactivate() override;

        const ScriptAsset& GetScriptAsset() const;
        void SetScriptAsset(const ScriptAsset& asset);

    private:
        ScriptAsset m_scriptAsset;
        ScriptInstanceHandle m_instanceHandle;
    };
}
