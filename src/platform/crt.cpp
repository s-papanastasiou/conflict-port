#include "platform/crt.hpp"

#include <SDL3/SDL.h>

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>

// crt_shader.cpp: shaders/crt-hyllian.frag compiled to SPIR-V at build time.
extern const unsigned char crt_hyllian_spv[];
extern const std::size_t crt_hyllian_spv_size;

namespace conflict {

namespace {

// The shader's uniform block (std140: two vec2, then floats, padded to 16 bytes).
struct Params {
    float input_size[2], output_start[2];
    float beam_profile, hfilter_profile, beam_min_width, beam_max_width, scanlines_strength, color_boost,
        sharpness_hack, phosphor_layout, mask_intensity, crt_anti_ringing, input_gamma, output_gamma,
        vscanlines, pad[3];
};
static_assert(sizeof(Params) == 80, "std140 layout");

// DOSBox Staging's presets resources/shader-presets/crt/crt-hyllian/ega-*.preset (commit edde12b).
// Their force_single_scan = yes does not matter here: EGA's 350-line mode is not double scanned.
struct Preset {
    const char* name;
    int min_rows;  // GetEgaShader in src/gui/render/auto_shader_switcher.cpp
    Params params;
};
constexpr Preset kPresets[] = {
    {"ega-4k", 8, {{}, {}, 0, 0, 0.92f, 1.13f, 0.78f, 2.70f, 1, 9, 0.60f, 1, 2.40f, 2.20f, 0, {}}},
    {"ega-1440p", 5, {{}, {}, 0, 0, 0.88f, 1.10f, 0.78f, 2.80f, 1, 4, 0.60f, 1, 2.40f, 2.30f, 0, {}}},
    {"ega-1080p", 4, {{}, {}, 0, 0, 0.85f, 1.03f, 0.75f, 2.65f, 1, 1, 0.50f, 1, 2.40f, 2.30f, 0, {}}},
    {"ega-720p", 3, {{}, {}, 0, 0, 0.80f, 0.90f, 0.65f, 1.90f, 1, 1, 0.14f, 1, 2.40f, 2.30f, 0, {}}},
};

const Preset* find_preset(int rows_per_line) {
    for (const Preset& p : kPresets)
        if (rows_per_line >= p.min_rows) return &p;
    return nullptr;
}

}  // namespace

bool CrtFilter::init(SDL_Renderer* ren) {
    shutdown();
    if (std::strcmp(SDL_GetRendererName(ren), SDL_GPU_RENDERER) != 0) {
        std::fprintf(stderr, "crt: unavailable with the %s renderer (needs SDL's GPU renderer)\n",
                     SDL_GetRendererName(ren));
        return false;
    }
    device_ = SDL_GetGPURendererDevice(ren);
    if (!device_ || !(SDL_GetGPUShaderFormats(device_) & SDL_GPU_SHADERFORMAT_SPIRV)) {
        std::fprintf(stderr, "crt: unavailable: the GPU device (%s) takes no SPIR-V shaders\n",
                     device_ ? SDL_GetGPUDeviceDriver(device_) : "none");
        device_ = nullptr;
        return false;
    }
    SDL_GPUShaderCreateInfo si{};
    si.code = crt_hyllian_spv;
    si.code_size = crt_hyllian_spv_size;
    si.entrypoint = "main";
    si.format = SDL_GPU_SHADERFORMAT_SPIRV;
    si.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    si.num_samplers = 1;
    si.num_uniform_buffers = 1;
    shader_ = SDL_CreateGPUShader(device_, &si);
    if (shader_) {
        SDL_GPURenderStateCreateInfo ci{};
        ci.fragment_shader = shader_;
        state_ = SDL_CreateGPURenderState(ren, &ci);
    }
    if (!state_) {
        std::fprintf(stderr, "crt: cannot create the shader: %s\n", SDL_GetError());
        shutdown();
        return false;
    }
    return true;
}

void CrtFilter::shutdown() {
    if (state_) SDL_DestroyGPURenderState(state_);
    if (shader_) SDL_ReleaseGPUShader(device_, shader_);
    state_ = nullptr;
    shader_ = nullptr;
    device_ = nullptr;
}

const char* CrtFilter::preset_for(int rows_per_line) {
    const Preset* p = find_preset(rows_per_line);
    return p ? p->name : nullptr;
}

bool CrtFilter::begin(SDL_Renderer* ren, int src_w, int src_h, const SDL_FRect& dst) {
    if (!available()) return false;
    const Preset* preset = find_preset(int(std::lround(dst.h)) / src_h);
    if (!preset) return false;
    Params p = preset->params;
    p.input_size[0] = float(src_w);
    p.input_size[1] = float(src_h);
    p.output_start[0] = std::round(dst.x);
    p.output_start[1] = std::round(dst.y);
    SDL_SetGPURenderStateFragmentUniforms(state_, 0, &p, sizeof p);
    return SDL_SetGPURenderState(ren, state_);
}

void CrtFilter::end(SDL_Renderer* ren) { SDL_SetGPURenderState(ren, nullptr); }

}  // namespace conflict
