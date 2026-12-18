#include <omega/core/handle.hpp>
#include <omega_assets/asset_pool.hpp>

#include <iostream>
#include <memory>
#include <stdexcept>

namespace
{

struct TestAssetTag;
using TestHandle = omega::Handle<TestAssetTag>;

void test_slot_reuse()
{
    omega::AssetPool<TestHandle, int> pool;
    const auto first = pool.insert(std::make_unique<int>(10));
    const auto* record = pool.get(first);
    const auto second = pool.insert(std::make_unique<int>(20));
    if (!record || pool.get(first) != record || *record != 10)
        throw std::runtime_error("Record address changed while growing the pool");

    if (!pool.erase(first) || pool.erase(first) || pool.get(first))
        throw std::runtime_error("Erased handle remains usable");

    const auto reused = pool.insert(std::make_unique<int>(30));
    if (reused.index != first.index || reused.generation == first.generation || pool.get(first))
        throw std::runtime_error("Slot reuse did not invalidate the old generation");

    int sum = 0;
    std::as_const(pool).for_each([&sum](const int& value) { sum += value; });
    if (sum != 50 || !pool.get(second) || pool.get(TestHandle{}))
        throw std::runtime_error("Pool lookup or iteration returned unexpected records");
}

} // namespace

int main()
{
    try
    {
        test_slot_reuse();
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
