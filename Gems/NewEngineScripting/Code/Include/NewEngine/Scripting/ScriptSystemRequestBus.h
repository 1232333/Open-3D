#pragma once

#include <NewEngine/Scripting/ScriptTypes.h>

#include <AzCore/EBus/EBus.h>

namespace NewEngine::Scripting
{
    class ScriptSystemRequests
        : public AZ::EBusTraits
    {
    public:
        virtual ~ScriptSystemRequests() = default;

        virtual ScriptResult LoadAndActivate(
            const ScriptAsset& asset, AZ::EntityId owner, ScriptInstanceHandle& outHandle) = 0;
        virtual void DeactivateAndUnload(const ScriptAsset& asset, ScriptInstanceHandle handle) = 0;
    };

    using ScriptSystemRequestBus = AZ::EBus<ScriptSystemRequests>;
}
