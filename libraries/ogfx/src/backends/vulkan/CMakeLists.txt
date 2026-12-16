if(WIN32)
    target_compile_definitions(ogfx PRIVATE
        VK_USE_PLATFORM_WIN32_KHR
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )

elseif(ANDROID)
    target_compile_definitions(ogfx PRIVATE
        VK_USE_PLATFORM_ANDROID_KHR
    )

elseif(APPLE)
    target_compile_definitions(ogfx PRIVATE
        VK_USE_PLATFORM_METAL_EXT
    )

elseif(UNIX)
    target_compile_definitions(ogfx PRIVATE
        VK_USE_PLATFORM_XLIB_KHR
        VK_USE_PLATFORM_XCB_KHR
        VK_USE_PLATFORM_WAYLAND_KHR
    )
endif()

target_sources(
    ogfx
    PRIVATE
        vulkan_access.cpp
        vk_instance.cpp
        vk_instance_extensions.cpp
        vk_physical_device.cpp
        vk_device.cpp
        vk_surface.cpp
        vk_swapchain.cpp
        vk_format.cpp
        vk_present_mode.cpp
        vk_image.cpp
        vk_image_view.cpp
        vk_image_view_type.cpp
        vk_image_usage.cpp
        vk_image_aspect.cpp
        vk_queue.cpp
        vk_command_pool.cpp
        vk_command_buffer.cpp
        vk_semaphore.cpp
        vk_pipeline_stage.cpp
        vk_fence.cpp
        vk_present_result.cpp
        vk_render_pass.cpp
        vk_image_state.cpp
        vk_load_store_op.cpp
        vk_framebuffer.cpp
        vk_shader.cpp
        vk_shader_stage.cpp
        vk_input_assembly.cpp
        vk_rasterization.cpp
        vk_multisample.cpp
        vk_compare_op.cpp
        vk_stencil_op.cpp
        vk_depth_stencil.cpp
        vk_color_blend.cpp
        vk_viewport.cpp
        vk_pipeline.cpp
        vk_graphics_pipeline.cpp
        vk_buffer_usage.cpp
        vk_memory_property.cpp
        vk_buffer.cpp
        vk_resource_type.cpp
        vk_resource_set_layout.cpp
        vk_resource_set.cpp
        vk_resource_allocator.cpp
        vk_pipeline_layout.cpp
        vk_sampler.cpp
        vk_compute_pipeline.cpp
        vk_pipeline_type.cpp
        vk_index_type.cpp
        vk_access_flags.cpp  
        commands/vk_render_pass_commands.cpp
        commands/vk_binding_commands.cpp
        commands/vk_inline_constants_commands.cpp
        commands/vk_draw_commands.cpp
        commands/vk_dynamic_state_commands.cpp
        commands/vk_dispatch_commands.cpp
        commands/vk_barrier_commands.cpp
        commands/vk_transfer_commands.cpp
        vk_acc_struct.cpp
        vk_acc_struct_type.cpp
        vk_acc_struct_geometry.cpp
        vk_acc_struct_build_preference.cpp
        commands/vk_acc_struct_commands.cpp
        vk_device_functions.cpp
        vk_ray_tracing_pipeline.cpp   
        commands/vk_ray_tracing_commands.cpp
        vk_query_type.cpp
        vk_query_pool.cpp
        commands/vk_query_commands.cpp
        
)

find_package(Vulkan REQUIRED)

target_link_libraries(
    ogfx
    PRIVATE
        Vulkan::Vulkan
)

target_precompile_headers(
    ogfx
    PRIVATE
        <vulkan/vulkan.h>

        <cstdint>
        <vector>
        <string>
        <memory>
        <stdexcept>
)