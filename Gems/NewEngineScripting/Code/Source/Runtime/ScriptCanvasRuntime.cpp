#include <NewEngine/Scripting/ScriptCanvasRuntime.h>

#include <AzCore/Asset/AssetManager.h>

namespace NewEngine::Scripting
{
    ScriptLanguage ScriptCanvasRuntime::GetLanguage() const
    {
        return ScriptLanguage::Blueprint;
    }

    ScriptResult ScriptCanvasRuntime::Initialize()
    {
        m_initialized = true;
        return ScriptResult::Success();
    }

    void ScriptCanvasRuntime::Shutdown()
    {
        for (auto& entry : m_instances)
        {
            if (entry.second.m_executor)
            {
                entry.second.m_executor->StopAndClearExecutable();
            }
        }
        m_instances.clear();
        m_loadedAssets.clear();
        m_initialized = false;
        ++m_generation;
        if (m_generation == 0)
        {
            m_generation = 1;
        }
    }

    ScriptResult ScriptCanvasRuntime::Load(const ScriptAsset& asset)
    {
        if (!m_initialized)
        {
            return ScriptResult::Failure("Script Canvas runtime is not initialized.");
        }
        if (asset.m_language != ScriptLanguage::Blueprint || asset.m_assetPath.empty() || !asset.m_assetId.IsValid())
        {
            return ScriptResult::Failure("Blueprint asset requires a valid compiled Script Canvas AssetId.");
        }
        if (!AZ::Data::AssetManager::IsReady())
        {
            return ScriptResult::Failure("O3DE AssetManager is not ready.");
        }

        ScriptCanvas::RuntimeAssetPtr runtimeAsset =
            AZ::Data::AssetManager::Instance().GetAsset<ScriptCanvas::RuntimeAsset>(
                asset.m_assetId, AZ::Data::AssetLoadBehavior::PreLoad);
        runtimeAsset.BlockUntilLoadComplete();
        if (!runtimeAsset.IsReady())
        {
            return ScriptResult::Failure("Compiled Script Canvas asset failed to load.");
        }

        m_loadedAssets[std::string(asset.m_assetPath.c_str(), asset.m_assetPath.size())] = runtimeAsset;
        return ScriptResult::Success();
    }

    ScriptResult ScriptCanvasRuntime::Unload(const ScriptAsset& asset)
    {
        if (!m_initialized)
        {
            return ScriptResult::Failure("Script Canvas runtime is not initialized.");
        }
        for (const auto& entry : m_instances)
        {
            (void)entry;
            // Executors retain their own RuntimeDataOverrides asset reference.
        }
        m_loadedAssets.erase(std::string(asset.m_assetPath.c_str(), asset.m_assetPath.size()));
        return ScriptResult::Success();
    }

    ScriptResult ScriptCanvasRuntime::CreateInstance(
        const ScriptAsset& asset, AZ::EntityId owner, ScriptInstanceHandle& outHandle)
    {
        outHandle.Reset();
        if (!m_initialized)
        {
            return ScriptResult::Failure("Script Canvas runtime is not initialized.");
        }
        const auto assetIt = m_loadedAssets.find(std::string(asset.m_assetPath.c_str(), asset.m_assetPath.size()));
        if (assetIt == m_loadedAssets.end() || !assetIt->second.IsReady())
        {
            return ScriptResult::Failure("Compiled Script Canvas asset must be loaded before instance creation.");
        }
        if (m_nextInstanceId == 0)
        {
            return ScriptResult::Failure("Blueprint instance identifier space is exhausted.");
        }

        ScriptCanvas::RuntimeDataOverrides overrides;
        overrides.m_runtimeAsset = assetIt->second;

        Instance instance;
        instance.m_owner = owner;
        instance.m_executor = std::make_unique<ScriptCanvas::Executor>();
        instance.m_executor->SetRuntimeOverrides(overrides);
        instance.m_executor->SetUserData(ScriptCanvas::ExecutionUserData(owner));
        instance.m_executor->Initialize();
        if (!instance.m_executor->IsExecutable())
        {
            return ScriptResult::Failure("Script Canvas Executor could not initialize the compiled graph.");
        }

        const AZ::u64 id = m_nextInstanceId++;
        m_instances.emplace(id, std::move(instance));
        outHandle.m_id = id;
        outHandle.m_generation = m_generation;
        return ScriptResult::Success();
    }

    ScriptCanvasRuntime::Instance* ScriptCanvasRuntime::FindInstance(ScriptInstanceHandle handle)
    {
        if (!handle.IsValid() || handle.m_generation != m_generation)
        {
            return nullptr;
        }
        const auto found = m_instances.find(handle.m_id);
        return found == m_instances.end() ? nullptr : &found->second;
    }

    ScriptResult ScriptCanvasRuntime::Activate(ScriptInstanceHandle handle)
    {
        Instance* instance = FindInstance(handle);
        if (!instance || !instance->m_executor)
        {
            return ScriptResult::Failure("Blueprint instance handle is invalid or expired.");
        }
        instance->m_executor->Execute();
        instance->m_active = true;
        return ScriptResult::Success();
    }

    void ScriptCanvasRuntime::Deactivate(ScriptInstanceHandle handle)
    {
        if (Instance* instance = FindInstance(handle))
        {
            if (instance->m_executor && instance->m_active)
            {
                instance->m_executor->StopAndKeepExecutable();
                instance->m_active = false;
            }
        }
    }

    void ScriptCanvasRuntime::DestroyInstance(ScriptInstanceHandle handle)
    {
        if (Instance* instance = FindInstance(handle))
        {
            if (instance->m_executor)
            {
                instance->m_executor->StopAndClearExecutable();
            }
            m_instances.erase(handle.m_id);
        }
    }

    void ScriptCanvasRuntime::Update(const ScriptContext&)
    {
        // Script Canvas owns its event-driven and latent execution scheduling.
    }

    void ScriptCanvasRuntime::FixedUpdate(const ScriptContext&)
    {
        // Physics/time nodes are driven through O3DE buses and Script Canvas latent nodes.
    }
}
