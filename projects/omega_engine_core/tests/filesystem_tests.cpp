#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega/core/filesystem/file_io.hpp>
#include <omega/core/filesystem/path.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega/core/uuid.hpp>

#include <array>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

template <typename TCallback> void require_failure(TCallback&& callback, std::string_view message)
{
    try
    {
        callback();
    }
    catch (const std::exception&)
    {
        return;
    }

    throw std::runtime_error(std::string(message));
}

void test_paths_and_uuid()
{
    const std::string original = "Assets/Proyectos \xC3\x81rea/test.bin";
    require(omega::path_to_utf8(omega::path_from_utf8(original)) == original, "UTF-8 path did not round-trip");

    const omega::TemporaryDirectory directory;
    require(omega::require_absolute_path(directory.path() / "nested/../file") == directory.path() / "file",
            "Absolute path was not normalized");

    require_failure([] { omega::require_absolute_path("relative/file"); }, "Relative path accepted");

    std::string embedded_null = omega::path_to_utf8(directory.path());
    embedded_null += '\0';
    embedded_null += "ignored";
    require_failure([&] { omega::require_absolute_path(omega::path_from_utf8(embedded_null)); },
                    "Embedded null was accepted");

    const std::array invalid_names{"", ".", "..", "Bad/Name", "Bad\\Name", "NUL", "COM1.txt", "test.", "test "};
    for (const auto* name : invalid_names)
        require_failure([&] { omega::validate_portable_filename(name); }, "Invalid portable filename accepted");

    omega::validate_portable_filename("Rendering Sandbox.txt");

    const auto id = omega::generate_uuid();
    require(omega::is_canonical_uuid(id), "Generated UUID is not canonical");
    require(omega::is_canonical_uuid(omega::nil_uuid), "Nil UUID must have a valid canonical representation");
    require(id[14] == '4' && std::string_view("89ab").find(id[19]) != std::string_view::npos, "Expected UUID v4");
    require(id != omega::generate_uuid(), "Generated UUIDs are equal");
    require(!omega::is_canonical_uuid("broken"), "Invalid UUID accepted");
}

void test_temporary_directory()
{
    const omega::TemporaryDirectory parent;
    std::filesystem::path child_path;

    {
        const omega::TemporaryDirectory child(parent.path());
        child_path = child.path();

        require(std::filesystem::is_directory(child_path), "Temporary directory was not created");
        require(child_path.parent_path() == parent.path(), "Wrong temporary directory parent");

        std::filesystem::create_directory(child_path / "nested");
        omega::AtomicFileWriter writer(child_path / "nested/file");
        writer.stream() << "temporary";
        writer.commit();
    }

    require(!std::filesystem::exists(child_path), "Temporary directory was not cleaned up");
    require(std::filesystem::is_directory(parent.path()), "Temporary directory removed its parent");

    require_failure([&] { omega::TemporaryDirectory missing(parent.path() / "missing"); },
                    "Missing temporary directory parent accepted");
}

void test_atomic_writer()
{
    const omega::TemporaryDirectory directory;
    const auto destination = directory.path() / "data.bin";

    {
        omega::AtomicFileWriter writer(destination);
        writer.stream() << "first";
        require(!std::filesystem::exists(destination), "Uncommitted file appeared at destination");
        writer.commit();

        require_failure([&] { writer.commit(); }, "Repeated commit accepted");
        require_failure([&] { writer.stream(); }, "Committed writer returned a stream");
    }

    require(omega::read_text_file(destination, 5) == "first", "Committed file was not written");
    require_failure([&] { omega::read_text_file(destination, 4); }, "Size limit was ignored");

    {
        omega::AtomicFileWriter writer(destination);
        writer.stream() << "second";
        require(omega::read_text_file(destination, 32) == "first", "Uncommitted write replaced destination");
    }

    require(omega::read_text_file(destination, 32) == "first", "Abandoned write changed destination");

    require_failure(
        [&]
        {
            omega::AtomicFileWriter writer(destination);
            writer.stream().setstate(std::ios::badbit);
            writer.commit();
        },
        "Failed stream did not throw");

    require(omega::read_text_file(destination, 32) == "first", "Failed write changed destination");

    {
        omega::AtomicFileWriter writer(destination);
        const std::array<char, 4> bytes{'a', '\0', 'b', '\0'};
        writer.stream().write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        writer.commit();

        require(omega::read_text_file(destination, 4) == std::string(bytes.begin(), bytes.end()),
                "Binary data did not survive atomic replacement");
    }

    {
        omega::AtomicFileWriter writer(destination);
        writer.stream() << "replacement";

        // Simulate an invalid destination appearing between construction and commit
        std::filesystem::remove(destination);
        std::filesystem::create_directory(destination);

        require_failure([&] { writer.commit(); }, "Commit replaced a directory");
        require(std::filesystem::is_directory(destination), "Commit removed caller's directory");
    }

    require_failure([&] { omega::AtomicFileWriter writer(destination); }, "Directory accepted as file");
    require_failure([&] { omega::read_text_file(destination, 32); }, "Directory accepted for reading");

    auto iterator = std::filesystem::directory_iterator(directory.path());
    const std::filesystem::directory_iterator end;
    require(iterator != end && iterator->path() == destination, "Staging data remained after writer destruction");
    require(++iterator == end, "Unexpected staging directory remained");
}

} // namespace

int main()
{
    try
    {
        test_paths_and_uuid();
        test_temporary_directory();
        test_atomic_writer();

        std::cout << "All filesystem and UUID tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Filesystem test failed: " << error.what() << '\n';
        return 1;
    }
}
