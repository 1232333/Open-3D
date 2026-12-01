#include <NewEngine/Scripting/LuaScriptRuntime.h>

#include <AzCore/Component/ComponentApplicationBus.h>
#include <AzCore/IO/FileIO.h>
#include <AzCore/IO/GenericStreams.h>

namespace NewEngine::Scripting
{
    ScriptLanguage LuaScriptRuntime::GetLanguage() const
    {
        return ScriptLanguage::Lua;
    }

    ScriptResult LuaScriptRuntime::Initialize()
    {
        if (m_initialized)
        {
            return ScriptResult::Success();
        }

        AZ::ComponentApplicationBus::BroadcastResult(
            m_behaviorContext, &AZ::ComponentApplicationRequests::GetBehaviorContext);
        if (!m_behaviorContext)
        {
            return ScriptResult::Failure("O3DE BehaviorContext is unavailable; Lua bindings cannot be installed.");
        }

        m_initialized = true;
        return ScriptResult::Success();
    }

    void LuaScriptRuntime::Shutdown()
    {
        for (auto& entry : m_instances)
        {
            if (entry.second.m_context)
            {
                ExecuteCallback(entry.second, "OnDestroy");
            }
        }
        m_instances.clear();
        m_loadedScripts.clear();
        m_behaviorContext = nullptr;
        m_initialized = false;
    }

    ScriptResult LuaScriptRuntime::Load(const ScriptAsset& asset)
    {
        if (!m_initialized)
        {
            return ScriptResult::Failure("Lua runtime is not initialized.");
        }
        if (asset.m_language != ScriptLanguage::Lua || asset.m_assetPath.empty())
        {
            return ScriptResult::Failure("Lua asset has an invalid language or empty path.");
        }

        AZ::IO::FileIOBase* fileIO = AZ::IO::FileIOBase::GetInstance();
        if (!fileIO)
        {
            return ScriptResult::Failure("O3DE FileIO is unavailable.");
        }

        AZ::IO::HandleType fileHandle = AZ::IO::InvalidHandle;
        if (!fileIO->Open(asset.m_assetPath.c_str(), AZ::IO::OpenMode::ModeRead, fileHandle))
        {
            return ScriptResult::Failure(AZStd::string::format(
                "Unable to open Lua script asset: %s", asset.m_assetPath.c_str()));
        }

        AZ::u64 fileSize = 0;
        if (!fileIO->Size(fileHandle, fileSize) || fileSize > 16 * 1024 * 1024)
        {
            fileIO->Close(fileHandle);
            return ScriptResult::Failure("Lua script asset size is invalid or exceeds the 16 MiB safety limit.");
        }

        std::string source(static_cast<size_t>(fileSize), '\0');
        const bool readSucceeded = fileSize == 0
            || static_cast<bool>(fileIO->Read(fileHandle, source.data(), fileSize, true));
        fileIO->Close(fileHandle);

        if (!readSucceeded)
        {
            return ScriptResult::Failure(AZStd::string::format(
                "Unable to read Lua script asset: %s", asset.m_assetPath.c_str()));
        }

        m_loadedScripts[std::string(asset.m_assetPath.c_str(), asset.m_assetPath.size())] = std::move(source);
        return ScriptResult::Success();
    }

    ScriptResult LuaScriptRuntime::Unload(const ScriptAsset& asset)
    {
        if (!m_initialized)
        {
            return ScriptResult::Failure("Lua runtime is not initialized.");
        }

        for (const auto& entry : m_instances)
        {
            (void)entry;
            // Instances own their already-compiled VM state. Removing the source
            // cache is safe; existing instances continue until explicitly destroyed.
        }
        m_loadedScripts.erase(std::string(asset.m_assetPath.c_str(), asset.m_assetPath.size()));
        return ScriptResult::Success();
    }

    ScriptResult LuaScriptRuntime::CreateInstance(
        const ScriptAsset& asset, AZ::EntityId owner, ScriptInstanceHandle& outHandle)
    {
        outHandle.Reset();
        if (!m_initialized)
        {
            return ScriptResult::Failure("Lua runtime is not initialized.");
        }

        const auto sourceIt = m_loadedScripts.find(std::string(asset.m_assetPath.c_str(), asset.m_assetPath.size()));
        if (sourceIt == m_loadedScripts.end())
        {
            return ScriptResult::Failure("Lua script must be loaded before an instance is created.");
        }
        if (m_nextInstanceId == 0)
        {
            return ScriptResult::Failure("Lua instance identifier space is exhausted.");
        }

        Instance instance;
        instance.m_context = std::make_unique<AZ::ScriptContext>();
        instance.m_owner = owner;
        instance.m_context->BindTo(m_behaviorContext);

        const std::string debugName(asset.m_assetPath.c_str(), asset.m_assetPath.size());
        if (!instance.m_context->Execute(
            sourceIt->second.c_str(), debugName.c_str(), sourceIt->second.size()))
        {
            return ScriptResult::Failure(AZStd::string::format(
                "Lua script compilation/execution failed: %s", asset.m_assetPath.c_str()));
        }

        const AZ::u64 id = m_nextInstanceId++;
        m_instances.emplace(id, std::move(instance));
        outHandle.m_id = id;
        outHandle.m_generation = m_generation;
        ExecuteCallback(m_instances.at(id), "OnCreate");
        return ScriptResult::Success();
    }

    LuaScriptRuntime::Instance* LuaScriptRuntime::FindInstance(ScriptInstanceHandle handle)
    {
        if (!handle.IsValid() || handle.m_generation != m_generation)
        {
            return nullptr;
        }
        const auto found = m_instances.find(handle.m_id);
        return found == m_instances.end() ? nullptr : &found->second;
    }

    bool LuaScriptRuntime::ExecuteCallback(
        Instance& instance, const char* callback, const ScriptContext* frameContext)
    {
        if (!instance.m_context)
        {
            return false;
        }

        instance.m_context->AddReplaceGlobal("owner_entity_id", instance.m_owner);
        if (frameContext)
        {
            instance.m_context->AddReplaceGlobal("delta_time", frameContext->m_deltaTime);
            instance.m_context->AddReplaceGlobal("fixed_delta_time", frameContext->m_fixedDeltaTime);
            instance.m_context->AddReplaceGlobal("game_time", frameContext->m_gameTime);
        }

        const AZStd::string code = AZStd::string::format(
            "if type(%s) == 'function' then %s() end", callback, callback);
        return instance.m_context->Execute(code.c_str(), "NewEngine lifecycle callback", code.size());
    }

    ScriptResult LuaScriptRuntime::Activate(ScriptInstanceHandle handle)
    {
        Instance* instance = FindInstance(handle);
        if (!instance)
        {
            return ScriptResult::Failure("Lua instance handle is invalid or expired.");
        }
        if (!instance->m_started)
        {
            if (!ExecuteCallback(*instance, "OnStart"))
            {
                return ScriptResult::Failure("Lua OnStart callback failed.");
            }
            instance->m_started = true;
        }
        if (!ExecuteCallback(*instance, "OnActivate"))
        {
            return ScriptResult::Failure("Lua OnActivate callback failed.");
        }
        instance->m_active = true;
        return ScriptResult::Success();
    }

    void LuaScriptRuntime::Deactivate(ScriptInstanceHandle handle)
    {
        if (Instance* instance = FindInstance(handle))
        {
            if (instance->m_active)
            {
                ExecuteCallback(*instance, "OnDeactivate");
                instance->m_active = false;
            }
        }
    }

    void LuaScriptRuntime::DestroyInstance(ScriptInstanceHandle handle)
    {
        Instance* instance = FindInstance(handle);
        if (!instance)
        {
            return;
        }
        if (instance->m_active)
        {
            ExecuteCallback(*instance, "OnDeactivate");
        }
        ExecuteCallback(*instance, "OnDestroy");
        m_instances.erase(handle.m_id);
    }

    void LuaScriptRuntime::Update(const ScriptContext& context)
    {
        for (auto& entry : m_instances)
        {
            Instance& instance = entry.second;
            if (instance.m_active)
            {
                ExecuteCallback(instance, "OnUpdate", &context);
            }
        }
    }

    void LuaScriptRuntime::FixedUpdate(const ScriptContext& context)
    {
        for (auto& entry : m_instances)
        {
            Instance& instance = entry.second;
            if (instance.m_active)
            {
                ExecuteCallback(instance, "OnFixedUpdate", &context);
            }
        }
    }
}
