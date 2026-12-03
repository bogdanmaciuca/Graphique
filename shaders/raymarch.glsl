#version 450

#if defined(VS)

void main() {

}

#elif defined(FS)

layout(set = 1, binding = 0) uniform UBO {
    mat4 inv_proj;
    mat4 inv_view;
};

#endif

