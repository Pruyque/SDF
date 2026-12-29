#version 460
layout (location=0) in vec2 pos;
out vec4 uv;

void main(void)
{
   uv = vec4(pos, 0, 1);
   gl_Position = uv;
}
