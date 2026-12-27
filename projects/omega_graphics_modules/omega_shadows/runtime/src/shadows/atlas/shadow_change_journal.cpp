#include <omega_shadows/shadows/atlas/shadow_change_journal.hpp>

#include <limits>
#include <stdexcept>

namespace omega
{

void ShadowChangeJournal::append(ShadowChange change)
{
    if (m_latest_sequence == std::numeric_limits<uint64_t>::max())
        throw std::overflow_error("Shadow change sequence exhausted");

    change.sequence = m_latest_sequence + 1;
    m_changes.push_back(change);
    m_latest_sequence = change.sequence;
}

void ShadowChangeJournal::record_light_updated(ShadowMapType type, Entity light)
{
    ShadowChange change{};
    change.kind = ShadowChangeKind::LightUpdated;
    change.light_type = type;
    change.light = light;
    append(change);
}

void ShadowChangeJournal::record_light_removed(ShadowMapType type, Entity light)
{
    ShadowChange change{};
    change.kind = ShadowChangeKind::LightRemoved;
    change.light_type = type;
    change.light = light;
    append(change);
}

void ShadowChangeJournal::record_page_created(ShadowAtlasPageHandle page)
{
    ShadowChange change{};
    change.kind = ShadowChangeKind::PageCreated;
    change.page = page;
    append(change);
}

void ShadowChangeJournal::record_page_removed(ShadowAtlasPageHandle page)
{
    ShadowChange change{};
    change.kind = ShadowChangeKind::PageRemoved;
    change.page = page;
    append(change);
}

ShadowChangeBatch ShadowChangeJournal::changes_since(uint64_t cursor) const
{
    ShadowChangeBatch result{};
    result.latest_sequence = m_latest_sequence;

    if (cursor < m_pruned_through || cursor > m_latest_sequence)
    {
        result.requires_snapshot = true;
        return result;
    }

    for (const ShadowChange& change : m_changes)
    {
        if (change.sequence > cursor)
            result.changes.push_back(change);
    }

    return result;
}

void ShadowChangeJournal::prune_through(uint64_t sequence)
{
    if (sequence > m_latest_sequence)
        throw std::out_of_range("Cannot prune shadow changes from the future");

    if (sequence <= m_pruned_through)
        return;

    while (!m_changes.empty() && m_changes.front().sequence <= sequence)
        m_changes.pop_front();

    m_pruned_through = sequence;
}

} // namespace omega
