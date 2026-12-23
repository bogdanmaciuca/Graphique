#version 450

#if defined(VS)

layout(set = 1, binding = 0) uniform MVP {
    mat4 mvp;
};

layout(set = 1, binding = 1) uniform Resolution {
    vec2 resolution;
};

layout(set = 1, binding = 2) uniform Size {
    vec2 size;
};

layout(location = 0) out vec2 v_uv;

const vec2 quad_corners[6] = vec2[](
    vec2(-0.5, -0.5),
    vec2( 0.5, -0.5),
    vec2( 0.5,  0.5),
    vec2(-0.5, -0.5),
    vec2( 0.5,  0.5),
    vec2(-0.5,  0.5)
);

void main() {
    vec2 corner = quad_corners[gl_VertexIndex];
    v_uv = corner + 0.5;

    vec4 clip_center = mvp * vec4(0.0, 0.0, 0.0, 1.0);
    vec2 ndc_offset = corner * size * 2.0 / resolution;
    clip_center.xy += ndc_offset * clip_center.w;

    gl_Position = clip_center;
}

#elif defined(FS)

layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 frag_color;

layout(set = 2, binding = 0) uniform sampler2D albedo;

void main() {
    frag_color = texture(albedo, v_uv);
}

#endif
