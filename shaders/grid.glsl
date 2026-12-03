#version 450

#if defined(VS)

#define HALF_EXTENT 50.0f

layout(set = 1, binding = 0) uniform Camera {
    mat4 view_proj;
    vec3 cam_pos;
};

layout(location = 0) out vec3 v_cam_pos;
layout(location = 1) out vec3 v_world_pos;

const vec2 quad_corners[6] = vec2[](
    vec2(-1.0, -1.0),
    vec2( 1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0,  1.0)
);

void main() {
    vec2 corner = quad_corners[gl_VertexIndex];

    v_cam_pos = cam_pos;
    v_world_pos = vec3(corner.x * HALF_EXTENT, 0.0, corner.y * HALF_EXTENT);
    gl_Position = view_proj * vec4(v_world_pos, 1.0);
}

#elif defined(FS)

#define MAJOR_GRID_STEP      3.2f
#define MINOR_GRID_STEP      0.1f
#define MAJOR_LINE_THICKNESS 1.25f
#define MINOR_POINT_RADIUS   1.8f

#define LINE_FADE_NEAR       5.0f
#define LINE_FADE_FAR        35.0f
#define POINT_FADE_NEAR      1.0f
#define POINT_FADE_FAR       5.0f
#define ALPHA_EPSILON        0.004f
#define MIN_DERIVATIVE       1e-5f

layout(location = 0) in vec3 v_cam_pos;
layout(location = 1) in vec3 v_world_pos;
layout(location = 0) out vec4 frag_color;

// Distance in world units to the nearest grid line along one axis
float grid_line_mask(vec2 coord, float step_size, float thickness_px) {
    vec2 g = abs(fract(coord / step_size - 0.5) - 0.5) * step_size;
    vec2 fw = max(fwidth(coord), vec2(MIN_DERIVATIVE));
    vec2 aa = fw * max(thickness_px, 1.0);
    vec2 line_2d = 1.0 - smoothstep(vec2(0.0), aa, g);
    return max(line_2d.x, line_2d.y);
}

// Dots at grid intersections, visible only near the camera
float grid_points_mask(vec2 coord, float step_size, float radius_px, float cam_dist) {
    vec2 g = abs(fract(coord / step_size - 0.5) - 0.5) * step_size;
    vec2 fw = max(fwidth(coord), vec2(MIN_DERIVATIVE));
    vec2 r = fw * max(radius_px, 1.0);

    vec2 axis_mask = 1.0 - smoothstep(r * 0.4, r, g);
    float point_mask = axis_mask.x * axis_mask.y;

    float near_fade = 1.0 - smoothstep(POINT_FADE_NEAR, POINT_FADE_FAR, cam_dist);
    return point_mask * near_fade;
}

void main() {
    // The quad emitted by the vertex shader lies on the y = 0 plane
    vec3 world_pos = v_world_pos;
    vec2 plane_pos = world_pos.xz;
    float cam_dist = length(world_pos - v_cam_pos);

    // Major lines with distance fade
    float lines = grid_line_mask(plane_pos, MAJOR_GRID_STEP, MAJOR_LINE_THICKNESS);
    float line_fade = 1.0 - smoothstep(LINE_FADE_NEAR, LINE_FADE_FAR, cam_dist);
    lines *= line_fade;

    // Intersection points near the camera
    float points = grid_points_mask(plane_pos, MINOR_GRID_STEP, MINOR_POINT_RADIUS, cam_dist);

    const vec3 line_color  = vec3(0.88, 0.92, 1.00);
    const vec3 point_color = vec3(0.88, 0.92, 1.00);

    float alpha = max(lines * 0.65, points * 0.90);
    if (alpha < ALPHA_EPSILON) discard;

    vec3 color = mix(line_color, point_color, clamp(points, 0.0, 1.0));
    frag_color = vec4(color, alpha);
}

#endif

