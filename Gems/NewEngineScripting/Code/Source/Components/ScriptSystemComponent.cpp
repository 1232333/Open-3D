#include "ScriptSystemComponent.h"
#include <NewEngine/Scripting/LuaScriptRuntime.h>
#include <NewEngine/Scripting/ScriptCanvasRuntime.h>
#include <NewEngine/Scripting/CSharpScriptRuntime.h>
#include <NewEngine/Scripting/CoreGameplayApiModule.h>

#include <AzCore/std/algorithm.h>
#include <memory>

#include <AzCore/Serialization/SerializeContext.h>
#include <AzCore/Debug/Trace.h>
#include <AzCore/Component/ComponentApplicationBus.h>
#include <AzCore/RTTI/BehaviorContext.h>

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
        if (!m_apiReflected)
        {
            if (m_apiRegistry.GetModuleCount() == 0)
            {
                const bool registered = m_apiRegistry.RegisterModule(std::make_unique<CoreGameplayApiModule>());
                AZ_Error("NewEngineScripting", registered, "Failed to register Core Gameplay API module.");
            }
        }

        if (!m_runtimeManager.FindRuntime(ScriptLanguage::Lua))
        {
            const bool registered = m_runtimeManager.RegisterRuntime(std::make_unique<LuaScriptRuntime>());
            AZ_Error("NewEngineScripting", registered, "Failed to register the built-in O3DE Lua runtime.");
        }
        if (!m_runtimeManager.FindRuntime(ScriptLanguage::Blueprint))
        {
            const bool registered = m_runtimeManager.RegisterRuntime(std::make_unique<ScriptCanvasRuntime>());
            AZ_Error("NewEngineScripting", registered, "Failed to register the O3DE Script Canvas runtime.");
        }

        if (!m_runtimeManager.FindRuntime(ScriptLanguage::CSharp))
        {
            const bool registered = m_runtimeManager.RegisterRuntime(std::make_unique<CSharpScriptRuntime>());
            AZ_Error("NewEngineScripting", registered, "Failed to register the C# NativeAOT runtime.");
        }

        const ScriptResult result = m_runtimeManager.InitializeAll();
        if (!result.m_success)
        {
            AZ_Error("NewEngineScripting", false,
                "Script runtime initialization failed: %s", result.m_message.c_str());
            return;
        }

        AZ::BehaviorContext* behaviorContext = nullptr;
        AZ::ComponentApplicationBus::BroadcastResult(
            behaviorContext, &AZ::ComponentApplicationRequests::GetBehaviorContext);
        if (behaviorContext && !m_apiReflected)
        {
            m_apiRegistry.ReflectAll(*behaviorContext);
            m_apiReflected = true;
        }

        m_runtimeReady = true;
        m_fixedTimeAccumulator = 0.0f;
        m_gameTime = 0.0;
        ScriptSystemRequestBus::Handler::BusConnect();
        AZ::TickBus::Handler::BusConnect();
    }

    void ScriptSystemComponent::Deactivate()
    {
        ScriptSystemRequestBus::Handler::BusDisconnect();
        AZ::TickBus::Handler::BusDisconnect();
        m_runtimeReady = false;
        m_runtimeManager.ShutdownAll();
        m_instanceRegistry.Clear();
        m_fixedTimeAccumulator = 0.0f;
    }

    int ScriptSystemComponent::GetTickOrder()
    {
        return AZ::TICK_GAME;
    }

    void ScriptSystemComponent::OnTick(float deltaTime, AZ::ScriptTimePoint)
    {
        if (!m_runtimeReady || m_paused || deltaTime <= 0.0f)
        {
            return;
        }

        // Clamp pathological frame spikes to avoid a spiral of death after stalls.
        const float safeDelta = AZStd::min(deltaTime, 0.25f);
        m_gameTime += safeDelta;

        ScriptContext frameContext;
        frameContext.m_deltaTime = safeDelta;
        frameContext.m_fixedDeltaTime = m_fixedTimeStep;
        frameContext.m_gameTime = m_gameTime;
        frameContext.m_isPaused = false;
        m_runtimeManager.UpdateAll(frameContext);

        m_fixedTimeAccumulator += safeDelta;
        constexpr int MaxFixedStepsPerFrame = 4;
        int fixedSteps = 0;
        while (m_fixedTimeAccumulator >= m_fixedTimeStep && fixedSteps < MaxFixedStepsPerFrame)
        {
            ScriptContext fixedContext = frameContext;
            fixedContext.m_deltaTime = m_fixedTimeStep;
            fixedContext.m_fixedDeltaTime = m_fixedTimeStep;
            m_runtimeManager.FixedUpdateAll(fixedContext);
            m_fixedTimeAccumulator -= m_fixedTimeStep;
            ++fixedSteps;
        }

        // Drop excess backlog rather than executing unbounded catch-up work.
        if (fixedSteps == MaxFixedStepsPerFrame && m_fixedTimeAccumulator >= m_fixedTimeStep)
        {
            m_fixedTimeAccumulator = 0.0f;
        }
    }


    ScriptResult ScriptSystemComponent::LoadAndActivate(
        const ScriptAsset& asset, AZ::EntityId owner, ScriptInstanceHandle& outHandle)
    {
        outHandle.Reset();
        if (!m_runtimeReady)
        {
            return ScriptResult::Failure("NewEngine scripting system is not ready.");
        }

        ScriptResult result = m_runtimeManager.Load(asset);
        if (!result.m_success)
        {
            return result;
        }

        result = m_runtimeManager.CreateInstance(asset, owner, outHandle);
        if (!result.m_success)
        {
            m_runtimeManager.Unload(asset);
            return result;
        }

        result = m_runtimeManager.ActivateInstance(asset.m_language, outHandle);
        if (!result.m_success)
        {
            m_runtimeManager.DestroyInstance(asset.m_language, outHandle);
            m_runtimeManager.Unload(asset);
            outHandle.Reset();
            return result;
        }
        return ScriptResult::Success();
    }

    void ScriptSystemComponent::DeactivateAndUnload(const ScriptAsset& asset, ScriptInstanceHandle handle)
    {
        if (!handle.IsValid())
        {
            return;
        }
        m_runtimeManager.DeactivateInstance(asset.m_language, handle);
        m_runtimeManager.DestroyInstance(asset.m_language, handle);
        m_runtimeManager.Unload(asset);
    }

    ScriptInstanceRegistry& ScriptSystemComponent::GetInstanceRegistry()
    {
        return m_instanceRegistry;
    }

    ScriptRuntimeManager& ScriptSystemComponent::GetRuntimeManager()
    {
        return m_runtimeManager;
    }

    ScriptApiRegistry& ScriptSystemComponent::GetApiRegistry()
    {
        return m_apiRegistry;
    }

    void ScriptSystemComponent::SetPaused(bool paused)
    {
        m_paused = paused;
        if (paused)
        {
            m_fixedTimeAccumulator = 0.0f;
        }
    }
}
