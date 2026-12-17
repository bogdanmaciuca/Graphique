#version 450

#if defined(VS)

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec2 a_uv;

layout(set = 1, binding = 0) uniform Camera {
    mat4 view_proj;
    vec3 cam_pos;
};

layout(set = 1, binding = 1) uniform Settings {
    vec2  resolution;
    float size;
};

layout(set = 1, binding = 2) uniform Model {
    mat4 model;
};

const vec2 quad_corners[6] = vec2[](
    vec2(-0.5, -0.5),
    vec2( 0.5, -0.5),
    vec2( 0.5,  0.5),
    vec2(-0.5, -0.5),
    vec2( 0.5,  0.5),
    vec2(-0.5,  0.5)
);

void main() {
    vec4 world_pos = model * vec4(a_pos, 1.0);
    vec4 clip_pos = view_proj * world_pos;

    vec2 corner = quad_corners[gl_VertexIndex];
    vec2 ndc_offset = corner * size * 2.0 / resolution;
    clip_pos.xy += ndc_offset * clip_pos.w;

    gl_Position = clip_pos;
}

#elif defined(FS)

layout(location = 0) out vec4 frag_color;

layout(set = 3, binding = 0) uniform Color {
    vec4 color;
};

void main() {
    frag_color = color;
}

#endif



