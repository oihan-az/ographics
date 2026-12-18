#ifndef OMEGA_SPARSE_SET_CONTAINER_HPP
#define OMEGA_SPARSE_SET_CONTAINER_HPP

#include <cstdint>
#include <vector>

namespace omega
{

template <typename TKey> struct KeyIndexer
{
    uint32_t operator()(const TKey& key) const { return static_cast<uint32_t>(key); }
};

template <typename TKey> struct SparseSetSwapInfo
{
    bool exchanged = false;
    TKey moved_key{};
    uint32_t old_index = 0;
    uint32_t new_index = 0;
};

template <typename T, typename TKey, typename TIndexer = KeyIndexer<TKey>> class SparseSetContainer
{
  public:
    static constexpr uint32_t TOMBSTONE = static_cast<uint32_t>(-1);

    bool contains(const TKey& key) const;
    bool contains_key(const TKey& key) const;
    TKey key_at(uint32_t index) const;

    T& insert(const TKey& key, T&& value);
    T& insert(const TKey& key, const T& value);
    SparseSetSwapInfo<TKey> erase(const TKey& key);
    void clear();

    uint32_t get_dense_index(const TKey& key) const;
    T* get(const TKey& key);
    const T* get(const TKey& key) const;
    std::vector<T>& get_dense_data();
    const std::vector<T>& get_dense_data() const;
    uint32_t size() const;

  private:
    TIndexer m_indexer;
    std::vector<uint32_t> m_sparse;
    std::vector<TKey> m_dense_to_key;
    std::vector<T> m_dense_data;
};

} // namespace omega

#include "sparse_set.tpp"

#endif // OMEGA_SPARSE_SET_CONTAINER_HPP
