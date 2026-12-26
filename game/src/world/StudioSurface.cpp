#include "assets/SurfacePreview.hpp"
#include "../render/SurfaceProfile.hpp"

namespace novacore::editor {
render::RenderSurfaceProfile projectSurfaceProfile(std::string_view geometry,std::string_view texture) {
    return nemisis::render::authoredSurfaceProfile(geometry,texture);
}
} // namespace novacore::editor
