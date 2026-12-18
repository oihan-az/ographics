#include <omega_editor/widgets/asset_inspection.hpp>

#include <omega_editor/rendering/asset_consumer.hpp>
#include <omega_editor/widgets/asset_status.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/ui/semantic_colors.hpp>
#include <omega_editor/ui/visualization_colors.hpp>
#include <omega_editor/widgets/progress_bar.hpp>

#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_graphics/rendering/asset_consumer.hpp>

#include <imgui.h>

#include <algorithm>
#include <cstdio>

namespace omega_editor::widgets
{

namespace
{

void memory_text(uint64_t bytes)
{
    if (bytes >= 1024ull * 1024)
    {
        ImGui::Text("%.2f MiB", static_cast<double>(bytes) / (1024.0 * 1024.0));
    }
    else if (bytes >= 1024)
    {
        ImGui::Text("%.2f KiB", static_cast<double>(bytes) / 1024.0);
    }
    else
    {
        ImGui::Text("%llu B", static_cast<unsigned long long>(bytes));
    }
}

void inspect_acquisitions(const char* label, const omega::AssetAcquisitionStats& stats)
{
    property(label);

    ImGui::TextColored(acquisition_color(stats), "%s", acquisition_state(stats));

    if (ImGui::IsItemHovered())
    {
        ImGui::SetTooltip("Requested: %llu\n"
                          "Usable: %llu\n"
                          "Fully ready: %llu",
                          static_cast<unsigned long long>(stats.requested),
                          static_cast<unsigned long long>(stats.usable), static_cast<unsigned long long>(stats.ready));
    }
}

void inspect_usage(const omega::GraphicsAssetSystem& assets, const omega::AssetInfo& info)
{
    const auto scene = assets.consumer_usage(info.id, typeid(omega::DefaultAssetConsumer));
    const auto editor = assets.consumer_usage(info.id, typeid(omega_editor::AssetConsumer));

    ImGui::SeparatorText("Usage");

    if (begin_properties("AssetUsage"))
    {
        inspect_acquisitions("Scene rendering", scene.gpu);

        inspect_acquisitions("Preview rendering", editor.gpu);

        inspect_acquisitions("Preview CPU access", editor.cpu);

        property("Scene acquisitions");

        ImGui::Text("%llu", static_cast<unsigned long long>(scene.gpu.requested));

        ImGui::EndTable();
    }

    ImGui::TextDisabled("Previous update epoch");
}

void inspect_references(const omega::AssetInfo& info)
{
    using Kind = omega::AssetReferenceKind;

    ImGui::SeparatorText("References");

    if (begin_properties("AssetReferences"))
    {
        property("Total");
        ImGui::Text("%u", info.references);

        property("Components");
        ImGui::Text("%u", info.reference_count(Kind::Component));

        property("Dependencies");
        ImGui::Text("%u", info.reference_count(Kind::Dependency));

        property("External");
        ImGui::Text("%u", info.reference_count(Kind::External));

        ImGui::EndTable();
    }
}

void inspect_residency(omega::GraphicsAssetSystem& assets, const omega::AssetInfo& info)
{
    ImGui::SeparatorText("Residency");

    if (begin_properties("AssetResidency"))
    {
        property("CPU state");

        ImGui::TextUnformatted(cpu_asset_state(info));

        property("GPU state");

        ImGui::TextColored(gpu_asset_color(info), "%s", gpu_asset_state(info));

        property("CPU memory");
        memory_text(info.cpu_bytes);

        property("GPU memory");
        memory_text(info.gpu_bytes);

        property("Reloadable");

        ImGui::TextUnformatted(info.reloadable ? "Yes" : "No");

        property("Policy");

        int policy = static_cast<int>(info.options.policy);

        const char* policies[] = {"On demand", "Keep minimum", "Pinned"};

        ImGui::SetNextItemWidth(-1.0f);

        if (ImGui::Combo("##Policy", &policy, policies, IM_ARRAYSIZE(policies)))
        {
            assets.set_policy(info.id, static_cast<omega::ResidencyPolicy>(policy));
        }

        ImGui::EndTable();
    }
}

void inspect_identity(const omega::AssetInfo& info)
{
    ImGui::SeparatorText("Asset");

    if (begin_properties("AssetIdentity"))
    {
        property("Index");

        ImGui::Text("%u", info.id.index);

        property("Generation");

        ImGui::Text("%u", info.id.generation);

        property("Content revision");

        ImGui::Text("%llu", static_cast<unsigned long long>(info.revision));

        property("Representation version");

        ImGui::Text("%llu", static_cast<unsigned long long>(info.representation_version));

        ImGui::EndTable();
    }
}

void inspect_streaming(const omega::GraphicsAssetSystem& assets, const omega::AssetInfo& info)
{
    const auto streaming = assets.streaming_info(info.id);

    if (!streaming)
        return;

    const auto& s = *streaming;

    ImGui::SeparatorText("Streaming");

    if (begin_properties("AssetStreamingSource"))
    {
        property("Source");

        if (s.range_readable)
            ImGui::TextUnformatted("Range-readable");
        else if (info.reloadable)
            ImGui::TextUnformatted("Full payload loader");
        else
            ImGui::TextUnformatted("Memory only");

        property("Payload size");

        memory_text(s.payload_bytes);

        ImGui::EndTable();
    }

    ImGui::Spacing();

    ImGui::TextUnformatted("GPU Upload Progress");

    const float progress = std::clamp(s.progress(), 0.0f, 1.0f);

    char overlay[64];

    std::snprintf(overlay, sizeof(overlay), "%.1f%%", progress * 100.0f);

    const ImVec4 upload_color = s.resident                                     ? semantic_colors::success
                                : info.gpu_job == omega::AssetJobState::Failed ? semantic_colors::error
                                                                               : semantic_colors::information;

    progress_bar(progress, upload_color, ImVec2(-1.0f, 0.0f), overlay);

    if (s.resident)
    {
        ImGui::TextColored(semantic_colors::success, "Upload complete");
    }
    else if (info.gpu_job == omega::AssetJobState::Failed)
    {
        ImGui::TextColored(semantic_colors::error, "Upload failed");
    }
    else if (s.remaining_bytes() == 0 && s.has_destination)
    {
        ImGui::TextDisabled("Awaiting GPU completion and publication");
    }
    else if (s.has_destination)
    {
        ImGui::TextDisabled("Transfer in progress");
    }
    else
    {
        ImGui::TextDisabled("No active transfer");
    }

    ImGui::Spacing();

    if (begin_properties("AssetStreamingProgress"))
    {
        property("Submitted");

        memory_text(s.submitted_bytes);

        property("Remaining");

        memory_text(s.remaining_bytes());

        property("GPU destination");

        memory_text(s.destination_bytes);

        property("Submission");

        if (s.submission_pending)
            ImGui::TextUnformatted("In flight");
        else
            ImGui::TextUnformatted("None pending");

        ImGui::EndTable();
    }

    if (s.range_readable && !s.resident && !info.cpu_resident)
    {
        ImGui::Spacing();

        ImGui::TextUnformatted("CPU Read-ahead");

        if (begin_properties("AssetStreamingReads"))
        {
            property("Reserved");

            memory_text(s.read_ahead_bytes);

            property("Ready for upload");

            memory_text(s.ready_bytes);

            property("Not ready");

            memory_text(s.pending_read_bytes());

            ImGui::EndTable();
        }

        const float ready_fraction =
            s.read_ahead_bytes != 0
                ? static_cast<float>(static_cast<double>(s.ready_bytes) / static_cast<double>(s.read_ahead_bytes))
                : 0.0f;

        progress_bar(std::clamp(ready_fraction, 0.0f, 1.0f), visualization_colors::teal, ImVec2(-1.0f, 0.0f),
                     "Read-ahead readiness");
    }
}

} // namespace

void inspect_asset(omega::GraphicsAssetSystem& assets, omega::ErasedHandle id, bool supports_gpu_residency)
{
    const auto* info = assets.inspect(id);

    if (!info)
        return;

    ImGui::PushID(id.type.name());
    ImGui::PushID(static_cast<int>(id.index));
    ImGui::PushID(static_cast<int>(id.generation));

    inspect_usage(assets, *info);

    ImGui::Spacing();

    inspect_references(*info);

    if (supports_gpu_residency)
    {
        ImGui::Spacing();

        inspect_residency(assets, *info);

        ImGui::Spacing();

        inspect_streaming(assets, *info);
    }

    if (!info->error.empty())
    {
        ImGui::Spacing();

        ImGui::SeparatorText("Error");

        ImGui::TextWrapped("%s", info->error.c_str());

        if (ImGui::Button("Retry loading", ImVec2(-1.0f, 0.0f)))
        {
            assets.retry(id);
        }
    }

    ImGui::Spacing();

    inspect_identity(*info);

    ImGui::PopID();
    ImGui::PopID();
    ImGui::PopID();
}

} // namespace omega_editor::widgets
