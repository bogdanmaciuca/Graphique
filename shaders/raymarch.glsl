#version 450

#if defined(VS)

layout(location = 0) out vec2 v_frag_pos;

const vec2 quad_corners[6] = vec2[](
    vec2(-1.0, -1.0),
    vec2( 1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0,  1.0)
);

void main() {
    gl_Position = vec4(quad_corners[gl_VertexIndex], 0, 1);
    v_frag_pos = quad_corners[gl_VertexIndex];
}

#elif defined(FS)

layout(set = 3, binding = 0) uniform Camera {
    mat4 inv_proj;
    mat4 inv_view;
    mat4 view_proj;
};

layout(location = 0) in vec2 v_frag_pos;
layout(location = 0) out vec4 frag_color;

struct Ray {
    vec3 origin;
    vec3 dir;
};

Ray GetRay() {
    Ray r;
    r.origin = (inv_view * vec4(0, 0, 0, 1)).xyz;

    // v_frag_pos is already in normalized device coordinates
    vec4 clip_pos = vec4(v_frag_pos, -1, 1);
    vec4 view_h = inv_proj * clip_pos;
    vec3 view_pos = view_h.xyz / view_h.w;

    r.dir = normalize((inv_view * vec4(view_pos, 0.0)).xyz);

    return r;
}

float intersectSphere(vec3 ro, vec3 rd, vec3 center, float radius) {
    vec3 m = ro - center;
    float b = dot(m, rd);
    float c = dot(m, m) - radius * radius;

    // Exit early if ray origin is outside sphere and pointing away
    if (c > 0.0 && b > 0.0) {
        return -1.0;
    }

    float discr = b * b - c;
    if (discr < 0.0) {
        return -1.0;
    }

    float t = -b - sqrt(discr);

    // If t < 0.0, the ray started inside the sphere; use the far intersection
    if (t < 0.0) {
        t = -b + sqrt(discr);
    }

    return t >= 0.0 ? t : -1.0;
}

void main() {
    Ray ray = GetRay();

    vec3 center = vec3(0.0, 0.0, -3.0);
    float radius = 1.0;

    float tSphere = intersectSphere(ray.origin, ray.dir, center, radius);
    if (tSphere > 0.0) {
        vec3 hitPos = ray.origin + ray.dir * tSphere;
        vec3 normal = normalize(hitPos - center);
        vec3 lightDir = normalize(vec3(0.4, 1.0, 0.3));

        float diffuse = max(dot(normal, lightDir), 0.0);
        vec3 color = vec3(0.15) + vec3(0.85, 0.55, 0.35) * diffuse;
        frag_color = vec4(color, 1.0);

        vec4 clip = view_proj * vec4(hitPos, 1.0);
        gl_FragDepth = clip.z / clip.w;
    } else {
        frag_color = vec4(0.0);
        gl_FragDepth = 1.0;
    }
}

#endif

