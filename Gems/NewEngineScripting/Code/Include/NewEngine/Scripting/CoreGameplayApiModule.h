#pragma once

#include <NewEngine/Scripting/IScriptApiModule.h>

namespace NewEngine::Scripting
{
    // First shared gameplay API surface exposed to Lua and Script Canvas
    // through O3DE BehaviorContext reflection.
    class CoreGameplayApiModule final
        : public IScriptApiModule
    {
    public:
        AZStd::string_view GetModuleName() const override;
        ApiVersion GetApiVersion() const override;
        bool Initialize() override;
        void RegisterBindings(AZ::BehaviorContext& behaviorContext) override;
        void Shutdown() override;

    private:
        static float GetDeltaTime();
        static bool IsEntityActive(AZ::EntityId entityId);
        static AZStd::string GetEntityName(AZ::EntityId entityId);
    };
}
