#include <omega/graphics/assets/loading/processed_asset_store.hpp>
#include <omega/graphics/assets/core/checked_size.hpp>

#include <chrono>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <cstdint>

namespace omega
{
namespace
{
constexpr uint32_t version = 1;
constexpr uint32_t mesh_magic = 0x4f4d4d53;    // OMMS
constexpr uint32_t texture_magic = 0x4f4d5458; // OMTX

struct FileRange
{
    uint64_t offset = 0;
    uint64_t size = 0;
};

class Writer
{
    std::ofstream m_output;

  public:
    explicit Writer(const std::filesystem::path& p) : m_output(p, std::ios::binary | std::ios::trunc)
    {
        m_output.exceptions(std::ios::badbit | std::ios::failbit);
    }

    template <typename T> void scalar(T v)
    {
        static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>);
        m_output.write(reinterpret_cast<const char*>(&v), sizeof(v));
    }

    template <typename T> FileRange blob(const std::vector<T>& v)
    {
        static_assert(std::is_trivially_copyable_v<T>);

        scalar<uint64_t>(v.size());

        const auto position = static_cast<std::streamoff>(m_output.tellp());
        if (position < 0)
        {
            throw std::runtime_error("Invalid processed asset position");
        }

        const uint64_t bytes = asset_detail::mul(v.size(), sizeof(T));
        if (bytes > uint64_t(std::numeric_limits<std::streamsize>::max()))
        {
            throw std::runtime_error("Processed asset blob too large");
        }

        if (bytes)
        {
            m_output.write(reinterpret_cast<const char*>(v.data()), static_cast<std::streamsize>(bytes));
        }

        return {static_cast<uint64_t>(position), bytes};
    }

    void finish() { m_output.close(); }
};

class Reader
{
    std::ifstream m_input;
    uint64_t m_remaining;

  public:
    explicit Reader(const std::filesystem::path& p)
        : m_input(p, std::ios::binary), m_remaining(std::filesystem::file_size(p))
    {
        m_input.exceptions(std::ios::badbit | std::ios::failbit);
    }

    void bytes(char* p, uint64_t count)
    {
        if (count > m_remaining || count > uint64_t(std::numeric_limits<std::streamsize>::max()))
            throw std::runtime_error("Invalid processed payload size");

        if (count)
            m_input.read(p, static_cast<std::streamsize>(count));

        m_remaining -= count;
    }

    template <typename T> T scalar()
    {
        T value{};
        bytes(reinterpret_cast<char*>(&value), sizeof(value));
        return value;
    }

    template <typename T> std::vector<T> blob()
    {
        auto count = scalar<uint64_t>();
        if (count > m_remaining / sizeof(T) || count > std::vector<T>().max_size())
            throw std::runtime_error("Invalid processed blob size");

        std::vector<T> result(static_cast<size_t>(count));
        bytes(reinterpret_cast<char*>(result.data()), count * sizeof(T));
        return result;
    }

    void header(uint32_t magic)
    {
        if (scalar<uint32_t>() != magic || scalar<uint32_t>() != version)
            throw std::runtime_error("Incompatible processed asset");
    }

    uint32_t count(uint64_t minimum_bytes)
    {
        auto n = scalar<uint32_t>();
        if (n > m_remaining / minimum_bytes)
            throw std::runtime_error("Invalid record count");

        return n;
    }

    void finish()
    {
        if (m_remaining)
            throw std::runtime_error("Unexpected trailing asset data");
    }
};

MeshAsset load_mesh(const std::filesystem::path& p)
{
    Reader r(p);
    r.header(mesh_magic);

    MeshAsset m;
    m.vertex_count = r.scalar<uint32_t>();

    const auto bindings = r.count(12);
    for (uint32_t i = 0; i < bindings; ++i)
        m.vertex_input.bindings.push_back(
            {r.scalar<uint32_t>(), r.scalar<uint32_t>(), static_cast<ogfx::VertexInputRate>(r.scalar<uint32_t>())});

    const auto attrs = r.count(16);
    for (uint32_t i = 0; i < attrs; ++i)
        m.vertex_input.attributes.push_back({r.scalar<uint32_t>(), r.scalar<uint32_t>(),
                                             static_cast<ogfx::Format>(r.scalar<uint32_t>()), r.scalar<uint32_t>()});

    for (uint32_t i = 0; i < bindings; ++i)
        m.vertex_data.push_back(r.blob<std::byte>());

    m.indices = r.blob<uint32_t>();

    r.finish();
    (void)describe_mesh(m);

    return m;
}

TextureAsset load_texture(const std::filesystem::path& p)
{
    Reader r(p);
    r.header(texture_magic);

    TextureAsset t;
    t.type = static_cast<ogfx::ImageType>(r.scalar<uint32_t>());
    t.format = static_cast<ogfx::Format>(r.scalar<uint32_t>());
    t.width = r.scalar<uint32_t>();
    t.height = r.scalar<uint32_t>();
    t.depth = r.scalar<uint32_t>();
    t.mip_levels = r.scalar<uint32_t>();
    t.array_layers = r.scalar<uint32_t>();

    const auto count = r.count(16);
    for (uint32_t i = 0; i < count; ++i)
        t.subresources.push_back({r.scalar<uint32_t>(), r.scalar<uint32_t>(), r.blob<std::byte>()});

    r.finish();
    (void)describe_texture(t);

    return t;
}

template <typename TFile>
std::shared_ptr<const AssetRangeSource> make_range_source(std::shared_ptr<TFile> file, std::vector<FileRange> ranges)
{
    std::vector<uint64_t> sizes;

    sizes.reserve(ranges.size());

    for (const auto& range : ranges)
        sizes.push_back(range.size);

    return std::make_shared<const AssetRangeSource>(
        std::move(sizes),

        [file = std::move(file), ranges = std::move(ranges)](size_t region, uint64_t offset,
                                                             std::span<std::byte> destination)
        {
            const auto& range = ranges.at(region);

            const uint64_t position = asset_detail::add(range.offset, offset);

            if (position > uint64_t(std::numeric_limits<std::streamoff>::max()) ||
                destination.size() > uint64_t(std::numeric_limits<std::streamsize>::max()))
            {
                throw std::runtime_error("Processed asset read exceeds stream limits");
            }

            std::ifstream in(file->path, std::ios::binary);
            in.exceptions(std::ios::badbit | std::ios::failbit);
            in.seekg(static_cast<std::streamoff>(position), std::ios::beg);
            in.read(reinterpret_cast<char*>(destination.data()), static_cast<std::streamsize>(destination.size()));
        });
}

} // namespace

struct ProcessedAssetStore::Directory
{
    std::filesystem::path path;
    ~Directory()
    {
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }
};

struct ProcessedAssetStore::File
{
    std::shared_ptr<Directory> directory;
    std::filesystem::path path;
    ~File()
    {
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }
};

ProcessedAssetStore::ProcessedAssetStore(const std::filesystem::path& root)
{
    auto base = std::filesystem::absolute(root);
    std::filesystem::create_directories(base);
    const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
    for (uint32_t i = 0; i < 1000; ++i)
    {
        auto path = base / ("omega-assets-" + std::to_string(now) + "-" + std::to_string(i));
        if (std::filesystem::create_directory(path))
        {
            m_directory = std::make_shared<Directory>();
            m_directory->path = std::move(path);
            return;
        }
    }

    throw std::runtime_error("Could not create session asset store");
}

std::shared_ptr<ProcessedAssetStore::File> ProcessedAssetStore::next_file()
{
    auto file = std::make_shared<File>();
    file->directory = m_directory;
    file->path = m_directory->path / (std::to_string(m_sequence++) + ".bin");
    return file;
}

AssetSource<MeshAsset> ProcessedAssetStore::store(const MeshAsset& m)
{
    (void)describe_mesh(m);
    auto file = next_file();

    Writer w(file->path);
    w.scalar(mesh_magic);
    w.scalar(version);
    w.scalar(m.vertex_count);

    w.scalar<uint32_t>(static_cast<uint32_t>(m.vertex_input.bindings.size()));
    for (const auto& b : m.vertex_input.bindings)
    {
        w.scalar(b.binding);
        w.scalar(b.stride);
        w.scalar<uint32_t>(static_cast<uint32_t>(b.input_rate));
    }

    w.scalar<uint32_t>(static_cast<uint32_t>(m.vertex_input.attributes.size()));
    for (const auto& a : m.vertex_input.attributes)
    {
        w.scalar(a.location);
        w.scalar(a.binding);
        w.scalar<uint32_t>(static_cast<uint32_t>(a.format));
        w.scalar(a.offset);
    }

    std::vector<FileRange> ranges;

    ranges.reserve(m.vertex_data.size() + (!m.indices.empty() ? 1 : 0));

    for (const auto& stream : m.vertex_data)
    {
        ranges.push_back(w.blob(stream));
    }

    const auto indices = w.blob(m.indices);

    if (!m.indices.empty())
        ranges.push_back(indices);

    w.finish();

    return AssetSource<MeshAsset>{[file] { return load_mesh(file->path); }, make_range_source(file, std::move(ranges))};
}

AssetSource<TextureAsset> ProcessedAssetStore::store(const TextureAsset& t)
{
    (void)describe_texture(t);
    auto file = next_file();

    Writer w(file->path);
    w.scalar(texture_magic);
    w.scalar(version);
    w.scalar<uint32_t>(static_cast<uint32_t>(t.type));
    w.scalar<uint32_t>(static_cast<uint32_t>(t.format));
    w.scalar(t.width);
    w.scalar(t.height);
    w.scalar(t.depth);
    w.scalar(t.mip_levels);
    w.scalar(t.array_layers);
    w.scalar<uint32_t>(static_cast<uint32_t>(t.subresources.size()));

    std::vector<FileRange> ranges;

    ranges.reserve(t.subresources.size());

    for (const auto& s : t.subresources)
    {
        w.scalar(s.mip_level);
        w.scalar(s.array_layer);
        ranges.push_back(w.blob(s.data));
    }

    w.finish();

    return AssetSource<TextureAsset>{[file] { return load_texture(file->path); },
                                     make_range_source(file, std::move(ranges))};
}

} // namespace omega
