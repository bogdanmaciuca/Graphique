#version 450

#if defined(VS)

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;

layout(set = 1, binding = 0) uniform Matrices {
    mat4 mvp;
    mat4 model;
};

layout(location = 0) out vec3 v_normal;
layout(location = 1) out vec2 v_uv;

void main() {
    mat3 normal_matrix = mat3(transpose(inverse(model)));
    v_normal    = normal_matrix * in_normal;
    v_uv        = in_uv;
    gl_Position = mvp * vec4(in_position, 1.0);
}

#elif defined(FS)

layout(location = 0) in vec3 v_normal;
layout(location = 1) in vec2 v_uv;

layout(location = 0) out vec4 out_color;

void main() {
    vec3 normal = normalize(v_normal);
    out_color = vec4(normal * 0.5 + 0.5, 1.0);

    // Uncomment to visualize UVs instead of normals:
    // out_color = vec4(v_uv, 0.0, 1.0);
}

#endif
