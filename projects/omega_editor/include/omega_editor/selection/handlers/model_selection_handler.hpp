#ifndef OMEGA_EDITOR_MODEL_SELECTION_HANDLER_HPP
#define OMEGA_EDITOR_MODEL_SELECTION_HANDLER_HPP

namespace omega
{

class ModelSystem;

} // namespace omega

namespace omega_editor
{

class AssetSelectionRegistry;
struct AssetSelectionNavigation;
class ModelInspector;
class ModelAssetsPanel;

void register_model_selection_handler(AssetSelectionRegistry& registry, const omega::ModelSystem& models,
                                      ModelInspector& inspector, ModelAssetsPanel& panel,
                                      AssetSelectionNavigation navigation);

} // namespace omega_editor

#endif // OMEGA_EDITOR_MODEL_SELECTION_HANDLER_HPP
