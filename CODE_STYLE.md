# C++ Coding Style

![C++20](https://img.shields.io/badge/Standard-C%2B%2B20-D6A653?style=flat-square&labelColor=141619)
![Code Style](https://img.shields.io/badge/Development-Code_Style-D6A653?style=flat-square&labelColor=141619)

*Conventions for writing consistent, readable and maintainable C++ code.*

---

## 1. General Principles

Code should communicate its purpose through meaningful naming, explicit structure and logical organization.

Readability is not achieved by maximizing whitespace, excessively splitting expressions or documenting every individual statement.

Instead, code should be organized around responsibilities and logical operations.

The main principles are:

- Prefer clarity over unnecessary complexity
- Maintain consistent naming and formatting
- Group statements according to their purpose
- Use comments to explain intent and non-obvious decisions
- Minimize unnecessary whitespace
- Restrict variable lifetimes whenever practical
- Preserve explicit ownership and resource lifetimes

These conventions apply to first-party C++ source files, header files and template implementation files.

Third-party code and externally defined interfaces are exempt.

## 2. Naming Conventions

### 2.1 Naming Styles

Four common naming styles are distinguished.

| Style | Example | Description |
| :--- | :--- | :--- |
| PascalCase | `DataProcessor` | Every word begins with a capital letter |
| camelCase | `dataProcessor` | The first word begins with a lowercase letter |
| snake_case | `data_processor` | Lowercase words separated by underscores |
| SCREAMING_SNAKE_CASE | `INVALID_INDEX` | Uppercase words separated by underscores |

PascalCase is also known as UpperCamelCase.

camelCase is also known as lowerCamelCase.

The preferred naming styles are PascalCase for types, snake_case for functions and variables, and SCREAMING_SNAKE_CASE for preprocessor definitions.

### 2.2 Types

Use PascalCase for classes, structures, enumerations, unions and type aliases.

```cpp
class DataProcessor;
struct FileDesc;
enum class FileState;
union StorageValue;

using FileHandle = uint32_t;
```

Use an uppercase `I` prefix for interfaces.

```cpp
class IDataSource;
class IFileReader;
```

The prefix identifies an interface rather than every abstract base class.

Use PascalCase for enumeration values.

```cpp
enum class FileState
{
    Closed,
    Open,
    Failed
};
```

### 2.3 Functions

Use snake_case for free functions and member functions.

```cpp
void process_data();
void open_file();
void close_file();
```

Function names should describe the operation being performed.

Prefer verbs or descriptive verb phrases.

```cpp
void initialize();
void clear_cache();
void update_records();
```

Constructors, destructors and operators follow the naming requirements of the C++ language.

### 2.4 Variables

Use snake_case for local variables, function parameters and public data members.

```cpp
uint32_t item_count = 0;
float elapsed_time = 0.0f;

void resize_buffer(uint32_t new_size);
```

Private and protected non-static data members use the `m_` prefix.

```cpp
class DataBuffer
{
  public:
    void resize(uint32_t size);

  private:
    uint32_t m_size = 0;
    uint32_t m_capacity = 0;
};
```

Public structure fields do not use a prefix.

```cpp
struct BufferDesc
{
    uint32_t size = 0;
    uint32_t capacity = 0;
};
```

Static members follow the ordinary variable and constant naming conventions.

### 2.5 Constants

Use snake_case for ordinary constants and compile-time constants.

```cpp
constexpr uint32_t default_capacity = 128;
constexpr float epsilon = 0.0001f;
```

SCREAMING_SNAKE_CASE may be used for special sentinel values.

```cpp
constexpr uint32_t INVALID_INDEX = UINT32_MAX;
```

Do not use uppercase names for ordinary constants without a specific reason.

### 2.6 Boolean Identifiers

Boolean identifiers should communicate a condition or predicate.

Prefer prefixes such as `is_`, `has_`, `can_` and `should_` when appropriate.

```cpp
bool is_valid() const;
bool has_data() const;
bool can_write() const;
bool should_close() const;

bool m_initialized = false;
bool m_write_enabled = true;
```

Avoid redundant prefixes when the meaning is already clear.

### 2.7 Template Parameters

Use PascalCase with a `T` prefix for template type parameters.

```cpp
template <typename TValue>
class Container;

template <typename TKey, typename TValue>
class Dictionary;
```

The single-letter `T` is acceptable for simple generic types.

Use snake_case for non-type template parameters.

```cpp
template <typename TValue, size_t capacity>
class FixedContainer;
```

### 2.8 Namespaces and Files

Use snake_case for namespaces, source files, header files and directories.

```text
data_processing/
├── data_processor.hpp
├── data_processor.cpp
└── data_processor.tpp
```

Use SCREAMING_SNAKE_CASE for macros and include guards.

```cpp
#define ENABLE_DIAGNOSTICS
#define DEFAULT_BUFFER_HPP
```

### 2.9 Summary

| Category | Convention | Example |
| :--- | :--- | :--- |
| Class | PascalCase | `DataProcessor` |
| Structure | PascalCase | `FileDesc` |
| Interface | I + PascalCase | `IDataSource` |
| Enumeration | PascalCase | `FileState` |
| Enumeration value | PascalCase | `ReadOnly` |
| Type alias | PascalCase | `FileHandle` |
| Function | snake_case | `read_file` |
| Member function | snake_case | `set_capacity` |
| Local variable | snake_case | `item_count` |
| Function parameter | snake_case | `file_path` |
| Public data member | snake_case | `buffer_size` |
| Private data member | m_ + snake_case | `m_buffer_size` |
| Protected data member | m_ + snake_case | `m_buffer_size` |
| Static data member | snake_case | `instance_count` |
| Constant | snake_case | `default_capacity` |
| Sentinel constant | SCREAMING_SNAKE_CASE | `INVALID_INDEX` |
| Template type parameter | T + PascalCase | `TValue` |
| Template value parameter | snake_case | `capacity` |
| Macro | SCREAMING_SNAKE_CASE | `ENABLE_LOGGING` |
| Namespace | snake_case | `data_processing` |
| File | snake_case | `data_processor.hpp` |
| Directory | snake_case | `data_processing` |

Externally defined names and required standard-library interfaces must retain their original naming conventions.

### Established Technical Conventions

Established technical identifiers may retain their original naming
conventions when changing them would reduce clarity, interoperability
or consistency with an external specification.

Examples include:

- Standardized data format identifiers
- Mathematical notation
- Protocol identifiers
- Native API entry points
- Externally defined interfaces

Exceptions must be explicitly justified and restricted to the affected
declarations.

```cpp
// Preserve standardized data format identifiers
// NOLINTBEGIN(readability-identifier-naming)
enum class DataFormat
{
    UTF_8,
    UTF_16,
    UTF_32
};
// NOLINTEND(readability-identifier-naming)
```

Do not disable a naming convention globally to accommodate a localized
technical exception.

## 3. Formatting

### 3.1 Indentation

Use four spaces for indentation.

Do not use tabs.

Namespace contents are not indented.

Class access specifiers use two spaces of indentation, while class members use four.

```cpp
namespace utilities
{

class Counter
{
  public:
    void increment();

  private:
    uint32_t m_count = 0;
};

} // namespace utilities
```

### 3.2 Braces

Use Allman-style braces for classes, structures, enumerations, namespaces, functions and control-flow blocks.

```cpp
void process()
{
    if (is_valid())
    {
        prepare();
        execute();
    }
}
```

Opening and closing braces occupy their own lines.

Braces may be omitted for simple single-statement control-flow blocks when doing so does not introduce ambiguity.

```cpp
if (!is_valid())
    return;

for (auto& item : items)
    item.reset();
```

Do not place control-flow statements and their bodies on the same line.

Avoid:

```cpp
if (!is_valid()) return;
```

Empty functions and trivial inline accessors may remain on a single line.

```cpp
Counter::Counter() {}

uint32_t count() const { return m_count; }
```

### 3.3 Pointers and References

Pointer and reference symbols belong to the type.

```cpp
Data* data;
const Data* data;

Data& data;
const Data& data;
```

Avoid:

```cpp
Data *data;
Data &data;
```

Prefer one variable declaration per statement.

### 3.4 Line Length

Use a column limit of 120 characters.

Keep statements, expressions, function calls and declarations on a single line whenever they fit naturally within the limit.

Preferred:

```cpp
auto result = process_data(input, output, options);
```

Avoid:

```cpp
auto result =
    process_data(
        input,
        output,
        options);
```

Long expressions should be wrapped according to their logical structure.

Do not place every function argument or expression component on a separate line unnecessarily.

### 3.5 Operators and Spacing

Use spaces around binary operators.

```cpp
const float result = value * scale + offset;
const bool valid = count > 0 && count <= capacity;
```

Do not add spaces around member access or scope resolution operators.

```cpp
object.update();
pointer->update();
utilities::process();
```

Use a space before control-flow parentheses.

```cpp
if (condition)
{
    execute();
}
```

Do not use a space before function-call parentheses.

```cpp
execute();
```

### 3.6 Initialization

Use explicit default initialization for aggregates.

```cpp
FileDesc desc{};
desc.path = file_path;
desc.read_only = true;
desc.buffer_size = 1024;
```

Use designated initializers when they improve readability.

```cpp
FileDesc desc{
    .path = file_path,
    .read_only = true,
    .buffer_size = 1024,
};
```

Keep short initializer lists on a single line.

```cpp
Point point{10.0f, 20.0f};
```

The Allman brace convention applies to code blocks and declarations rather than short initializer lists.

## 4. Logical Code Organization

### 4.1 Blank Lines

Blank lines separate logical steps.

They must not be used to separate every individual statement.

Preferred:

```cpp
FileDesc desc{};
desc.path = file_path;
desc.read_only = true;
desc.buffer_size = 1024;

File file(desc);
file.open();

return file;
```

Avoid:

```cpp
FileDesc desc{};

desc.path = file_path;

desc.read_only = true;

desc.buffer_size = 1024;

File file(desc);

file.open();

return file;
```

The preferred example contains three logical steps:

1. Describe the resource
2. Create and initialize the resource
3. Return the result

Statements belonging to the same step remain together.

Use at most one consecutive blank line.

### 4.2 Related Declarations

Group declarations according to their responsibility.

```cpp
uint32_t width = 0;
uint32_t height = 0;

uint32_t item_count = 0;
uint32_t item_capacity = 0;

bool initialized = false;
bool available = false;
```

The same principle applies to structure fields, class members, function declarations, includes and initialization lists.

### 4.3 Logical Scopes

Use local scopes to express the boundaries of independent operations when practical.

```cpp
// Read the input
{
    FileReader reader(file_path);
    reader.open();
    reader.read(data);
}

// Validate the input
{
    DataValidator validator;
    validator.validate(data);
}

// Process the input
{
    DataProcessor processor;
    processor.process(data);
}
```

Scopes restrict the lifetime of temporary objects and make each logical operation explicit.

Do not introduce a scope when an object must remain alive during subsequent operations.

Extract a dedicated function when a logical step becomes sufficiently complex or independently reusable.

### 4.4 Early Returns

Prefer early returns when they reduce unnecessary nesting.

Preferred:

```cpp
if (!is_valid())
    return false;

if (!has_data())
    return false;

process();

return true;
```

Avoid:

```cpp
if (is_valid())
{
    if (has_data())
    {
        process();

        return true;
    }
}

return false;
```

## 5. Comments

### 5.1 Purpose

Comments should explain intent, assumptions, restrictions and non-obvious implementation decisions.

Comments must not merely describe the syntax or repeat what the code already communicates.

Write comments in English.

Begin comments with a capital letter, except for structural comments such as namespace and preprocessor closing comments.

Do not end ordinary code comments with full stops.

### 5.2 Comment Placement

A comment describing a statement or block must appear immediately above it.

Do not insert an empty line between a comment and the code it describes.

Preferred:

```cpp
// Prevent concurrent access to shared state
std::lock_guard lock(mutex);
```

Avoid:

```cpp
// Prevent concurrent access to shared state.

std::lock_guard lock(mutex);
```

When a new logical step requires a comment, place the blank line before the comment.

```cpp
file.open();
file.read(data);

// Validate the input before processing
validate(data);

// Process the validated input
process(data);
```

### 5.3 Explain Intent

Comments should describe the purpose of an operation rather than restating its implementation.

Preferred:

```cpp
// Preserve the original contents when resizing
buffer.resize(new_size);
```

Avoid:

```cpp
// Call resize on buffer with new_size
buffer.resize(new_size);
```

Preferred:

```cpp
// Release ownership after transferring the resource
resource.reset();
```

Avoid:

```cpp
// Reset the resource variable
resource.reset();
```

Avoid unnecessary references to actual variable names, function names, class names or expressions.

Comments should remain meaningful even when implementation details and identifiers change.

Exact identifiers may be referenced in public API documentation when required to describe a contract unambiguously.

### 5.4 Self-Explanatory Code

Do not comment statements whose purpose is already clear.

Avoid:

```cpp
// Increment the counter
++count;

// Return the result
return result;
```

Prefer:

```cpp
++count;
return result;
```

Meaningful identifiers should eliminate the need for most implementation comments.

### 5.5 Comments Describing Multiple Steps

When a comment describes several related operations, encapsulate those operations within a scope whenever practical.

Preferred:

```cpp
// Prepare the output
{
    FileWriter writer(output_path);
    writer.open();
    writer.write(data);
    writer.flush();
}
```

The scope explicitly defines the code covered by the comment.

Avoid inserting scopes solely for visual organization when doing so changes object lifetimes or resource ownership incorrectly.

### 5.6 Multi-Line Comments

Use consecutive single-line comments for implementation explanations that require more than one line.

```cpp
// Preserve existing records until the replacement data
// has been successfully validated
replace_records();
```

Avoid decorative banners and excessive section separators.

Avoid long explanations of implementation details that can be expressed more clearly through better code structure.

### 5.7 Documentation Comments

Use Doxygen-style documentation for public interfaces when additional explanation is required.

```cpp
/**
 * @brief Opens a file for reading
 *
 * The file must remain open until all reading operations have completed
 *
 * @param path Path to the file
 * @return Whether the file was opened successfully
 */
bool open(const std::filesystem::path& path);
```

Documentation should focus on:

- Expected behavior
- Preconditions and postconditions
- Ownership and lifetime requirements
- Thread-safety restrictions
- Error handling
- Non-obvious parameters and return values

Do not add documentation solely to repeat a function's declaration.

Legal notices, externally supplied documentation and required machine-readable comments are exempt from the ordinary comment formatting rules.

## 6. Namespaces

### 6.1 Naming and Declaration

Use snake_case for namespace names.

Prefer C++17 nested namespace declarations.

```cpp
namespace utilities::io
{

class FileReader
{
};

} // namespace utilities::io
```

Namespace contents are not indented.

### 6.2 Closing Comments

Every namespace closing brace must include a comment identifying the namespace.

```cpp
namespace utilities
{

void process();

} // namespace utilities
```

Anonymous namespaces must also include a closing comment.

```cpp
namespace
{

constexpr uint32_t default_capacity = 128;

} // namespace
```

For separately declared nested namespaces, comment each closing brace.

```cpp
namespace utilities
{

namespace io
{

void read();

} // namespace io

} // namespace utilities
```

Do not add closing comments to ordinary class, structure, function or control-flow braces.

### 6.3 Namespace Usage

Avoid `using namespace` directives in headers.

Prefer explicit qualification when referring to identifiers from another namespace.

Use anonymous namespaces for implementation details that do not require external linkage.

## 7. Preprocessor Directives

### 7.1 Header Guards

All first-party header files and template implementation files must use traditional include guards.

Do not use `#pragma once`.

A header guard consists of:

- `#ifndef` to check whether the guard macro has already been defined
- `#define` to define the guard macro
- `#endif` to close the conditional block

```cpp
#ifndef UTILITIES_FILE_READER_HPP
#define UTILITIES_FILE_READER_HPP

namespace utilities
{

class FileReader;

} // namespace utilities

#endif // UTILITIES_FILE_READER_HPP
```

The guard prevents the contents of the header from being processed more than once within a translation unit.

Guard names must be unique and identify the owning project or module and the file.

Use the appropriate suffix for the file extension.

```text
UTILITIES_FILE_READER_HPP
UTILITIES_CONTAINER_TPP
```

### 7.2 Conditional Compilation

Conditional compilation allows parts of the source code to be included or excluded before compilation.

| Directive | Purpose |
| :--- | :--- |
| `#if` | Evaluate a preprocessor expression |
| `#ifdef` | Check whether a macro is defined |
| `#ifndef` | Check whether a macro is not defined |
| `#elif` | Evaluate an alternative condition |
| `#else` | Provide an alternative branch |
| `#endif` | Close a conditional block |

Use `#ifdef` for simple checks of macro existence.

```cpp
#ifdef ENABLE_DIAGNOSTICS
initialize_diagnostics();
#endif // ENABLE_DIAGNOSTICS
```

Use `#if` when evaluating macro values or combining conditions.

```cpp
#if defined(ENABLE_LOGGING) && defined(ENABLE_DIAGNOSTICS)
initialize_logging();
initialize_diagnostics();
#endif // defined(ENABLE_LOGGING) && defined(ENABLE_DIAGNOSTICS)
```

Remember that `#ifdef` checks whether a macro exists, not whether its value is nonzero.

### 7.3 Closing Comments

Every `#endif` must include a comment identifying its opening condition.

```cpp
#ifdef ENABLE_LOGGING
write_log();
#endif // ENABLE_LOGGING
```

For negative conditions:

```cpp
#ifndef ENABLE_LOGGING
disable_logging();
#endif // !defined(ENABLE_LOGGING)
```

For header guards, use the guard identifier directly.

```cpp
#endif // UTILITIES_FILE_READER_HPP
```

For conditional branches, the closing comment must identify the original opening condition.

```cpp
#ifdef _WIN32
initialize_windows();
#else
initialize_generic();
#endif // _WIN32
```

The same convention applies to nested preprocessor conditions.

```cpp
#ifdef ENABLE_LOGGING
#ifdef ENABLE_DIAGNOSTICS
write_diagnostic_log();
#endif // ENABLE_DIAGNOSTICS
#endif // ENABLE_LOGGING
```

### 7.4 Formatting

Preprocessor directives begin at the start of the line.

Do not indent preprocessor directives according to their nesting depth.

Ordinary C++ code inside conditional blocks retains its normal indentation.

```cpp
void initialize()
{
#ifdef ENABLE_LOGGING
    initialize_logging();
#endif // ENABLE_LOGGING
}
```

Prefer functions, templates and `constexpr` variables over macros when conditional compilation is not required.

## 8. Includes

### 8.1 Organization

Group includes by responsibility and dependency.

The preferred order is:

1. Corresponding header
2. Headers from the same module
3. Headers from other project modules
4. Third-party headers
5. Standard library headers

Separate logical groups with one blank line.

```cpp
#include <utilities/file_reader.hpp>
#include <utilities/file_desc.hpp>

#include <storage/data_buffer.hpp>

#include <third_party/parser.hpp>

#include <filesystem>
#include <memory>
#include <vector>
```

Preserve explicitly required include ordering.

### 8.2 Include Syntax

Use angle brackets for headers exposed through configured include directories.

```cpp
#include <utilities/file_reader.hpp>
```

Use quotation marks for private implementation headers and relative includes.

```cpp
#include "file_reader_impl.hpp"
```

Headers must include their direct dependencies.

Do not rely unnecessarily on transitive includes.

Prefer forward declarations when a complete type definition is not required.

## 9. Types and Ownership

### 9.1 Type Deduction

Use `auto` when the type is evident from the expression, excessively verbose or irrelevant to understanding the operation.

```cpp
auto buffer = std::make_unique<DataBuffer>();
auto& reader = get_reader();
```

Prefer explicit types when they communicate important information.

```cpp
const uint32_t item_count = container.size();
const float elapsed_time = calculate_elapsed_time();
```

Preserve constness and reference semantics explicitly.

### 9.2 Const Correctness

Use `const` for values that do not need to be modified.

```cpp
const uint32_t capacity = calculate_capacity();
```

Mark member functions as `const` when they do not modify the observable state of the object.

```cpp
bool is_valid() const;
uint32_t size() const;
```

### 9.3 Resource Ownership

Prefer RAII and explicit ownership semantics.

Use `std::unique_ptr` for exclusive ownership and `std::shared_ptr` when shared ownership is genuinely required.

Raw pointers should normally represent non-owning references.

Use references when an object is required and cannot be absent.

Avoid introducing artificial scopes that cause resources to be released before their intended lifetime has completed.

## 10. Classes and Structures

Use classes for objects that encapsulate behavior, ownership, state or invariants.

Use structures primarily for descriptors, configuration, simple data records and value types.

```cpp
struct BufferDesc
{
    uint32_t capacity = 0;
    bool resizable = true;
};

class DataBuffer
{
  public:
    explicit DataBuffer(const BufferDesc& desc);

    void resize(uint32_t capacity);
    void clear();

    uint32_t capacity() const;
    bool is_empty() const;

  private:
    std::vector<std::byte> m_data;
    bool m_resizable = true;
};
```

Group class members according to their responsibility.

Do not add comments to groups whose purpose is already obvious from their declarations.

Prefer small, focused functions over large functions containing unrelated responsibilities.

## 11. Complete Example

The following example demonstrates the expected naming, formatting, comments, header guards and logical organization.

```cpp
#ifndef UTILITIES_DATA_BUFFER_HPP
#define UTILITIES_DATA_BUFFER_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

namespace utilities
{

struct BufferDesc
{
    uint32_t capacity = 0;
    bool resizable = true;
};

class DataBuffer
{
  public:
    explicit DataBuffer(const BufferDesc& desc);

    bool resize(uint32_t capacity);
    void clear();

    size_t size() const { return m_data.size(); }
    bool is_empty() const { return m_data.empty(); }

  private:
    std::vector<std::byte> m_data;
    bool m_resizable = true;
};

} // namespace utilities

#endif // UTILITIES_DATA_BUFFER_HPP
```

Implementation:

```cpp
#include <utilities/data_buffer.hpp>

namespace utilities
{

DataBuffer::DataBuffer(const BufferDesc& desc)
    : m_resizable(desc.resizable)
{
    m_data.resize(desc.capacity);
}

bool DataBuffer::resize(uint32_t capacity)
{
    if (!m_resizable)
        return false;

    // Preserve existing contents when resizing
    m_data.resize(capacity);

    return true;
}

void DataBuffer::clear()
{
    m_data.clear();
}

} // namespace utilities
```

## 12. Automated Formatting and Analysis

Two complementary tools support the coding standard.

| Tool | Responsibility |
| :--- | :--- |
| clang-format | Formatting, indentation, spacing and line wrapping |
| clang-tidy | Naming conventions and automated code analysis |

Use the configuration files provided at the repository root.

The configurations target LLVM 19.

Format an individual source file:

```bash
clang-format -i source.cpp
```

Check formatting without modifying the file:

```bash
clang-format --dry-run --Werror source.cpp
```

Validate the clang-tidy configuration:

```bash
clang-tidy --verify-config
```

Run naming and analysis checks using a compilation database:

```bash
clang-tidy -p build source.cpp
```

Automated tools cannot reliably determine the intent behind comments, the boundaries of logical operations or whether a particular scope improves resource lifetime management.

These conventions must be maintained through code review.

Existing code should be progressively brought into compliance without introducing unrelated behavioral changes.

---

*Consistency, clarity and maintainability take precedence over personal formatting preferences.*

### Additional Style Checks

Some coding conventions cannot be reliably enforced by general-purpose
formatters or static analysis tools.

A dedicated style checker validates additional conventions, including:

- Closing preprocessor comments
- Matching nested preprocessor conditions
- Implementation comment punctuation
- Whitespace between comments and the code they describe

Run the style checker across all tracked source files:

```bash
pre-commit run cpp-style --all-files
```

The checker reports violations without modifying source files.

### Exceptions

Documentation comments, legal notices and machine-readable annotations
may be exempt from ordinary implementation comment conventions.

When an exceptional case cannot follow the coding standard, a diagnostic
may be suppressed using:

```cpp
// style-check: ignore-next-line
```

Exceptions must be justified and should remain uncommon.

### Manual Review

Automated checks complement code review but do not replace it.

The following conventions require an understanding of the source code:

- Meaningful names
- Meaningful implementation comments
- Logical grouping of statements
- Appropriate local scopes
- Resource ownership and lifetime
- Separation of responsibilities

Do not modify code solely to satisfy an automated check when doing so
would reduce clarity or correctness.

### Automatic Style Corrections

Mechanical coding style violations can be corrected using the dedicated
style fixer.

```bash
pre-commit run cpp-style-fix --hook-stage manual --all-files
```

The fixer can correct preprocessor closing comments, implementation
comment punctuation and unnecessary whitespace after comments.

After applying corrections, run the formatting and style checks again.

```bash
pre-commit run clang-format --all-files
pre-commit run cpp-style --all-files
```

Review all automatically generated changes before committing.

Violations that require an understanding of code semantics must be
corrected manually.

### Repository-wide Static Analysis

Static analysis requires a compilation database containing the compiler
arguments, include directories and definitions used by the project.

Initialize an x64 Visual Studio developer environment and install the
development tools:

```powershell
python -m pip install -r requirements-dev.txt
```

Generate the compilation database using the dedicated analysis preset:

```powershell
cmake --preset windows-analysis
```

Run static analysis across all configured first-party translation units:

```powershell
python scripts/run_clang_tidy.py
```

Analysis can also be restricted to individual files or directories:

```powershell
python scripts/run_clang_tidy.py libraries/ogfx
python scripts/run_clang_tidy.py omega_editor
```

The runner analyzes translation units in parallel, deduplicates diagnostics
and preserves the complete analysis output.

### Continuous Integration

GitHub Actions automatically validates the repository on pushes and pull
requests.

The Code Quality workflow provides two independent validation jobs:

| Job | Responsibility |
| :--- | :--- |
| Code Style | Formatting, coding conventions and development tooling tests |
| Static Analysis | Compiler diagnostics and configured clang-tidy checks |

Static analysis uses the same development dependencies, CMake preset
and analysis runner as local development.

Complete static analysis reports are available as workflow artifacts.

All configured validation checks should pass before changes are merged.