#version 450

#if defined(VS)

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec2 a_uv;

layout(set = 1, binding = 0) uniform MVP {
    mat4 mvp;
};

layout(location = 0) out vec3 v_normal;
layout(location = 1) out vec2 v_uv;

void main() {
    gl_Position = mvp * vec4(a_pos, 1.0);
    v_normal = a_normal;
    v_uv = a_uv;
}

#elif defined(FS)

layout(location = 0) in vec3 v_normal;
layout(location = 1) in vec2 v_uv;

layout(set = 2, binding = 0) uniform sampler2D albedo;

layout(location = 0) out vec4 frag_color;

#define WF_WIDTH 0.1

void main() {
    frag_color = texture(albedo, v_uv);
}

#endif

