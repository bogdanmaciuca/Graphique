#version 450

#if defined(VS)

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec3 a_tangent;
layout(location = 3) in vec2 a_uv;

layout(set = 1, binding = 0) uniform MVP {
    mat4 mvp;
};

void main() {
    gl_Position = mvp * vec4(a_pos, 1.0);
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

