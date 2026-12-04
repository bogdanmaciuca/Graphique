#version 450

#if defined(VS)

layout(location = 0) in vec3 in_position;

layout(set = 1, binding = 0) uniform VoxelCamera {
    mat4 view_proj;
    mat4 model;
};

layout(location = 0) out vec3 v_world_pos;

void main() {
    vec4 world_pos = model * vec4(in_position, 1.0);

    v_world_pos = world_pos.xyz;
    gl_Position = view_proj * world_pos;
}

#elif defined(FS)

layout(location = 0) in vec3 v_world_pos;

layout(location = 0) out vec4 frag_color;

void main() {
    vec3 normal = normalize(cross(dFdx(v_world_pos), dFdy(v_world_pos)));
    if (!gl_FrontFacing) {
        normal = -normal;
    }

    vec3 light_dir = normalize(vec3(0.4, 1.0, 0.3));
    float diffuse = max(dot(normal, light_dir), 0.0);

    vec3 color = vec3(0.15) + vec3(0.45, 0.70, 0.95) * diffuse;
    frag_color = vec4(color, 1.0);
}

#endif
