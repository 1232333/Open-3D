#pragma once

#include <NewEngine/Scripting/IScriptApiModule.h>

#include <AzCore/std/string/string.h>
#include <AzCore/std/containers/vector.h>

namespace NewEngine::Scripting
{
    // Declarative metadata used by future plugin discovery and compatibility checks.
    struct ScriptApiModuleDescriptor
    {
        AZStd::string m_name;
        ApiVersion m_version;
        AZStd::vector<AZStd::string> m_dependencies;
        AZStd::vector<AZStd::string> m_capabilities;
        AZStd::vector<AZStd::string> m_supportedPlatforms;
        bool m_isOptional = false;
    };
}
