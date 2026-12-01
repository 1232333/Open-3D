#pragma once

#include <AzCore/base.h>
#include <AzCore/Component/EntityId.h>
#include <AzCore/Asset/AssetCommon.h>
#include <AzCore/Math/Uuid.h>
#include <AzCore/Memory/SystemAllocator.h>
#include <AzCore/std/string/string.h>
#include <cstdint>

namespace NewEngine::Scripting
{
    enum class ScriptLanguage : AZ::u8
    {
        Lua,
        CSharp,
        Blueprint
    };

    enum class ScriptRuntimeState : AZ::u8
    {
        Unloaded,
        Loaded,
        Created,
        Active,
        Failed
    };

    // Stable, generation-checked identity for one script instance.
    // A recycled numeric id must always receive a new generation.
    struct ScriptInstanceHandle
    {
        AZ::u64 m_id = 0;
        AZ::u64 m_generation = 0;

        bool IsValid() const
        {
            return m_id != 0 && m_generation != 0;
        }


        void Reset()
        {
            m_id = 0;
            m_generation = 0;
        }
    };

    struct ScriptAsset
    {
        AZ_TYPE_INFO(ScriptAsset, "{4D2D5E77-0A2B-4C1F-9B6A-7D3E5F8A1C20}");
        AZ_CLASS_ALLOCATOR(ScriptAsset, AZ::SystemAllocator);

        AZStd::string m_assetPath;
        AZ::Data::AssetId m_assetId;
        ScriptLanguage m_language = ScriptLanguage::Lua;
    };

    struct ScriptContext
    {
        AZ::EntityId m_ownerEntity;
        float m_deltaTime = 0.0f;
        float m_fixedDeltaTime = 0.0f;
        double m_gameTime = 0.0;
        bool m_isPaused = false;
    };

    struct ScriptResult
    {
        bool m_success = true;
        AZStd::string m_message;

        static ScriptResult Success()
        {
            return {};
        }

        static ScriptResult Failure(const AZStd::string& message)
        {
            ScriptResult result;
            result.m_success = false;
            result.m_message = message;
            return result;
        }
    };
}

AZ_TYPE_INFO_SPECIALIZE(NewEngine::Scripting::ScriptLanguage, "{2F7A5E91-3C4D-4A6B-8E10-9F2C7D5B1A30}");
