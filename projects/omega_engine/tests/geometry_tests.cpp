#include <omega_graphics/assets/assets/mesh/mesh_backend.hpp>
#include <omega_graphics/mesh/mesh_draw.hpp>
#include <omega_graphics/gpu_scene/gpu_scene_batches.hpp>
#include <omega_graphics/gpu_scene/gpu_scene_geometry_table.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>

namespace
{
using namespace omega;
using namespace omega::asset_detail;

void check(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

template <typename F> void expect_invalid(F operation, const char* message)
{
    try
    {
        operation();
    }
    catch (const std::invalid_argument&)
    {
        return;
    }
    throw std::runtime_error(message);
}

void layouts()
{
    ogfx::VertexInputStateDesc input{};
    input.bindings = {{0, 44}};
    const VertexPageLayout interleaved(input);
    check(interleaved.granularity() == 1 && interleaved.page_size(100) == 4400, "Interleaved size");

    input.bindings = {{0, 12}, {1, 8}, {2, 12}, {3, 12}};
    const VertexPageLayout separate(input);
    const auto streams = separate.make_bindings(nullptr, 100);
    check(streams.size() == 4 && streams[0].offset == 0 && streams[1].offset == 1200 && streams[2].offset == 2000 &&
              streams[3].offset == 3200,
          "Separate stream bases");

    input.bindings = {{0, 12}, {1, 8}, {2, 24}};
    const VertexPageLayout hybrid(input);
    check(hybrid != separate && hybrid != interleaved && hybrid.page_size(100) == 4400,
          "Equal byte counts do not imply compatible layouts");
    std::reverse(input.bindings.begin(), input.bindings.end());
    check(VertexPageLayout(input) == hybrid, "Binding order changed storage compatibility");

    input.bindings = {{1, 12}, {1, 8}};
    expect_invalid([&] { (void)VertexPageLayout(input); }, "Duplicate binding accepted");
    input.bindings = {{0, 0}};
    expect_invalid([&] { (void)VertexPageLayout(input); }, "Zero stride accepted");
}

void second_mesh()
{
    ogfx::VertexInputStateDesc input{};
    input.bindings = {{8, 3}, {0, 12}, {4, 6}};
    const VertexPageLayout layout(input);
    check(layout.granularity() == 4 && layout.allocation_count(5) == 2, "Incorrect transfer padding");

    // Twelve allocation units hold 48 vertex slots. The first mesh occupies eight slots
    const auto bindings = layout.make_bindings(nullptr, 12);
    check(bindings.size() == 3 && bindings[0].binding == 0 && bindings[1].binding == 4 && bindings[2].binding == 8,
          "Noncanonical page bindings");

    GpuMeshDrawData mesh{};
    mesh.vertex_bindings = bindings;
    mesh.geometry.first_vertex = static_cast<uint32_t>(layout.vertex_offset(layout.allocation_count(5)));
    mesh.geometry.vertex_count = 5;
    mesh.geometry.first_index = 9;
    mesh.geometry.index_count = 12;

    using Words = std::array<uint32_t, 4>;
    check(std::bit_cast<Words>(mesh.geometry) == Words{8, 5, 9, 12}, "Incorrect GPU geometry layout");
    check(mesh.geometry.is_indexed(), "Indexed geometry classified as non-indexed");

    // Expected bytes are independent of the production address calculation
    const uint64_t expected[] = {888, 96, 624};
    for (size_t i = 0; i < input.bindings.size(); ++i)
        check(vertex_upload_offset(mesh, input.bindings[i]) == expected[i], "Incorrect stream destination");

    expect_invalid([&] { (void)vertex_upload_offset(mesh, {2, 12}); }, "Missing binding accepted");
    check(IndexPage::byte_offset(mesh.geometry.first_index) == 36, "Incorrect index destination");
    static_assert(IndexPage::byte_offset(UINT32_MAX) == 17179869180ull);

    const auto indexed = indexed_draw_arguments(mesh.geometry);
    check(indexed.first_index == 9 && indexed.vertex_offset == 8 && indexed.index_count == 12 &&
              indexed.instance_count == 1 && indexed.first_instance == 0,
          "Incorrect indexed arguments");

    mesh.geometry.index_count = 0;
    mesh.geometry.first_index = 0;
    check(!mesh.geometry.is_indexed(), "Non-indexed geometry classified as indexed");
    const auto direct = draw_arguments(mesh.geometry);
    check(direct.first_vertex == 8 && direct.vertex_count == 5 && direct.instance_count == 1,
          "Incorrect non-indexed arguments");
}

void scene_geometry()
{
    GpuSceneGeometryTable table;
    const MeshHandle mesh{4, 1};
    const MeshHandle recycled{4, 2};
    const MeshHandle pending{7, 1};
    ogfx::VertexBufferBindInfo stream{};
    GpuMeshDrawData first{};
    first.vertex_bindings = {&stream, 1};
    first.geometry = {8, 5, 0, 0};
    GpuMeshDrawData second = first;

    unsigned calls = 0;
    bool ready = false;
    ogfx::VertexInputStateDesc layout{};
    layout.bindings = {{0, 12}};
    layout.attributes = {{0, 0, ogfx::Format::RGB32_FLOAT, 0}};
    auto acquire = [&](MeshHandle handle) -> GpuSceneGeometryTable::Source
    {
        ++calls;
        if (handle == pending && !ready)
            return {};
        return {handle == mesh ? &first : &second, &layout};
    };

    check(!table.resolve({}, acquire) && calls == 0, "Invalid mesh requested");
    const auto* entry = table.resolve(mesh, acquire);
    check(entry && entry->geometry_index == 0 && entry->draw == &first, "Missing first mesh");
    check(table.resolve(mesh, acquire) == entry && calls == 1, "Duplicate acquisition");
    const auto* other = table.resolve(recycled, acquire);
    check(other && other->geometry_index == 1 && other->draw == &second, "Generations merged");
    check(!table.resolve(pending, acquire) && !table.resolve(pending, acquire) && calls == 3,
          "Unavailable mesh requested repeatedly");
    check(entry->layout_index == other->layout_index, "Equal layouts split");
    layout.attributes[0].location = 1;
    const auto* different = table.resolve({8, 1}, acquire);
    check(different && different->layout_index != entry->layout_index, "Attribute layouts merged");
    check(table.layout(entry->layout_index).attributes[0].location == 0, "Borrowed layout");
    check(table.records().size() == 3 && table.records()[0].first_vertex == 8, "Incorrect dense table");

    table.clear();
    ready = true;
    second.geometry.first_vertex = 20;
    const auto* retry = table.resolve(pending, acquire);
    check(retry && retry->geometry_index == 0 && table.records()[0].first_vertex == 20 && calls == 5,
          "Mesh not refreshed on next preparation");
}

void scene_batches()
{
    std::array<ogfx::VertexBufferBindInfo, 2> page{};
    page[1].binding = 4;
    page[1].offset = 128;
    auto other_page = page;
    alignas(ogfx::Buffer) std::byte a[sizeof(ogfx::Buffer)], b[sizeof(ogfx::Buffer)];
    GpuMeshDrawData first{};
    first.vertex_bindings = page;
    first.index_buffer = reinterpret_cast<const ogfx::Buffer*>(a);
    first.geometry = {0, 3, 0, 3};
    auto next = first;
    next.geometry = {8, 5, 9, 12};
    auto vertices = first;
    vertices.vertex_bindings = other_page;
    auto indices = first;
    indices.index_buffer = reinterpret_cast<const ogfx::Buffer*>(b);
    auto narrow = first;
    narrow.index_type = ogfx::IndexType::UInt16;
    auto direct = first;
    direct.geometry.index_count = 0;
    direct.index_buffer = nullptr;

    std::vector<GpuSceneDraw> draws{{9, 0, &next},    {2, 1, &first},  {1, 0, &first},  {4, 0, &vertices},
                                    {3, 0, &indices}, {7, 0, &direct}, {6, 0, &narrow}, {5, 0, &first}};
    std::vector<GpuSceneBatch> batches;
    std::vector<uint32_t> order;
    build_scene_batches(draws, batches, order, 2);
    check(batches.size() == 7, "Incompatible pages, layouts or index modes merged");
    uint32_t cursor = 0;
    for (const auto& batch : batches)
    {
        check(batch.first_draw == cursor && batch.draw_count > 0 && batch.draw_count <= 2, "Bad draw range");
        check(batch.first_command == cursor && batch.command_offset() == uint64_t(cursor) * 20,
              "Incorrect indirect byte offset");
        if (batch.draw_count == 2)
            check(draws[cursor].instance_index == 1 && draws[cursor + 1].instance_index == 5,
                  "Incorrect firstInstance mapping");
        cursor += batch.draw_count;
    }
    check(cursor == draws.size(), "Missing draws");
    check(order.size() == draws.size(), "Missing command indices");
    for (size_t i = 0; i < draws.size(); ++i)
        check(order[i] == draws[i].instance_index, "Sorted draw lost its instance");

    // One instance is shared with the first pass. Another belongs only to shadows
    std::vector<GpuSceneDraw> casters{{12, 0, &next}, {1, 0, &first}};
    std::vector<GpuSceneBatch> shadow_batches;
    build_scene_batches(casters, shadow_batches, order, 32);
    check(shadow_batches.size() == 1 && shadow_batches[0].first_draw == 0 &&
              shadow_batches[0].first_command == draws.size() && shadow_batches[0].draw_count == 2,
          "Incorrect shadow command range");
    check(order.size() == draws.size() + 2 && order[draws.size()] == 1 && order.back() == 12,
          "Shared or shadow-only instance lost");
    build_scene_batches({}, shadow_batches, order, 32);
    check(shadow_batches.empty() && order.size() == draws.size() + 2, "Empty pass changed earlier commands");

    order.clear();
    build_scene_batches(draws, batches, order, 32);
    check(batches.size() == 6 && order.size() == draws.size(), "Per-mesh offsets split a page");
    order.clear();
    build_scene_batches({}, batches, order, 32);
    check(batches.empty() && order.empty(), "Stale batches");

    auto invalid = casters;
    invalid[0].instance_index = UINT32_MAX;
    expect_invalid([&] { build_scene_batches(invalid, batches, order, 32); }, "Invalid instance accepted");
    check(order.empty(), "Invalid input appended a command");
    constexpr GpuSceneBatch large{0, 1, 0x10000000u};
    static_assert(large.command_offset() == 0x140000000ull);
}

void chunk_boundaries()
{
    MeshMetadata meta{};
    meta.vertex_stream_bytes = {15, 60, 30};
    meta.index_count = 9;
    UploadCursor cursor{};
    check(!MeshBackend::plan_chunk(meta, cursor, 3), "Sub-word transfer accepted");

    uint64_t source = 0;
    uint64_t transferred = 0;
    for (unsigned i = 0; i < 19; ++i)
    {
        const auto chunk = MeshBackend::plan_chunk(meta, cursor, 9);
        check(chunk && chunk.begin == cursor && chunk.source_region == cursor.region &&
                  chunk.source_offset == cursor.offset && chunk.source_offset % 4 == 0 &&
                  chunk.source_bytes <= chunk.transfer_bytes && chunk.transfer_bytes <= 8 &&
                  chunk.transfer_bytes % 4 == 0 &&
                  chunk.source_offset + chunk.source_bytes <= meta.region_size(cursor.region),
              "Invalid chunk boundary");
        source += chunk.source_bytes;
        transferred += chunk.transfer_bytes;
        cursor = chunk.next;
    }
    check(cursor.finished && source == 141 && transferred == 144, "Chunk totals or completion");
    check(!MeshBackend::plan_chunk(meta, cursor, 8), "Extra chunk after completion");
}

void lifetime()
{
    // RangeAllocator implements the same allocate/release interface as both page types
    using Range = PageRange<RangeAllocator>;
    auto pool = std::make_shared<RangeAllocator>(12);
    {
        Range partial;
        Range failed;
        check(partial.try_allocate(pool, 8) && !failed.try_allocate(pool, 5), "Partial allocation");
    }
    check(pool->available() == 12, "Partial allocation failed to roll back");

    Range first;
    Range second;
    check(first.try_allocate(pool, 4) && second.try_allocate(pool, 8), "Initial ranges");
    auto owner = std::make_shared<Range>(std::move(second));
    check(!second.page() && owner->first() == 4, "Move did not transfer ownership");
    AssetUsageContext usage;
    usage.protect(owner);
    owner.reset();
    Range replacement;
    check(!replacement.try_allocate(pool, 8), "Protected range reused too early");
    usage = AssetUsageContext{};
    check(replacement.try_allocate(pool, 8) && replacement.first() == 4, "Released range not reused");
}

} // namespace

int main()
{
    try
    {
        layouts();
        second_mesh();
        scene_geometry();
        scene_batches();
        chunk_boundaries();
        lifetime();
    }
    catch (const std::exception& error)
    {
        std::cerr << "Geometry test failed - " << error.what() << '\n';
        return 1;
    }
    std::cout << "Geometry tests passed\n";
    return 0;
}
