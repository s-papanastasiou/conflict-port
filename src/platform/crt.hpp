// The CRT filter (port addition): DOSBox Staging's CRT shader (MIT, shaders/) with its EGA monitor
// presets, applied to the game picture as it is drawn. Like DOSBox Staging's crt-auto for an EGA
// game, the look follows how many whole screen rows each of the picture's 350 lines gets:
//   8 or more  ega-4k      (a 4K screen gives 6: ega-1440p)
//   5 to 7     ega-1440p
//   4          ega-1080p   (a 1440p screen)
//   3          ega-720p    (a 1080p screen)
//   fewer      no filter
// The caller draws the picture a whole number of rows per line high while the filter is on, as the
// shader expects. Needs SDL's GPU renderer with SPIR-V shaders (Vulkan); otherwise unavailable.
#pragma once

struct SDL_Renderer;
struct SDL_GPUDevice;
struct SDL_GPUShader;
struct SDL_GPURenderState;
struct SDL_FRect;

namespace conflict {

class CrtFilter {
public:
    CrtFilter() = default;
    ~CrtFilter() { shutdown(); }
    CrtFilter(const CrtFilter&) = delete;
    CrtFilter& operator=(const CrtFilter&) = delete;

    // False (and a message on stderr) if the renderer cannot run the shader.
    bool init(SDL_Renderer* ren);
    void shutdown();
    bool available() const { return state_ != nullptr; }

    // The preset for a picture drawn `rows_per_line` screen rows per line ("ega-1080p", ...), or
    // nullptr if the filter does not apply.
    static const char* preset_for(int rows_per_line);

    // Around drawing the picture (src_w x src_h) into `dst` (target pixels, whole numbers):
    // begin() returns false if the picture is to be drawn plainly.
    bool begin(SDL_Renderer* ren, int src_w, int src_h, const SDL_FRect& dst);
    void end(SDL_Renderer* ren);

private:
    SDL_GPUDevice* device_ = nullptr;
    SDL_GPUShader* shader_ = nullptr;
    SDL_GPURenderState* state_ = nullptr;
};

}  // namespace conflict
