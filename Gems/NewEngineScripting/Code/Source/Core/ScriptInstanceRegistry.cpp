#include <NewEngine/Scripting/ScriptInstanceRegistry.h>

namespace NewEngine::Scripting
{
    ScriptInstanceHandle ScriptInstanceRegistry::Create(AZ::EntityId ownerEntity)
    {
        AZStd::lock_guard<AZStd::mutex> lock(m_mutex);

        if (m_nextId == 0)
        {
            return {};
        }

        const AZ::u64 id = m_nextId++;
        Entry& entry = m_entries[id];
        if (entry.m_generation == 0)
        {
            entry.m_generation = 1;
        }
        entry.m_ownerEntity = ownerEntity;
        entry.m_alive = true;
        ++m_aliveCount;

        return ScriptInstanceHandle{ id, entry.m_generation };
    }

    bool ScriptInstanceRegistry::IsAlive(ScriptInstanceHandle handle) const
    {
        AZStd::lock_guard<AZStd::mutex> lock(m_mutex);
        const auto found = m_entries.find(handle.m_id);
        return handle.IsValid()
            && found != m_entries.end()
            && found->second.m_alive
            && found->second.m_generation == handle.m_generation;
    }

    bool ScriptInstanceRegistry::TryGetOwner(ScriptInstanceHandle handle, AZ::EntityId& outOwner) const
    {
        AZStd::lock_guard<AZStd::mutex> lock(m_mutex);
        const auto found = m_entries.find(handle.m_id);
        if (!handle.IsValid() || found == m_entries.end()
            || !found->second.m_alive || found->second.m_generation != handle.m_generation)
        {
            return false;
        }

        outOwner = found->second.m_ownerEntity;
        return true;
    }

    bool ScriptInstanceRegistry::Destroy(ScriptInstanceHandle handle)
    {
        AZStd::lock_guard<AZStd::mutex> lock(m_mutex);
        const auto found = m_entries.find(handle.m_id);
        if (!handle.IsValid() || found == m_entries.end()
            || !found->second.m_alive || found->second.m_generation != handle.m_generation)
        {
            return false;
        }

        found->second.m_alive = false;
        found->second.m_ownerEntity = AZ::EntityId{};
        ++found->second.m_generation;
        if (found->second.m_generation == 0)
        {
            found->second.m_generation = 1;
        }
        --m_aliveCount;
        return true;
    }

    void ScriptInstanceRegistry::Clear()
    {
        AZStd::lock_guard<AZStd::mutex> lock(m_mutex);
        for (auto& pair : m_entries)
        {
            if (pair.second.m_alive)
            {
                pair.second.m_alive = false;
                pair.second.m_ownerEntity = AZ::EntityId{};
                ++pair.second.m_generation;
                if (pair.second.m_generation == 0)
                {
                    pair.second.m_generation = 1;
                }
            }
        }
        m_aliveCount = 0;
    }

    AZ::u32 ScriptInstanceRegistry::GetInstanceCount() const
    {
        AZStd::lock_guard<AZStd::mutex> lock(m_mutex);
        return m_aliveCount;
    }
}
