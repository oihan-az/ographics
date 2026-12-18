#include <omega_editor/selection/handlers/model_selection_handler.hpp>
#include <omega_editor/selection/asset_selection_registry.hpp>
#include <omega_editor/selection/asset_selection_navigation.hpp>
#include <omega_editor/inspectors/model_inspector.hpp>
#include <omega_editor/panels/model_assets_panel.hpp>
#include <omega/model/model_system.hpp>

#include <string>

namespace omega_editor
{

void register_model_selection_handler(AssetSelectionRegistry& registry, const omega::ModelSystem& models,
                                      ModelInspector& inspector, ModelAssetsPanel& panel,
                                      AssetSelectionNavigation navigation)
{
    registry.register_handler<omega::ModelHandle>(
        {.is_valid = [&models](omega::ModelHandle handle) { return models.is_valid(handle); },
         .display_name =
             [&models](omega::ModelHandle handle)
         {
             const auto* model = models.get(handle);
             return model && !model->name.empty() ? model->name : "Model " + std::to_string(handle.index);
         },
         .inspect = [&inspector](omega::ModelHandle handle) { inspector.render(handle); },
         .navigate =
             [&panel, navigation](omega::ModelHandle handle)
         {
             return navigation.select(panel, handle);
         }});
}

} // namespace omega_editor
