
#define VMA_IMPLEMENTATION
#define TINYOBJLOADER_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define SPIRV_REFLECT_IMPLEMENTATION
#define VKE_DEAR_IMGUI_IMPLELMENTATION

#include "spirv_reflect.c"
#include "tiny_obj_loader.h"
#include <vkecpp/vke_compat.hpp>
#include <vkecpp/vke_render_loop.hpp>
#include <vkecpp/vke_renderer_graphics.hpp>
#include <vkecpp/vke_renderer_compute.hpp>
#include <vkecpp/vke_renderer_dear_imgui.hpp>
#include <vkecpp/vke_resource_image_view.hpp>
#include <vkecpp/vke_resource_cpu_buffer.hpp>
#include <vkecpp/vke_resource_buffer.hpp>
#include <vkecpp/vke_resource_offset.hpp>
#include <vkecpp/vke_sdl_event_loop.hpp>
#include <vkecpp/vke_stb_image.hpp>
