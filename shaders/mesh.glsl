#version 450

#if defined(VS)

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec3 a_tangent;
layout(location = 3) in vec2 a_uv;

layout(set = 1, binding = 0) uniform MVP {
    mat4 mvp;
    vec4 camera_pos;
};

layout(location = 0) out vec3 v_normal;
layout(location = 1) out vec2 v_uv;
layout(location = 2) out vec3 FragPos;

void main() {
    gl_Position = mvp * vec4(a_pos, 1.0);
    FragPos = a_pos;
    v_normal = a_normal;
    v_uv = a_uv;
}

#elif defined(FS)

layout(location = 0) in vec3 v_normal;
layout(location = 1) in vec2 v_uv;
layout(location = 2) in vec3 FragPos;

layout(set = 2, binding = 0) uniform sampler2D albedo_sampler;
layout(set = 2, binding = 1) uniform sampler2D normals_sampler;
layout(set = 2, binding = 2) uniform sampler2D metallic_roughness_sampler;

struct DirLight {
    vec3 dir;
    vec3 color;
};
struct PointLight {
    vec3  pos;
    vec3  color;
    float radius;
    float falloff;
};

layout(set = 3, binding = 2) uniform Camera {
    vec3 camera_pos;
    float padding;
};

layout(set = 2, binding = 3, std430) readonly buffer Lights {
    DirLight   dir_light;
    PointLight point_lights[4];
};

layout(set = 3, binding = 0) uniform TexturesMask {
    uint textures_mask;
    uint single_texture;
};

layout(set = 3, binding = 1) uniform Material {
    vec4  base_color_factor;
    float metallic_factor;
    float roughness_factor;
    vec4  emissive;
};

layout(location = 0) out vec4 frag_color;

void main() {
    vec4 albedo;
    vec3 normal;
    float metalness;
    float roughness;
    vec3 emissive_color = emissive.rgb;

    if ((textures_mask & (1 << 0)) != 0) { albedo = texture(albedo_sampler, v_uv) * base_color_factor; }
    else { albedo = base_color_factor; }
    if ((textures_mask & (1 << 1)) != 0) { normal = texture(normals_sampler, v_uv).rgb; }
    else { normal = vec3(0.0); }
    if ((textures_mask & (1 << 2)) != 0) {
        vec4 mr = texture(metallic_roughness_sampler, v_uv);
        roughness = mr.g * roughness_factor;
        metalness = mr.b * metallic_factor;
    }
    else { metalness = 0.0; roughness = 0.0; }

    switch (single_texture) {
        case 0: frag_color = albedo;                     return;
        case 1: frag_color = vec4(normal, 1.0);          return;
        case 2: frag_color = vec4(vec3(metalness), 1.0); return;
        case 3: frag_color = vec4(vec3(roughness), 1.0); return;
        case 4: frag_color = vec4(emissive_color, 1.0);  return;
    }

    // Logic here
    float ambient_strengh = 0.1;
    float speculat_strengh = 0.5;

    vec3 ambient = albedo.xyz * ambient_strengh * dir_light.color;

    vec3 diffuse = albedo.xyz * dir_light.color * max(dot(normalize(v_normal), normalize(-dir_light.dir - FragPos)), 0.0);

    vec3 view_dir = normalize(camera_pos.xyz - FragPos);
    vec3 reflect_dir = reflect(normalize(dir_light.dir + FragPos), normalize(v_normal));
    
    float spec = pow(max(dot(view_dir, reflect_dir), 0.0), 32);
    vec3 specular = albedo.xyz * speculat_strengh * spec * dir_light.color;

    vec3 result = ambient + diffuse + specular;
    frag_color = vec4(result, albedo.w);
}

#endif
