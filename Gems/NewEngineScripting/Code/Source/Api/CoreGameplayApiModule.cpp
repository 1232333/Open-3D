#include <NewEngine/Scripting/CoreGameplayApiModule.h>

#include <AzCore/Component/ComponentApplicationBus.h>
#include <AzCore/Component/Entity.h>
#include <AzCore/Component/TickBus.h>

namespace NewEngine::Scripting
{
    AZStd::string_view CoreGameplayApiModule::GetModuleName() const
    {
        return "Core";
    }

    ApiVersion CoreGameplayApiModule::GetApiVersion() const
    {
        return { 1, 0, 0 };
    }

    bool CoreGameplayApiModule::Initialize()
    {
        return true;
    }

    void CoreGameplayApiModule::RegisterBindings(AZ::BehaviorContext& behaviorContext)
    {
        behaviorContext.Method("NewEngine_GetDeltaTime", &GetDeltaTime);
        behaviorContext.Method("NewEngine_IsEntityActive", &IsEntityActive);
        behaviorContext.Method("NewEngine_GetEntityName", &GetEntityName);
    }

    void CoreGameplayApiModule::Shutdown()
    {
    }

    float CoreGameplayApiModule::GetDeltaTime()
    {
        float deltaTime = 0.0f;
        AZ::TickRequestBus::BroadcastResult(
            deltaTime, &AZ::TickRequests::GetTickDeltaTime);
        return deltaTime;
    }

    bool CoreGameplayApiModule::IsEntityActive(AZ::EntityId entityId)
    {
        AZ::Entity* entity = nullptr;
        AZ::ComponentApplicationBus::BroadcastResult(
            entity, &AZ::ComponentApplicationRequests::FindEntity, entityId);
        return entity && entity->GetState() == AZ::Entity::State::Active;
    }

    AZStd::string CoreGameplayApiModule::GetEntityName(AZ::EntityId entityId)
    {
        AZ::Entity* entity = nullptr;
        AZ::ComponentApplicationBus::BroadcastResult(
            entity, &AZ::ComponentApplicationRequests::FindEntity, entityId);
        return entity ? AZStd::string(entity->GetName()) : AZStd::string{};
    }
}
