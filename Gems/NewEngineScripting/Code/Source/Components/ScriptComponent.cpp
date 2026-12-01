#include <NewEngine/Scripting/ScriptComponent.h>
#include <NewEngine/Scripting/ScriptSystemRequestBus.h>

#include <AzCore/Debug/Trace.h>
#include <AzCore/Serialization/EditContext.h>
#include <AzCore/Serialization/SerializeContext.h>

namespace NewEngine::Scripting
{
    void ScriptComponent::Reflect(AZ::ReflectContext* context)
    {
        if (auto* serializeContext = azrtti_cast<AZ::SerializeContext*>(context))
        {
            serializeContext->Enum<ScriptLanguage>()
                ->Value("Lua", ScriptLanguage::Lua)
                ->Value("CSharp", ScriptLanguage::CSharp)
                ->Value("Blueprint", ScriptLanguage::Blueprint);

            serializeContext->Class<ScriptAsset>()
                ->Version(1)
                ->Field("AssetPath", &ScriptAsset::m_assetPath)
                ->Field("AssetId", &ScriptAsset::m_assetId)
                ->Field("Language", &ScriptAsset::m_language);

            serializeContext->Class<ScriptComponent, AZ::Component>()
                ->Version(1)
                ->Field("ScriptAsset", &ScriptComponent::m_scriptAsset);

            if (AZ::EditContext* editContext = serializeContext->GetEditContext())
            {
                editContext->Class<ScriptAsset>("NewEngine Script Asset", "Script asset and runtime language")
                    ->DataElement(AZ::Edit::UIHandlers::Default, &ScriptAsset::m_assetPath, "Asset Path", "Lua file, NativeAOT library, or compiled graph path")
                    ->DataElement(AZ::Edit::UIHandlers::Default, &ScriptAsset::m_assetId, "Asset ID", "Required for compiled Script Canvas graph assets")
                    ->DataElement(AZ::Edit::UIHandlers::ComboBox, &ScriptAsset::m_language, "Language", "Runtime used to execute this asset")
                    ;

                editContext->Class<ScriptComponent>("NewEngine Script", "Runs one NewEngine script on this entity")
                    ->ClassElement(AZ::Edit::ClassElements::EditorData, "")
                    ->Attribute(AZ::Edit::Attributes::Category, "Scripting")
                    ->DataElement(AZ::Edit::UIHandlers::Default, &ScriptComponent::m_scriptAsset, "Script", "Script asset to execute on this entity")
                    ;
            }
        }
    }

    void ScriptComponent::GetRequiredServices(AZ::ComponentDescriptor::DependencyArrayType& services)
    {
        services.push_back(AZ_CRC_CE("NewEngineScriptingService"));
    }

    void ScriptComponent::Activate()
    {
        if (m_scriptAsset.m_assetPath.empty())
        {
            AZ_Error("NewEngineScripting", false, "ScriptComponent has an empty script asset path.");
            return;
        }

        const ScriptResult result = [&]()
        {
            ScriptResult loadResult = ScriptResult::Failure("Script system is unavailable.");
            ScriptSystemRequestBus::BroadcastResult(
                loadResult, &ScriptSystemRequests::LoadAndActivate,
                m_scriptAsset, GetEntityId(), m_instanceHandle);
            return loadResult;
        }();

        if (!result.m_success)
        {
            AZ_Error("NewEngineScripting", false, "Failed to activate script '%s': %s",
                m_scriptAsset.m_assetPath.c_str(), result.m_message.c_str());
        }
    }

    void ScriptComponent::Deactivate()
    {
        if (m_instanceHandle.IsValid())
        {
            ScriptSystemRequestBus::Broadcast(
                &ScriptSystemRequests::DeactivateAndUnload, m_scriptAsset, m_instanceHandle);
            m_instanceHandle.Reset();
        }
    }

    const ScriptAsset& ScriptComponent::GetScriptAsset() const
    {
        return m_scriptAsset;
    }

    void ScriptComponent::SetScriptAsset(const ScriptAsset& asset)
    {
        m_scriptAsset = asset;
    }
}
