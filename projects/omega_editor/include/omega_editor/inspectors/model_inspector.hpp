#ifndef OMEGA_EDITOR_MODEL_INSPECTOR_HPP
#define OMEGA_EDITOR_MODEL_INSPECTOR_HPP

#include <omega/model/model_handle.hpp>

namespace omega
{

class ModelSystem;

} // namespace omega

namespace omega_editor
{

class RenderedThumbnailCache;

class ModelInspector
{
  public:
    explicit ModelInspector(const omega::ModelSystem& models);

    void set_thumbnail_cache(RenderedThumbnailCache& cache);

    void render(omega::ModelHandle handle);

  private:
    const omega::ModelSystem& m_models;

    RenderedThumbnailCache* m_thumbnails = nullptr;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MODEL_INSPECTOR_HPP
