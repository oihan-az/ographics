#include <omega_editor/panels/asset_settings_panel.hpp>

#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/icon_button.hpp>

#include <omega_graphics/assets/residency/asset_budget.hpp>

#include <imgui.h>

#include <algorithm>
#include <chrono>
#include <cstdint>

namespace omega_editor
{

namespace
{

constexpr uint64_t mib = 1024ull * 1024;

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

void AssetSettingsPanel::render(omega::AssetBudget& budget)
{
    ImGui::PushID(this);

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Configuration");

    if (widgets::reset_button_right("##ResetAssetSettings", "Restore all default asset settings"))
    {
        budget = omega::AssetBudget{};
    }

    ImGui::Separator();
    ImGui::Spacing();

    render_budgets(budget);

    ImGui::Spacing();

    render_streaming(budget);

    ImGui::Spacing();

    render_eviction(budget);

    ImGui::PopID();
}

void AssetSettingsPanel::render_budgets(omega::AssetBudget& budget)
{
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

void AssetSettingsPanel::render_streaming(omega::AssetBudget& budget)
{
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

void AssetSettingsPanel::render_eviction(omega::AssetBudget& budget)
{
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

} // namespace omega_editor
