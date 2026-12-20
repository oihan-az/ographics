#include <omega_graphics/assets/loading/processed_asset_store.hpp>
#include <omega_graphics/assets/core/checked_size.hpp>
#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>

#include <algorithm>
#include <cmath>
#include <unordered_set>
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
constexpr uint32_t mesh_magic = 0x4f4d474d;    // OMGM
constexpr uint32_t texture_magic = 0x4f4d4754; // OMGT

// The previous layout uses the same payload with different header identifiers
constexpr uint32_t previous_mesh_magic = 0x4f4d4d53;
constexpr uint32_t previous_texture_magic = 0x4f4d5458;
constexpr uint32_t previous_version = 2;

struct FileRange
{
    uint64_t offset = 0;
    uint64_t size = 0;
};

class Writer
{
    std::ostream& m_output;

  public:
    explicit Writer(std::ostream& output) : m_output(output) {}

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

    template <typename T> FileRange range()
    {
        const auto count = scalar<uint64_t>();
        if (count > m_remaining / sizeof(T))
            throw std::runtime_error("Invalid processed asset range");

        const uint64_t size = count * sizeof(T);
        const auto offset = static_cast<std::streamoff>(m_input.tellg());
        if (offset < 0 || size > uint64_t(std::numeric_limits<std::streamoff>::max()))
            throw std::runtime_error("Invalid processed asset range offset");

        m_input.seekg(static_cast<std::streamoff>(size), std::ios::cur);
        m_remaining -= size;
        return {static_cast<uint64_t>(offset), size};
    }

    void header(uint32_t magic, uint32_t previous_magic)
    {
        const auto stored_magic = scalar<uint32_t>();
        const auto stored_version = scalar<uint32_t>();
        if ((stored_magic == magic && stored_version == version) ||
            (stored_magic == previous_magic && stored_version == previous_version))
            return;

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

MeshMetadata read_mesh_header(Reader& r)
{
    r.header(mesh_magic, previous_mesh_magic);
    MeshMetadata m;
    m.vertex_count = r.scalar<uint32_t>();

    const uint32_t has_bounds = r.scalar<uint32_t>();
    if (has_bounds > 1)
        throw std::runtime_error("Invalid processed mesh bounds");

    if (has_bounds)
    {
        MeshBounds bounds;
        for (auto& value : bounds.minimum)
            value = r.scalar<float>();
        for (auto& value : bounds.maximum)
            value = r.scalar<float>();
        for (size_t axis = 0; axis < 3; ++axis)
        {
            if (!std::isfinite(bounds.minimum[axis]) || !std::isfinite(bounds.maximum[axis]) ||
                bounds.minimum[axis] > bounds.maximum[axis])
                throw std::runtime_error("Invalid processed mesh bounds");
        }
        m.bounds = bounds;
    }

    const auto bindings = r.count(12);
    for (uint32_t i = 0; i < bindings; ++i)
        m.vertex_input.bindings.push_back(
            {r.scalar<uint32_t>(), r.scalar<uint32_t>(), static_cast<ogfx::VertexInputRate>(r.scalar<uint32_t>())});

    const auto attributes = r.count(16);
    for (uint32_t i = 0; i < attributes; ++i)
        m.vertex_input.attributes.push_back({r.scalar<uint32_t>(), r.scalar<uint32_t>(),
                                             static_cast<ogfx::Format>(r.scalar<uint32_t>()), r.scalar<uint32_t>()});
    return m;
}

TextureMetadata read_texture_header(Reader& r)
{
    r.header(texture_magic, previous_texture_magic);
    TextureMetadata t{};
    t.type = static_cast<ogfx::ImageType>(r.scalar<uint32_t>());
    t.format = static_cast<ogfx::Format>(r.scalar<uint32_t>());
    t.width = r.scalar<uint32_t>();
    t.height = r.scalar<uint32_t>();
    t.depth = r.scalar<uint32_t>();
    t.mip_levels = r.scalar<uint32_t>();
    t.array_layers = r.scalar<uint32_t>();
    return t;
}

MeshAsset load_mesh(const std::filesystem::path& path)
{
    Reader r(path);
    auto metadata = read_mesh_header(r);
    MeshAsset mesh;
    mesh.vertex_input = std::move(metadata.vertex_input);
    mesh.vertex_count = metadata.vertex_count;
    for (size_t i = 0; i < mesh.vertex_input.bindings.size(); ++i)
        mesh.vertex_data.push_back(r.blob<std::byte>());
    mesh.indices = r.blob<uint32_t>();
    r.finish();
    (void)describe_mesh(mesh);
    return mesh;
}

TextureAsset load_texture(const std::filesystem::path& path)
{
    Reader r(path);
    const auto metadata = read_texture_header(r);
    TextureAsset t;
    t.type = metadata.type;
    t.format = metadata.format;
    t.width = metadata.width;
    t.height = metadata.height;
    t.depth = metadata.depth;
    t.mip_levels = metadata.mip_levels;
    t.array_layers = metadata.array_layers;
    const auto count = r.count(16);
    for (uint32_t i = 0; i < count; ++i)
        t.subresources.push_back({r.scalar<uint32_t>(), r.scalar<uint32_t>(), r.blob<std::byte>()});
    r.finish();
    (void)describe_texture(t);
    return t;
}

void validate_mesh_ranges(const MeshMetadata& metadata)
{
    if (!metadata.vertex_count || metadata.vertex_input.bindings.empty())
        throw std::runtime_error("Invalid processed mesh layout");

    std::unordered_set<uint32_t> bindings;
    for (size_t index = 0; index < metadata.vertex_input.bindings.size(); ++index)
    {
        const auto& binding = metadata.vertex_input.bindings[index];
        if (!binding.stride || binding.input_rate != ogfx::VertexInputRate::Vertex ||
            !bindings.insert(binding.binding).second ||
            asset_detail::mul(metadata.vertex_count, binding.stride) != metadata.vertex_stream_bytes[index])
            throw std::runtime_error("Invalid processed mesh vertex stream");
    }
    for (const auto& attribute : metadata.vertex_input.attributes)
    {
        ogfx::FormatInfo format{};
        const auto binding = std::find_if(metadata.vertex_input.bindings.begin(), metadata.vertex_input.bindings.end(),
                                          [&](const auto& b) { return b.binding == attribute.binding; });
        if (binding == metadata.vertex_input.bindings.end() || !ogfx::get_format_info(attribute.format, format) ||
            attribute.offset > binding->stride || format.bytes_per_pixel > binding->stride - attribute.offset)
            throw std::runtime_error("Invalid processed mesh vertex attribute");
    }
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
    explicit Directory(const std::filesystem::path& root) : directory(root) {}
    TemporaryDirectory directory;
};

struct ProcessedAssetStore::File
{
    std::shared_ptr<Directory> directory;
    std::filesystem::path path;
    ~File()
    {
        if (directory)
        {
            std::error_code error;
            std::filesystem::remove(path, error);
        }
    }
};

ProcessedAssetStore::ProcessedAssetStore(const std::filesystem::path& root)
{
    std::filesystem::create_directories(root);
    m_directory = std::make_shared<Directory>(root);
}

std::shared_ptr<ProcessedAssetStore::File> ProcessedAssetStore::next_file()
{
    auto file = std::make_shared<File>();
    file->directory = m_directory;
    file->path = m_directory->directory.path() / (std::to_string(m_sequence++) + ".bin");
    return file;
}

namespace
{

std::vector<FileRange> write_mesh(std::ostream& output, const MeshAsset& m)
{
    const auto metadata = describe_mesh(m);
    Writer w(output);
    w.scalar(mesh_magic);
    w.scalar(version);
    w.scalar(m.vertex_count);
    w.scalar<uint32_t>(metadata.bounds.has_value());
    if (metadata.bounds)
    {
        for (const float value : metadata.bounds->minimum)
            w.scalar(value);
        for (const float value : metadata.bounds->maximum)
            w.scalar(value);
    }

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

    return ranges;
}

std::vector<FileRange> write_texture(std::ostream& output, const TextureAsset& t)
{
    (void)describe_texture(t);
    Writer w(output);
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

    return ranges;
}

} // namespace

AssetSource<MeshAsset> ProcessedAssetStore::store(const MeshAsset& mesh)
{
    auto file = next_file();
    std::ofstream output(file->path, std::ios::binary | std::ios::trunc);
    output.exceptions(std::ios::badbit | std::ios::failbit);
    auto ranges = write_mesh(output, mesh);
    output.close();
    return {[file] { return load_mesh(file->path); }, make_range_source(file, std::move(ranges))};
}

AssetSource<TextureAsset> ProcessedAssetStore::store(const TextureAsset& texture)
{
    auto file = next_file();
    std::ofstream output(file->path, std::ios::binary | std::ios::trunc);
    output.exceptions(std::ios::badbit | std::ios::failbit);
    auto ranges = write_texture(output, texture);
    output.close();
    return {[file] { return load_texture(file->path); }, make_range_source(file, std::move(ranges))};
}

void ProcessedAssetStore::save(const std::filesystem::path& path, const MeshAsset& mesh)
{
    AtomicFileWriter writer(path);
    write_mesh(writer.stream(), mesh);
    writer.commit();
}

void ProcessedAssetStore::save(const std::filesystem::path& path, const TextureAsset& texture)
{
    AtomicFileWriter writer(path);
    write_texture(writer.stream(), texture);
    writer.commit();
}

ProcessedMesh ProcessedAssetStore::open_mesh(const std::filesystem::path& path)
{
    auto file = std::make_shared<File>();
    file->path = std::filesystem::absolute(path);
    Reader reader(file->path);
    auto metadata = read_mesh_header(reader);
    std::vector<FileRange> ranges;
    for (size_t i = 0; i < metadata.vertex_input.bindings.size(); ++i)
    {
        const auto range = reader.range<std::byte>();
        ranges.push_back(range);
        metadata.vertex_stream_bytes.push_back(range.size);
        metadata.payload_bytes = asset_detail::add(metadata.payload_bytes, range.size);
    }
    const auto indices = reader.range<uint32_t>();
    if (indices.size / sizeof(uint32_t) > std::numeric_limits<uint32_t>::max())
        throw std::runtime_error("Processed mesh has too many indices");
    metadata.index_count = static_cast<uint32_t>(indices.size / sizeof(uint32_t));
    if (indices.size)
        ranges.push_back(indices);
    metadata.payload_bytes = asset_detail::add(metadata.payload_bytes, indices.size);
    reader.finish();
    validate_mesh_ranges(metadata);
    return {std::move(metadata),
            {[file] { return load_mesh(file->path); }, make_range_source(file, std::move(ranges))}};
}

ProcessedTexture ProcessedAssetStore::open_texture(const std::filesystem::path& path)
{
    auto file = std::make_shared<File>();
    file->path = std::filesystem::absolute(path);
    Reader reader(file->path);
    auto metadata = read_texture_header(reader);
    const auto count = reader.count(16);
    std::vector<FileRange> ranges;
    ranges.reserve(count);
    for (uint32_t i = 0; i < count; ++i)
    {
        const auto mip = reader.scalar<uint32_t>();
        const auto layer = reader.scalar<uint32_t>();
        const auto range = reader.range<std::byte>();
        metadata.subresources.push_back({mip, layer, range.size});
        ranges.push_back(range);
    }
    reader.finish();
    metadata = describe_texture(std::move(metadata));
    return {std::move(metadata),
            {[file] { return load_texture(file->path); }, make_range_source(file, std::move(ranges))}};
}

} // namespace omega
