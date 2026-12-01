#include <NewEngine/Scripting/CSharpScriptRuntime.h>

#include <AzCore/Component/ComponentApplicationBus.h>
#include <AzCore/Component/Entity.h>
#include <AzCore/Component/TickBus.h>

#include <algorithm>
#include <cstring>

namespace NewEngine::Scripting
{
    namespace
    {
        float GetNativeDeltaTime()
        {
            float deltaTime = 0.0f;
            AZ::TickRequestBus::BroadcastResult(deltaTime, &AZ::TickRequests::GetTickDeltaTime);
            return deltaTime;
        }

        int IsNativeEntityActive(AZ::u64 entityId)
        {
            AZ::Entity* entity = nullptr;
            AZ::ComponentApplicationBus::BroadcastResult(
                entity, &AZ::ComponentApplicationRequests::FindEntity, AZ::EntityId(entityId));
            return entity && entity->GetState() == AZ::Entity::State::Active ? 1 : 0;
        }

        AZ::u32 GetNativeEntityName(AZ::u64 entityId, char* buffer, AZ::u32 capacity)
        {
            if (!buffer || capacity == 0)
            {
                return 0;
            }

            AZ::Entity* entity = nullptr;
            AZ::ComponentApplicationBus::BroadcastResult(
                entity, &AZ::ComponentApplicationRequests::FindEntity, AZ::EntityId(entityId));
            const AZStd::string emptyName;
            const AZStd::string& name = entity ? entity->GetName() : emptyName;
            const size_t copyLength = std::min(name.size(), static_cast<size_t>(capacity - 1));
            if (copyLength > 0)
            {
                std::memcpy(buffer, name.data(), copyLength);
            }
            buffer[copyLength] = '\0';
            return static_cast<AZ::u32>(copyLength);
        }

        const NativeApiV1 g_nativeApiV1
        {
            1,
            &GetNativeDeltaTime,
            &IsNativeEntityActive,
            &GetNativeEntityName
        };
    }

    ScriptLanguage CSharpScriptRuntime::GetLanguage() const
    {
        return ScriptLanguage::CSharp;
    }

    ScriptResult CSharpScriptRuntime::Initialize()
    {
        m_initialized = true;
        return ScriptResult::Success();
    }

    void CSharpScriptRuntime::Shutdown()
    {
        for (auto& entry : m_instances)
        {
            Instance& instance = entry.second;
            if (!instance.m_module)
            {
                continue;
            }
            if (instance.m_active && instance.m_module->m_deactivate)
            {
                instance.m_module->m_deactivate(instance.m_managedToken);
            }
            if (instance.m_module->m_destroy)
            {
                instance.m_module->m_destroy(instance.m_managedToken);
            }
        }
        m_instances.clear();
        m_modules.clear();
        m_initialized = false;
        ++m_generation;
        if (m_generation == 0)
        {
            m_generation = 1;
        }
    }

    ScriptResult CSharpScriptRuntime::Load(const ScriptAsset& asset)
    {
        if (!m_initialized)
        {
            return ScriptResult::Failure("C# runtime is not initialized.");
        }
        if (asset.m_language != ScriptLanguage::CSharp || asset.m_assetPath.empty())
        {
            return ScriptResult::Failure("C# script requires a compiled NativeAOT library path.");
        }
        if (m_modules.find(std::string(asset.m_assetPath.c_str(), asset.m_assetPath.size())) != m_modules.end())
        {
            return ScriptResult::Success();
        }

        Module module;
        module.m_library = AZ::DynamicModuleHandle::Create(asset.m_assetPath.c_str(), false);
        if (!module.m_library || !module.m_library->Load(AZ::DynamicModuleHandle::LoadFlags::None))
        {
            return ScriptResult::Failure(AZStd::string::format(
                "Unable to load C# NativeAOT module: %s", asset.m_assetPath.c_str()));
        }

        module.m_create = module.m_library->GetFunction<CreateFunction>("NewEngineScript_Create");
        module.m_start = module.m_library->GetFunction<InstanceFunction>("NewEngineScript_Start");
        module.m_activate = module.m_library->GetFunction<InstanceFunction>("NewEngineScript_Activate");
        module.m_deactivate = module.m_library->GetFunction<InstanceFunction>("NewEngineScript_Deactivate");
        module.m_destroy = module.m_library->GetFunction<InstanceFunction>("NewEngineScript_Destroy");
        module.m_update = module.m_library->GetFunction<UpdateFunction>("NewEngineScript_Update");
        module.m_fixedUpdate = module.m_library->GetFunction<UpdateFunction>("NewEngineScript_FixedUpdate");

        if (!module.m_create || !module.m_start || !module.m_activate || !module.m_deactivate
            || !module.m_destroy || !module.m_update || !module.m_fixedUpdate)
        {
            return ScriptResult::Failure(
                "C# NativeAOT module is missing one or more NewEngineScript_* ABI exports.");
        }

        m_modules.emplace(std::string(asset.m_assetPath.c_str(), asset.m_assetPath.size()), std::move(module));
        return ScriptResult::Success();
    }

    ScriptResult CSharpScriptRuntime::Unload(const ScriptAsset& asset)
    {
        if (!m_initialized)
        {
            return ScriptResult::Failure("C# runtime is not initialized.");
        }
        const auto moduleIt = m_modules.find(std::string(asset.m_assetPath.c_str(), asset.m_assetPath.size()));
        if (moduleIt == m_modules.end())
        {
            return ScriptResult::Success();
        }
        for (const auto& entry : m_instances)
        {
            if (entry.second.m_module == &moduleIt->second)
            {
                return ScriptResult::Failure("Cannot unload a C# module while instances are still alive.");
            }
        }
        m_modules.erase(moduleIt);
        return ScriptResult::Success();
    }

    ScriptResult CSharpScriptRuntime::CreateInstance(
        const ScriptAsset& asset, AZ::EntityId owner, ScriptInstanceHandle& outHandle)
    {
        outHandle.Reset();
        if (!m_initialized)
        {
            return ScriptResult::Failure("C# runtime is not initialized.");
        }
        auto moduleIt = m_modules.find(std::string(asset.m_assetPath.c_str(), asset.m_assetPath.size()));
        if (moduleIt == m_modules.end())
        {
            return ScriptResult::Failure("C# NativeAOT module must be loaded before instance creation.");
        }
        if (m_nextInstanceId == 0)
        {
            return ScriptResult::Failure("C# instance identifier space is exhausted.");
        }

        const AZ::u64 managedToken = moduleIt->second.m_create(static_cast<AZ::u64>(owner), &g_nativeApiV1);
        if (managedToken == 0)
        {
            return ScriptResult::Failure("C# script Create export returned an invalid instance token.");
        }

        const AZ::u64 id = m_nextInstanceId++;
        m_instances.emplace(id, Instance{ &moduleIt->second, managedToken, false });
        outHandle.m_id = id;
        outHandle.m_generation = m_generation;
        return ScriptResult::Success();
    }

    CSharpScriptRuntime::Instance* CSharpScriptRuntime::FindInstance(ScriptInstanceHandle handle)
    {
        if (!handle.IsValid() || handle.m_generation != m_generation)
        {
            return nullptr;
        }
        const auto found = m_instances.find(handle.m_id);
        return found == m_instances.end() ? nullptr : &found->second;
    }

    ScriptResult CSharpScriptRuntime::Activate(ScriptInstanceHandle handle)
    {
        Instance* instance = FindInstance(handle);
        if (!instance || !instance->m_module || !instance->m_module->m_activate)
        {
            return ScriptResult::Failure("C# instance handle is invalid or expired.");
        }
        if (!instance->m_started)
        {
            if (instance->m_module->m_start(instance->m_managedToken) == 0)
            {
                return ScriptResult::Failure("C# OnStart callback failed.");
            }
            instance->m_started = true;
        }
        if (instance->m_module->m_activate(instance->m_managedToken) == 0)
        {
            return ScriptResult::Failure("C# OnActivate callback failed.");
        }
        instance->m_active = true;
        return ScriptResult::Success();
    }

    void CSharpScriptRuntime::Deactivate(ScriptInstanceHandle handle)
    {
        if (Instance* instance = FindInstance(handle))
        {
            if (instance->m_active && instance->m_module && instance->m_module->m_deactivate)
            {
                instance->m_module->m_deactivate(instance->m_managedToken);
                instance->m_active = false;
            }
        }
    }

    void CSharpScriptRuntime::DestroyInstance(ScriptInstanceHandle handle)
    {
        if (Instance* instance = FindInstance(handle))
        {
            if (instance->m_module)
            {
                if (instance->m_active && instance->m_module->m_deactivate)
                {
                    instance->m_module->m_deactivate(instance->m_managedToken);
                }
                if (instance->m_module->m_destroy)
                {
                    instance->m_module->m_destroy(instance->m_managedToken);
                }
            }
            m_instances.erase(handle.m_id);
        }
    }

    void CSharpScriptRuntime::Update(const ScriptContext& context)
    {
        for (auto& entry : m_instances)
        {
            Instance& instance = entry.second;
            if (instance.m_active && instance.m_module && instance.m_module->m_update)
            {
                instance.m_module->m_update(instance.m_managedToken, context.m_deltaTime, context.m_gameTime);
            }
        }
    }

    void CSharpScriptRuntime::FixedUpdate(const ScriptContext& context)
    {
        for (auto& entry : m_instances)
        {
            Instance& instance = entry.second;
            if (instance.m_active && instance.m_module && instance.m_module->m_fixedUpdate)
            {
                instance.m_module->m_fixedUpdate(instance.m_managedToken, context.m_fixedDeltaTime, context.m_gameTime);
            }
        }
    }
}
