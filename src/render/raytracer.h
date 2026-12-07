#pragma once

#include <vector>

#include "render/camera.h"
#include "render/framebuffer.h"
#include "render/mesh.h"
#include "render/texture.h"

namespace sr {

void rayTrace(Framebuffer& framebuffer, const Camera& camera, const Mesh& mesh,
              const std::vector<const Texture*>& textures);

}  // namespace sr
