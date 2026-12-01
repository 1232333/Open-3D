#pragma once

#include <NewEngine/Scripting/ScriptTypes.h>

namespace NewEngine::Scripting
{
    class IScriptRuntime
    {
    public:
        virtual ~IScriptRuntime() = default;

        virtual ScriptLanguage GetLanguage() const = 0;
        virtual ScriptResult Initialize() = 0;
        virtual void Shutdown() = 0;
        virtual ScriptResult Load(const ScriptAsset& asset) = 0;
        virtual ScriptResult Unload(const ScriptAsset& asset) = 0;
        virtual ScriptResult CreateInstance(const ScriptAsset& asset, AZ::EntityId owner, ScriptInstanceHandle& outHandle) = 0;
        virtual void DestroyInstance(ScriptInstanceHandle handle) = 0;
        virtual ScriptResult Activate(ScriptInstanceHandle handle) = 0;
        virtual void Deactivate(ScriptInstanceHandle handle) = 0;
        virtual void Update(const ScriptContext& context) = 0;
        virtual void FixedUpdate(const ScriptContext& context) = 0;
    };
}
