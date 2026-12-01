#pragma once

#include <NewEngine/Scripting/ScriptTypes.h>

#include <AzCore/std/containers/unordered_map.h>
#include <AzCore/std/containers/vector.h>
#include <AzCore/std/parallel/mutex.h>

namespace NewEngine::Scripting
{
    // Thread-safe registry for generation-checked script instance handles.
    // Handles are invalidated before an id can be reused.
    class ScriptInstanceRegistry final
    {
    public:
        ScriptInstanceHandle Create(AZ::EntityId ownerEntity);
        bool IsAlive(ScriptInstanceHandle handle) const;
        bool TryGetOwner(ScriptInstanceHandle handle, AZ::EntityId& outOwner) const;
        bool Destroy(ScriptInstanceHandle handle);
        void Clear();
        AZ::u32 GetInstanceCount() const;

    private:
        struct Entry
        {
            AZ::u64 m_generation = 1;
            AZ::EntityId m_ownerEntity;
            bool m_alive = false;
        };

        mutable AZStd::mutex m_mutex;
        AZStd::unordered_map<AZ::u64, Entry> m_entries;
        AZ::u64 m_nextId = 1;
        AZ::u32 m_aliveCount = 0;
    };
}
