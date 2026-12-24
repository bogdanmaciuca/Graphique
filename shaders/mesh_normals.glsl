#version 450

#if defined(VS)

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec3 a_tangent;
layout(location = 3) in vec2 a_uv;

layout(set = 1, binding = 0) uniform Camera {
    mat4 view_proj;
    vec3 cam_pos;
};

layout(set = 1, binding = 1) uniform Settings {
    vec2  resolution;
    float width;
    float height;
};

layout(set = 1, binding = 2) uniform Model {
    mat4 model;
};

const vec2 quad_corners[6] = vec2[](
    vec2(-0.5, 0.0),
    vec2( 0.5, 0.0),
    vec2( 0.5, 1.0),
    vec2(-0.5, 0.0),
    vec2( 0.5, 1.0),
    vec2(-0.5, 1.0)
);

void main() {
    vec2 corner_offset = quad_corners[gl_VertexIndex];

    vec3 center_pos = (model * vec4(a_pos, 1.0)).xyz;

    vec3 up = normalize((model * vec4(a_normal, 0.0)).xyz);
    vec3 world_pos = center_pos + up * (corner_offset.y * height);

    vec4 clip_pos = view_proj * vec4(world_pos, 1.0);

    // Project the 3D 'up' vector into 2D screen space to find the perpendicular screen direction
    vec4 clip_tip = view_proj * vec4(world_pos + up, 1.0);
    vec2 ndc_dir = (clip_tip.xy / clip_tip.w) - (clip_pos.xy / clip_pos.w);

    vec2 pixel_dir = ndc_dir * resolution;
    vec2 screen_right = length(pixel_dir) > 1e-5
        ? normalize(vec2(pixel_dir.y, -pixel_dir.x))
        : vec2(1.0, 0.0);

    // Offset in clip space by exact pixel width (multiplying by clip_pos.w cancels perspective divide)
    vec2 pixel_to_ndc = 2.0 / resolution;
    clip_pos.xy += screen_right * (corner_offset.x * width) * pixel_to_ndc * clip_pos.w;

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


