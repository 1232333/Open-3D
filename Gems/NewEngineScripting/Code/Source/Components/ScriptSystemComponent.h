#pragma once

#include <AzCore/Component/Component.h>
#include <AzCore/Component/TickBus.h>
#include <NewEngine/Scripting/ScriptApiRegistry.h>
#include <NewEngine/Scripting/ScriptInstanceRegistry.h>
#include <NewEngine/Scripting/ScriptRuntimeManager.h>
#include <NewEngine/Scripting/ScriptSystemRequestBus.h>

namespace NewEngine::Scripting
{
    class ScriptSystemComponent final
        : public AZ::Component
        , private AZ::TickBus::Handler
        , private ScriptSystemRequestBus::Handler
    {
    public:
        AZ_COMPONENT(ScriptSystemComponent, "{A21B3E5D-46F1-4D89-9C2A-1E0B4C6D8F10}");

        static void Reflect(AZ::ReflectContext* context);
        static void GetProvidedServices(AZ::ComponentDescriptor::DependencyArrayType& services);
        static void GetIncompatibleServices(AZ::ComponentDescriptor::DependencyArrayType& services);

        void Activate() override;
        void Deactivate() override;
        int GetTickOrder() override;
        void OnTick(float deltaTime, AZ::ScriptTimePoint time) override;

        ScriptResult LoadAndActivate(const ScriptAsset& asset, AZ::EntityId owner, ScriptInstanceHandle& outHandle) override;
        void DeactivateAndUnload(const ScriptAsset& asset, ScriptInstanceHandle handle) override;

        ScriptInstanceRegistry& GetInstanceRegistry();
        ScriptRuntimeManager& GetRuntimeManager();
        ScriptApiRegistry& GetApiRegistry();
        void SetPaused(bool paused);

    private:
        ScriptInstanceRegistry m_instanceRegistry;
        ScriptRuntimeManager m_runtimeManager;
        ScriptApiRegistry m_apiRegistry;
        float m_fixedTimeStep = 1.0f / 60.0f;
        float m_fixedTimeAccumulator = 0.0f;
        double m_gameTime = 0.0;
        bool m_paused = false;
        bool m_runtimeReady = false;
        bool m_apiReflected = false;
    };
}
