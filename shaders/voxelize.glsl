#version 450

#if defined(VS)

struct Vertex {
    vec3 pos;
    vec3 normal;
    vec3 tangent;
    vec2 uv;
};

layout(set = 0, binding = 0) readonly buffer VertexBuffer {
    Vertex vertices[];
};
layout(set = 0, binding = 1) readonly buffer IndexBuffer {
    uint indices[];
};

layout(set = 1, binding = 0) uniform Transform {
    mat4  transform;
};

layout(set = 1, binding = 1) uniform Clipmap {
    vec3  cam_pos;
    vec3  clipmap_size;
    float voxel_world_size;
};

layout(location = 0) out VSOut {
    vec3 world_pos;
    vec3 world_normal;
    vec3 voxel_pos;
    vec2 tex_coord;
} vs_out;
layout(location = 4) out flat uint f_axis;

void main() {
    uint index = indices[gl_VertexIndex];
    Vertex vertex = vertices[index];

    uint i0 = indices[gl_VertexIndex - gl_VertexIndex % 3 + 0];
    uint i1 = indices[gl_VertexIndex - gl_VertexIndex % 3 + 1];
    uint i2 = indices[gl_VertexIndex - gl_VertexIndex % 3 + 2];
    Vertex v0 = vertices[i0];
    Vertex v1 = vertices[i1];
    Vertex v2 = vertices[i2];

    vec3 clipmap_world_size = clipmap_size * voxel_world_size;
    vec3 clipmap_min = cam_pos - clipmap_world_size * 0.5;
    vec3 clipmap_max = cam_pos + clipmap_world_size * 0.5;

    vec4 world_pos = transform * vec4(vertex.pos, 1.0);

    mat3 normal_mat = mat3(transpose(inverse(transform)));
    vec3 world_normal = normalize(normal_mat * vertex.normal);

    vec3 voxel_pos = (world_pos.xyz - clipmap_min) / voxel_world_size;

    vs_out.world_pos    = world_pos.xyz;
    vs_out.world_normal = world_normal;
    vs_out.voxel_pos    = voxel_pos;
    vs_out.tex_coord    = vertex.uv;

    vec3 p0 = (transform * vec4(v0.pos, 1.0)).xyz;
    vec3 p1 = (transform * vec4(v1.pos, 1.0)).xyz;
    vec3 p2 = (transform * vec4(v2.pos, 1.0)).xyz;

    // Dominant axis of the triangle in world space
    vec3 tri_n = abs(cross(p1 - p0, p2 - p0));

    // Normalized [0, 1] coordinates across the clipmap volume
    vec3 uvw = (world_pos.xyz - clipmap_min) / clipmap_world_size;

    vec2 proj_uv;
    float depth_w;

    if (tri_n.x >= tri_n.y && tri_n.x >= tri_n.z) {
        f_axis = 0u;
        proj_uv = uvw.yz;
        depth_w = uvw.x;
    } else if (tri_n.y >= tri_n.x && tri_n.y >= tri_n.z) {
        f_axis = 1u;
        proj_uv = uvw.xz;
        depth_w = uvw.y;
    } else {
        f_axis = 2u;
        proj_uv = uvw.xy;
        depth_w = uvw.z;
    }

    vec2 ndc_xy = proj_uv * 2.0 - 1.0;
    float ndc_z = clamp(depth_w * 2.0 - 1.0, -1.0, 1.0);

    gl_Position = vec4(ndc_xy, ndc_z, 1.0);
}

#elif defined(FS)

layout(set = 2, binding = 0) uniform sampler2D albedo_sampler;
layout(set = 2, binding = 1) uniform sampler2D normals_sampler;
layout(set = 2, binding = 2) uniform sampler2D metallic_roughness_sampler;

layout(set = 2, binding = 3, rgba32f) uniform writeonly image3D voxel_albedo;

layout(set = 3, binding = 0) uniform Clipmap {
    vec3  cam_pos;
    vec3  clipmap_size;
    float voxel_world_size;
};

layout(location = 0) in VSIn {
    vec3 world_pos;
    vec3 world_normal;
    vec3 voxel_pos;
    vec2 tex_coord;
} vs_in;
layout(location = 4) in flat uint f_axis;

void main() {
    ivec3 grid_res = ivec3(clipmap_size);
    ivec3 voxel_coord = ivec3(floor(vs_in.voxel_pos));

    // Discard fragments outside the active clipmap volume
    if (any(lessThan(voxel_coord, ivec3(0))) || any(greaterThanEqual(voxel_coord, grid_res))) {
        discard;
    }

    // vec3 albedo = texture(albedo_tex, vs_in.tex_coord).rgb;
    // vec3 n = normalize(vs_in.world_normal);

    // Example: store albedo in RGB and a flag in A (or use a second image3D for normals/emissive)
    // imageStore(voxel_albedo, voxel_coord, vec4(albedo, 1.0));

    imageStore(voxel_albedo, voxel_coord, vec4(1.0, 0.0, 1.0, 1.0));
}

#endif

