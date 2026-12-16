#ifndef OMEGA_SPARSE_SET_CONTAINER_TPP
#define OMEGA_SPARSE_SET_CONTAINER_TPP

namespace omega
{

template <typename T, typename TKey, typename TIndexer>
bool SparseSetContainer<T, TKey, TIndexer>::contains_key(const TKey& key) const
{
    uint32_t id = m_indexer(key);
    if (id >= m_sparse.size())
        return false;
    return m_sparse[id] != TOMBSTONE;
}

template <typename T, typename TKey, typename TIndexer>
bool SparseSetContainer<T, TKey, TIndexer>::contains(const TKey& key) const
{
    uint32_t id = m_indexer(key);
    if (id >= m_sparse.size())
        return false;

    uint32_t dense_idx = m_sparse[id];
    if (dense_idx == TOMBSTONE)
        return false;

    return m_dense_to_key[dense_idx] == key;
}

template <typename T, typename TKey, typename TIndexer>
TKey SparseSetContainer<T, TKey, TIndexer>::key_at(uint32_t index) const
{
    return m_dense_to_key[index];
}

template <typename T, typename TKey, typename TIndexer>
T& SparseSetContainer<T, TKey, TIndexer>::insert(const TKey& key, T&& value)
{
    uint32_t id = m_indexer(key);

    if (id >= m_sparse.size())
    {
        m_sparse.resize(id + 1, TOMBSTONE);
    }

    m_sparse[id] = static_cast<uint32_t>(m_dense_data.size());
    m_dense_to_key.push_back(key);
    m_dense_data.push_back(std::move(value));

    return m_dense_data.back();
}

template <typename T, typename TKey, typename TIndexer>
T& SparseSetContainer<T, TKey, TIndexer>::insert(const TKey& key, const T& value)
{
    uint32_t id = m_indexer(key);
    if (id >= m_sparse.size())
    {
        m_sparse.resize(id + 1, TOMBSTONE);
    }

    m_sparse[id] = static_cast<uint32_t>(m_dense_data.size());
    m_dense_to_key.push_back(key);
    m_dense_data.push_back(value);

    return m_dense_data.back();
}

template <typename T, typename TKey, typename TIndexer>
SparseSetSwapInfo<TKey> SparseSetContainer<T, TKey, TIndexer>::erase(const TKey& key)
{
    SparseSetSwapInfo<TKey> swap_info;

    if (!contains(key))
        return swap_info;

    uint32_t id = m_indexer(key);
    uint32_t index_to_remove = m_sparse[id];
    uint32_t last_dense_index = static_cast<uint32_t>(m_dense_data.size() - 1);
    TKey last_key = m_dense_to_key[last_dense_index];

    if (index_to_remove != last_dense_index)
    {
        m_dense_data[index_to_remove] = std::move(m_dense_data[last_dense_index]);
        m_dense_to_key[index_to_remove] = last_key;
        m_sparse[m_indexer(last_key)] = index_to_remove;

        swap_info.exchanged = true;
        swap_info.moved_key = last_key;
        swap_info.old_index = last_dense_index;
        swap_info.new_index = index_to_remove;
    }

    m_dense_data.pop_back();
    m_dense_to_key.pop_back();
    m_sparse[id] = TOMBSTONE;

    return swap_info;
}

template <typename T, typename TKey, typename TIndexer> void SparseSetContainer<T, TKey, TIndexer>::clear()
{
    m_dense_data.clear();
    m_dense_to_key.clear();
    m_sparse.clear();
}

template <typename T, typename TKey, typename TIndexer>
uint32_t SparseSetContainer<T, TKey, TIndexer>::get_dense_index(const TKey& key) const
{
    if (!contains(key))
        return TOMBSTONE;

    return m_sparse[m_indexer(key)];
}

template <typename T, typename TKey, typename TIndexer> T* SparseSetContainer<T, TKey, TIndexer>::get(const TKey& key)
{
    if (!contains(key))
        return nullptr;

    return &m_dense_data[m_sparse[m_indexer(key)]];
}

template <typename T, typename TKey, typename TIndexer>
const T* SparseSetContainer<T, TKey, TIndexer>::get(const TKey& key) const
{
    if (!contains(key))
        return nullptr;

    return &m_dense_data[m_sparse[m_indexer(key)]];
}

template <typename T, typename TKey, typename TIndexer>
std::vector<T>& SparseSetContainer<T, TKey, TIndexer>::get_dense_data()
{
    return m_dense_data;
}

template <typename T, typename TKey, typename TIndexer>
const std::vector<T>& SparseSetContainer<T, TKey, TIndexer>::get_dense_data() const
{
    return m_dense_data;
}

template <typename T, typename TKey, typename TIndexer> uint32_t SparseSetContainer<T, TKey, TIndexer>::size() const
{
    return static_cast<uint32_t>(m_dense_data.size());
}

} // namespace omega

#endif // OMEGA_SPARSE_SET_CONTAINER_TPP
