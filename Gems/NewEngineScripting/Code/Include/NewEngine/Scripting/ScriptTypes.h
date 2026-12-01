#pragma once

#include <AzCore/Component/EntityId.h>
#include <AzCore/Math/Uuid.h>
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

    struct ScriptAsset
    {
        AZStd::string m_assetPath;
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
