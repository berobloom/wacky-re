/* gpu.c: the window's picture, with SDL_GPU. The VGA's 320 x 200 colour numbers and its palette go up as two
 * textures, and the shader (shaders/screen.frag) puts them together, as the VGA did on its way to the screen. */
#include <string.h>

#include "port.h"
#include "shaders/shaders.h"

static SDL_GPUDevice *device;
static SDL_GPUGraphicsPipeline *pipeline;
static SDL_GPUSampler *sampler;
static SDL_GPUTexture *screen, *palette;
static SDL_GPUTransferBuffer *transfer;

#define PIXELS (SCREEN_W * SCREEN_H)
#define COLOURS (256 * 4)

static SDL_GPUShader *shader(SDL_GPUShaderStage stage, const uint32_t *code, size_t size, unsigned samplers)
{
    SDL_GPUShaderCreateInfo info = {
        .code = (const Uint8 *)code, .code_size = size, .entrypoint = "main",
        .format = SDL_GPU_SHADERFORMAT_SPIRV, .stage = stage, .num_samplers = samplers,
    };

    return SDL_CreateGPUShader(device, &info);
}

static SDL_GPUTexture *texture(SDL_GPUTextureFormat format, unsigned w, unsigned h)
{
    SDL_GPUTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D, .format = format, .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = w, .height = h, .layer_count_or_depth = 1, .num_levels = 1,
    };

    return SDL_CreateGPUTexture(device, &info);
}

bool gpu_init(SDL_Window *window)
{
    SDL_GPUShader *vert, *frag;
    SDL_GPUSamplerCreateInfo nearest = { .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
                                         .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE };
    SDL_GPUTransferBufferCreateInfo upload = { SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, PIXELS + COLOURS, 0 };

    device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, SDL_getenv("PORT_GPU_DEBUG") != NULL, NULL);
    if (!device || !SDL_ClaimWindowForGPUDevice(device, window))
        return false;
    vert = shader(SDL_GPU_SHADERSTAGE_VERTEX, screen_vert, sizeof screen_vert, 0);
    frag = shader(SDL_GPU_SHADERSTAGE_FRAGMENT, screen_frag, sizeof screen_frag, 2);
    if (vert && frag) {
        SDL_GPUColorTargetDescription target = { .format = SDL_GetGPUSwapchainTextureFormat(device, window) };
        SDL_GPUGraphicsPipelineCreateInfo info = {
            .vertex_shader = vert, .fragment_shader = frag,
            .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
            .target_info = { .color_target_descriptions = &target, .num_color_targets = 1 },
        };

        pipeline = SDL_CreateGPUGraphicsPipeline(device, &info);
    }
    SDL_ReleaseGPUShader(device, vert);
    SDL_ReleaseGPUShader(device, frag);
    return pipeline && (sampler = SDL_CreateGPUSampler(device, &nearest))
        && (screen = texture(SDL_GPU_TEXTUREFORMAT_R8_UNORM, SCREEN_W, SCREEN_H))
        && (palette = texture(SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, 256, 1))
        && (transfer = SDL_CreateGPUTransferBuffer(device, &upload));
}

static bool upload(SDL_GPUCommandBuffer *commands)
{
    SDL_GPUTextureTransferInfo from = { transfer, 0, SCREEN_W, SCREEN_H };
    SDL_GPUTextureRegion to = { .texture = screen, .w = SCREEN_W, .h = SCREEN_H, .d = 1 };
    SDL_GPUCopyPass *pass;
    uint8_t *data = SDL_MapGPUTransferBuffer(device, transfer, true);

    if (!data)
        return false;
    video_snapshot(data, data + PIXELS);
    SDL_UnmapGPUTransferBuffer(device, transfer);
    pass = SDL_BeginGPUCopyPass(commands);
    SDL_UploadToGPUTexture(pass, &from, &to, true);
    from = (SDL_GPUTextureTransferInfo){ transfer, PIXELS, 256, 1 };
    to = (SDL_GPUTextureRegion){ .texture = palette, .w = 256, .h = 1, .d = 1 };
    SDL_UploadToGPUTexture(pass, &from, &to, true);
    SDL_EndGPUCopyPass(pass);
    return true;
}

/* Waits for the display. False: there is nothing to draw on (the window is minimized), or it went wrong. */
bool gpu_present(SDL_Window *window)
{
    SDL_GPUCommandBuffer *commands = SDL_AcquireGPUCommandBuffer(device);
    SDL_GPUTexture *swapchain = NULL;
    Uint32 w, h;
    bool drawn = false;

    if (!commands)
        return false;
    if (SDL_WaitAndAcquireGPUSwapchainTexture(commands, window, &swapchain, &w, &h) && swapchain && upload(commands)) {
        /* 4:3, as on a monitor of the time: the pixels are higher than they are wide */
        float width = SDL_min((float)w, h * 4 / 3.0f), height = width * 3 / 4;
        SDL_GPUViewport view = { SDL_floorf((w - width) / 2), SDL_floorf((h - height) / 2), width, height, 0, 1 };
        SDL_GPUColorTargetInfo target = {
            .texture = swapchain, .clear_color = { 0, 0, 0, 1 },
            .load_op = SDL_GPU_LOADOP_CLEAR, .store_op = SDL_GPU_STOREOP_STORE,
        };
        SDL_GPUTextureSamplerBinding textures[2] = { { screen, sampler }, { palette, sampler } };
        SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(commands, &target, 1, NULL);

        SDL_SetGPUViewport(pass, &view);
        SDL_BindGPUGraphicsPipeline(pass, pipeline);
        SDL_BindGPUFragmentSamplers(pass, 0, textures, 2);
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        SDL_EndGPURenderPass(pass);
        drawn = true;
    }
    return SDL_SubmitGPUCommandBuffer(commands) && drawn;
}

void gpu_quit(void)
{
    if (!device)
        return;
    SDL_WaitForGPUIdle(device);
    SDL_ReleaseGPUTransferBuffer(device, transfer);
    SDL_ReleaseGPUTexture(device, screen);
    SDL_ReleaseGPUTexture(device, palette);
    SDL_ReleaseGPUSampler(device, sampler);
    SDL_ReleaseGPUGraphicsPipeline(device, pipeline);
    SDL_DestroyGPUDevice(device);
    device = NULL;
}
