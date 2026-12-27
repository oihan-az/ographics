#ifndef OMEGA_SHADOW_CHANGE_JOURNAL_HPP
#define OMEGA_SHADOW_CHANGE_JOURNAL_HPP

#include <omega_ecs/entity/entity.hpp>
#include <omega_shadows/shadows/atlas/shadow_atlas_manager.hpp>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <vector>

namespace omega
{

enum class ShadowMapType : uint8_t;

enum class ShadowChangeKind : uint8_t
{
    LightUpdated,
    LightRemoved,
    PageCreated,
    PageRemoved
};

struct ShadowChange
{
    uint64_t sequence = 0;
    ShadowChangeKind kind = ShadowChangeKind::LightUpdated;
    ShadowMapType light_type = static_cast<ShadowMapType>(0);
    Entity light{};
    ShadowAtlasPageHandle page{};
};

struct ShadowChangeBatch
{
    uint64_t latest_sequence = 0;
    bool requires_snapshot = false;
    std::vector<ShadowChange> changes;
};

class ShadowChangeJournal
{
  public:
    uint64_t latest_sequence() const { return m_latest_sequence; }
    uint64_t pruned_through() const { return m_pruned_through; }

    void record_light_updated(ShadowMapType type, Entity light);
    void record_light_removed(ShadowMapType type, Entity light);
    void record_page_created(ShadowAtlasPageHandle page);
    void record_page_removed(ShadowAtlasPageHandle page);

    ShadowChangeBatch changes_since(uint64_t cursor) const;
    void prune_through(uint64_t sequence);

    size_t pending_count() const { return m_changes.size(); }

  private:
    void append(ShadowChange change);

    uint64_t m_latest_sequence = 1;
    uint64_t m_pruned_through = 0;
    std::deque<ShadowChange> m_changes;
};

} // namespace omega

#endif // OMEGA_SHADOW_CHANGE_JOURNAL_HPP
