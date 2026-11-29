# CRT filter shader

DOSBox Staging's CRT shader (MIT; see `LICENSE-shaders.txt`), taken from
https://github.com/dosbox-staging/dosbox-staging at commit
`edde12b88ef2124d474418c2d41f83b3e88d2eb1` (`resources/shaders/crt/crt-hyllian.glsl`).

DOSBox Staging's EGA monitor looks are this shader with the presets
`resources/shader-presets/crt/crt-hyllian/ega-720p.preset`, `ega-1080p`, `ega-1440p` and `ega-4k`.
Their values, and the rule that picks one (`GetEgaShader` in
`src/gui/render/auto_shader_switcher.cpp`), are in `src/platform/crt.cpp`.

Ported to a Vulkan fragment shader for SDL's GPU renderer: the OpenGL inputs and uniforms were
replaced by SDL's bindings (texture in set 2, parameters in a uniform block in set 3) and a few
`#define`s for values the original vertex shader computed; the shader code itself is unchanged.
CMake compiles it to SPIR-V with glslang and embeds it in the program (`cmake/embed_file.cmake`).
