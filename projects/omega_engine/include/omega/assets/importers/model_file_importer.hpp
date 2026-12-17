#ifndef OMEGA_MODEL_FILE_IMPORTER_HPP
#define OMEGA_MODEL_FILE_IMPORTER_HPP

namespace omega
{

class AssetFileImporter;
class ModelSystem;

void register_model_file_importer(AssetFileImporter& importer, ModelSystem& models);

} // namespace omega

#endif // OMEGA_MODEL_FILE_IMPORTER_HPP
