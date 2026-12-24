#version 450

#if defined(VS)

#define HALF_EXTENT 50.0

layout(location = 0) out vec2 v_clip_pos;

const vec2 quad_corners[6] = vec2[](
    vec2(-1.0, -1.0),
    vec2( 1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0,  1.0)
);

void main() {
    vec2 pos = quad_corners[gl_VertexIndex];

    v_clip_pos = pos;
    gl_Position = vec4(pos, 0.0, 1.0);
}

#elif defined(FS)

// World units
#define STEP_MINOR     0.1
#define STEP_MAJOR     1.6

// Pixels
#define POINT_AA       1.0
#define LINE_AA        1.0

layout(set = 3, binding = 0) uniform Camera {
    mat4 inv_view_proj;
    mat4 view_proj;
    vec3 camera_pos;
    vec2 resolution;
};

layout(set = 3, binding = 1) uniform Settings {
    vec4  line_color;
    float line_width;
    float line_fade_near;
    float line_fade_far;
    vec4  point_color;
    float point_radius;
    float point_fade_near;
    float point_fade_far;
};

layout(location = 0) in vec2 v_clip_pos;
layout(location = 0) out vec4 frag_color;

struct Ray {
    vec3 origin;
    vec3 dir;
};

Ray GetRay() {
    Ray r;
    r.origin = camera_pos;

    vec4 p_h = inv_view_proj * vec4(v_clip_pos, 0.0, 1.0);
    vec3 p = p_h.xyz / p_h.w;

    r.dir = normalize(p - camera_pos);

    return r;
}

vec3 WorldToNDC(vec3 world_pos) {
    vec4 clip = view_proj * vec4(world_pos, 1.0);
    return clip.xyz / clip.w;
}

float SmoothRange(float minVal, float maxVal, float feather, float x) {
    float rise = smoothstep(minVal - feather, minVal + feather, x);
    float fall = 1.0 - smoothstep(maxVal - feather, maxVal + feather, x);
    return rise * fall;
}

vec4 GetColorFromPoints(vec3 hit) {
    vec2 nearest_xz = round(hit.xz / STEP_MINOR) * STEP_MINOR;
    vec3 point = vec3(nearest_xz.x, 0, nearest_xz.y);

    vec2 point_ndc = WorldToNDC(point).xy;
    vec2 hit_ndc = WorldToNDC(hit).xy;

    vec2 diff_px = (hit_ndc - point_ndc) * resolution * 0.5;
    float d_px = length(diff_px);

    float v = 1.0 - smoothstep(point_radius - POINT_AA, point_radius + POINT_AA, d_px);
    float opacity = SmoothRange(point_fade_near, point_fade_far, 1.0, length(camera_pos - hit));

    return vec4(point_color.xyz, point_color.w * v * opacity);
}

vec4 GetColorFromLines(vec3 hit) {
    vec2 coord = hit.xz / STEP_MAJOR;
    vec2 fw = max(fwidth(coord), vec2(1e-5));

    // Distance to nearest grid line in grid-cell units, then converted to pixels
    vec2 dist_cells = abs(fract(coord - 0.5) - 0.5);
    vec2 dist_px_2d = dist_cells / fw;
    float d_px = min(dist_px_2d.x, dist_px_2d.y);

    float half_w = line_width * 0.5;
    float aa = max(LINE_AA, 0.5);
    float v = 1.0 - smoothstep(half_w - aa, half_w + aa, d_px);

    // Suppress moire when grid cells become too dense on screen
    float max_fw = max(fw.x, fw.y);
    float density_fade = 1.0 - smoothstep(0.25, 0.5, max_fw);

    float dist_cam = length(camera_pos - hit);
    float opacity = SmoothRange(line_fade_near, line_fade_far, 1.0, dist_cam);

    float alpha = line_color.w * v * density_fade * opacity;
    return vec4(line_color.xyz, alpha);
}

void main() {
    Ray r = GetRay();

    if (abs(r.dir.y) < 1e-5) discard;
    float t = -r.origin.y / r.dir.y;
    if (t <= 0.0) discard;

    vec3 hit = r.origin + r.dir * t;

    vec4 points = GetColorFromPoints(hit);
    vec4 lines  = GetColorFromLines(hit);

    // Straight-alpha "over" compositing (points on top of lines)
    float out_a = points.a + lines.a * (1.0 - points.a);
    vec3  out_rgb = (points.rgb * points.a + lines.rgb * lines.a * (1.0 - points.a))
                    / max(out_a, 1e-5);

    frag_color = vec4(out_rgb, out_a);
    gl_FragDepth = WorldToNDC(hit).z;
}

#endif
