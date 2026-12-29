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
   if (a.w < b.w)
      return a;
   else
      return b;
}

float wave(vec2 x)
{
   float q = hash22(floor(x)).x * 2 - 1;
   vec2 f = fract(x);
   vec2 s = sign(fract(x/2) - 0.5);
   
   f = min(f,1-f);

   float a = 4 - 16 * q;
   float b = 12 * q - 4;

   vec2 y = s * ((a * f + b) * f + 1) * f;

   return y.x * y.y;
}

vec2 rot(vec2, float,float);
float noise(vec2 x, int m)
{
   float i = 0;
   for (int cx = 0; cx < m; cx ++)
      i += wave(rot(vec2(100, 100) + uv.xy * pow(2,cx), cx + 1, 1))/pow(2,cx+1);
   return i;
}

vec2 rot(vec2 x, float a, float b)
{
   float cc = a*a+b*b;
   float aa = (a*a-b*b) / cc;
   float bb = (2 * a * b) / cc;

   mat2 r = mat2(aa,bb,-bb,aa);
   return r * x;
}


vec4 plane(vec3 x, float z)
{
   return vec4(1,0,0,x.z - z - noise(x.xy, 8));
}

vec4 distance(vec3 x)
{
   vec4 d = vec4(0,0,0,1e10);
//   vec4 d = tree(x);
   d = cmin(d, plane(x, -.3));
   return d;
}

vec3 normal(vec3 x)
{
      float s = distance(x).w;
      float fx = distance(x + vec3(0.001,0,0)).w - s;
      float fy = distance(x + vec3(0,0.001,0)).w - s;
      float fz = distance(x + vec3(0,0,0.001)).w - s;

      vec3 n = vec3(fx,fy,fz);

      return n / length(n);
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
      s = distance(x.xyz).w;
      x += s * d;
   }
   if (s < 0.001)
   {
      vec3 norm = normal(x.xyz);

      float n = max(0, dot(-norm, vec3(0,0.7,-.7)));

      vec4 q = distance(x.xyz);

      color = vec4(norm, 0);
   }
   else
   {
   float i= noise(uv.xy, 8);
   color = vec4(0.25,i*0.5+0.5,1,0);
   }
}