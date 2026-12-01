#pragma once

#include <AzCore/RTTI/BehaviorContext.h>
#include <AzCore/std/string/string.h>
#include <AzCore/std/string/string_view.h>

namespace NewEngine::Scripting
{
    struct ApiVersion
    {
        AZ::u16 m_major = 1;
        AZ::u16 m_minor = 0;
        AZ::u16 m_patch = 0;
    };

    class IScriptApiModule
    {
    public:
        virtual ~IScriptApiModule() = default;

        virtual AZStd::string_view GetModuleName() const = 0;
        virtual ApiVersion GetApiVersion() const = 0;
        virtual bool Initialize() = 0;
        virtual void RegisterBindings(AZ::BehaviorContext& behaviorContext) = 0;
        virtual void Shutdown() = 0;
    };
}
