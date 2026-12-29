#version 460

in vec4 uv;
layout (location=0) out vec4 color;
layout (location=1) uniform float time;
vec2 hash22(vec2 p)
{
	vec3 p3 = fract(vec3(p.xyx) * vec3(.1031, .1030, .0973));
    p3 += dot(p3, p3.yzx+33.33);
    return fract((p3.xx+p3.yz)*p3.zy);

}

vec4 tree(vec3 x)
{
   vec2 g = x.xy;
   float d = 1e30;
   for (int cx = 0; cx <= 1; cx ++)
      for (int cy = 0; cy <= 1; cy ++)
      {
         vec2 box = floor(g - (0.5).xx) + vec2(cx,cy);
         vec3 pos = vec3(box + hash22(box), -0.35);

         float t = length(x - pos) - 0.25;

         d = min(d, t);
      }
   return vec4(0,1,0,d);
}

vec4 cmin(vec4 a, vec4 b)
{
   if (a.z < b.z)
      return a;
   else
      return b;
}

vec4 plane(vec3 x, float z)
{
   return vec4(1,0,0,x.z - z);
}

vec4 distance(vec3 x)
{
   vec4 d = tree(x);
   d = cmin(d, plane(x, -.2));
   return d;
}

vec3 normal(vec3 x)
{
      float s = distance(x).z;
      float fx = distance(x + vec3(0.001,0,0)).z - s;
      float fy = distance(x + vec3(0,0.001,0)).z - s;
      float fz = distance(x + vec3(0,0,0.001)).z - s;

      return vec3(fx, fy, fz) * 1000;
}

void main(void)
{
   vec4 x = vec4(0,0,-10,1).xzyw;
   vec4 d = vec4(uv.xy, 10, 0).xzyw;
   d /= length(d);
   x += vec4(0,time,0,0);
   float s = 0;
   for (int cx = 0; cx < 1000; cx ++)
   {
      s = distance(x.xyz).z;
      x += s * d;
   }
   if (s < 0.001)
   {
      vec3 norm = normal(x.xyz);

      float n = max(0, dot(-norm, d.xyz));

      vec4 q = distance(x.xyz);

      color = vec4(q.rgb, 0);
   }
   else
      color = vec4(0.25,s,1,0);
}