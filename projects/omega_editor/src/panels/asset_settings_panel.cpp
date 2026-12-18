#include <omega_editor/panels/asset_settings_panel.hpp>

#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/ui/visualization_colors.hpp>
#include <omega_editor/widgets/progress_bar.hpp>
#include <omega_editor/widgets/icon_button.hpp>

#include <omega_graphics/assets/graphics_asset_system.hpp>

#include <imgui.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>

namespace omega_editor
{

namespace
{

constexpr uint64_t mib = 1024ull * 1024;

void render_memory_usage(const char* label, uint64_t bytes, uint64_t budget)
{
    ImGui::TextUnformatted(label);

    const float fraction =
        budget != 0 ? static_cast<float>(static_cast<double>(bytes) / static_cast<double>(budget)) : 0.0f;

    char overlay[96];

    std::snprintf(overlay, sizeof(overlay), "%.1f / %.1f MiB", static_cast<double>(bytes) / mib,
                  static_cast<double>(budget) / mib);

    const ImVec4 color = visualization_colors::memory_utilization(fraction);
    omega_editor::widgets::progress_bar(std::clamp(fraction, 0.0f, 1.0f), color, ImVec2(-1.0f, 0.0f), overlay);
}

void edit_memory_budget(const char* label, uint64_t& bytes)
{
    uint64_t value = bytes / mib;

    const uint64_t step = 16;

    const uint64_t fast_step = 128;

    ImGui::SetNextItemWidth(-1.0f);

    if (ImGui::InputScalar(label, ImGuiDataType_U64, &value, &step, &fast_step))
    {
        value = std::clamp<uint64_t>(value, 1, 1024ull * 1024);

        bytes = value * mib;
    }
}

void edit_timeout(const char* label, std::chrono::seconds& duration)
{
    int seconds = static_cast<int>(std::clamp<int64_t>(duration.count(), 0, 3600));

    ImGui::SetNextItemWidth(-1.0f);

    if (ImGui::DragInt(label, &seconds, 1.0f, 0, 3600, "%d s", ImGuiSliderFlags_AlwaysClamp))
    {
        duration = std::chrono::seconds(seconds);
    }
}

} // namespace

AssetSettingsPanel::AssetSettingsPanel(omega::GraphicsAssetSystem& assets) : m_assets(assets) {}

const char* AssetSettingsPanel::title() const
{
    return "Asset Settings";
}

void AssetSettingsPanel::render()
{
    ImGui::PushID(this);

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Configuration");

    if (widgets::reset_button_right("##ResetAssetSettings", "Restore all default asset settings"))
    {
        m_assets.budget() = omega::AssetBudget{};
        m_generate_thumbnails = true;
    }

    ImGui::Separator();
    ImGui::Spacing();

    render_memory();

    ImGui::Spacing();

    render_budgets();

    ImGui::Spacing();

    render_streaming();

    ImGui::Spacing();

    render_eviction();

    ImGui::Spacing();

    render_previews();

    ImGui::PopID();
}

void AssetSettingsPanel::render_memory()
{
    const auto stats = m_assets.memory_stats();

    const auto& budget = m_assets.budget();

    ImGui::SeparatorText("Memory");

    render_memory_usage("CPU asset memory", stats.cpu_payload_bytes + stats.cpu_loading_reserved_bytes,
                        budget.cpu_bytes);

    render_memory_usage("GPU asset memory", stats.mesh_page_bytes + stats.texture_bytes, budget.gpu_bytes);

    render_memory_usage("CPU streaming memory", stats.cpu_streaming_bytes, budget.cpu_streaming_bytes);

    if (widgets::begin_properties("AssetMemory"))
    {
        widgets::property("CPU payloads");

        ImGui::Text("%.2f MiB", static_cast<double>(stats.cpu_payload_bytes) / mib);

        widgets::property("Loading reservations");

        ImGui::Text("%.2f MiB", static_cast<double>(stats.cpu_loading_reserved_bytes) / mib);

        widgets::property("Mesh pages");

        ImGui::Text("%.2f MiB", static_cast<double>(stats.mesh_page_bytes) / mib);

        widgets::property("Textures");

        ImGui::Text("%.2f MiB", static_cast<double>(stats.texture_bytes) / mib);

        widgets::property("Staging memory");

        ImGui::Text("%.2f MiB", static_cast<double>(stats.staging_bytes) / mib);

        ImGui::EndTable();
    }
}

void AssetSettingsPanel::render_budgets()
{
    auto& budget = m_assets.budget();

    ImGui::SeparatorText("Budgets");

    if (widgets::begin_properties("AssetBudgets"))
    {
        widgets::property("CPU budget (MiB)");

        edit_memory_budget("##CpuBudget", budget.cpu_bytes);

        widgets::property("GPU budget (MiB)");

        edit_memory_budget("##GpuBudget", budget.gpu_bytes);

        ImGui::EndTable();
    }
}

void AssetSettingsPanel::render_streaming()
{
    auto& budget = m_assets.budget();

    ImGui::SeparatorText("Streaming");

    if (widgets::begin_properties("AssetStreaming"))
    {
        widgets::property("Upload budget (MiB)");

        edit_memory_budget("##UploadBudget", budget.upload_bytes_per_update);

        widgets::property("Upload chunk size (MiB)");

        edit_memory_budget("##UploadChunkSize", budget.upload_chunk_bytes);

        widgets::property("CPU streaming budget (MiB)");

        edit_memory_budget("##CpuStreamingBudget", budget.cpu_streaming_bytes);

        ImGui::EndTable();
    }
}

void AssetSettingsPanel::render_eviction()
{
    auto& budget = m_assets.budget();

    ImGui::SeparatorText("Eviction");

    if (widgets::begin_properties("AssetEviction"))
    {
        widgets::property("CPU idle timeout");

        edit_timeout("##CpuIdle", budget.cpu_idle);

        widgets::property("GPU idle timeout");

        edit_timeout("##GpuIdle", budget.gpu_idle);

        widgets::property("Minimum idle timeout");

        edit_timeout("##MinimumIdle", budget.minimum_idle);

        ImGui::EndTable();
    }

    ImGui::TextDisabled("Memory pressure: 90%% / 80%%");
}

void AssetSettingsPanel::render_previews()
{
    ImGui::SeparatorText("Editor Previews");

    ImGui::Checkbox("Generate asset thumbnails", &m_generate_thumbnails);

    ImGui::TextDisabled("Disable to isolate scene asset demand.");
}

} // namespace omega_editor
