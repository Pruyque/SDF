#include <Windows.h>
#include "../../gldl.h"
#include <stdio.h>

#pragma comment(lib, "opengl32")
#include <vector>
#include <string>
struct program
{
   GLint p;
   ~program()
   {
      glDeleteProgram(p);
   }
   static GLint CreateShader(GLenum shader_type, const char *source)
   {
      GLint shader = glCreateShader(shader_type);
      glShaderSource(shader, 1, &source, 0);
      glCompileShader(shader);
      GLint status = 0;
      glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
      if (!status)
      {
         GLchar buffer[1024];
         GLsizei length = 1024;
         glGetShaderInfoLog(shader, 1024, &length, buffer);
         printf("%s\n", source);
         printf("%.*s\n", length, buffer);
         glDeleteShader(shader);
         return -1;
      }
      return shader;
   }
   static program CreateProgram(const char *vertex, const char *fragment)
   {
      program ret;
      GLint vertex_shader = CreateShader(GL_VERTEX_SHADER, vertex);
      GLint fragment_shader = CreateShader(GL_FRAGMENT_SHADER, fragment);
      ret.p = glCreateProgram();
      glAttachShader(ret.p, vertex_shader);
      glAttachShader(ret.p, fragment_shader);
      glLinkProgram(ret.p);
      GLint status;
      glGetProgramiv(ret.p, GL_LINK_STATUS, &status);
      glDeleteShader(vertex_shader);
      glDeleteShader(fragment_shader);
      if (!status)
      {
         GLchar buffer[1024];
         GLsizei length = 1024;
         glGetProgramInfoLog(ret.p, 1024, &length, buffer);
         printf("%.*s\n", length, buffer);
         glDeleteProgram(ret.p);
         ret.p = -1;
         return ret;
      }
      return ret;
   }
   void Use()
   {
      glUseProgram(p);
   }
};

struct Window
{
   HWND wnd;
   HDC dc;
   HGLRC rc;
   ATOM atom;
   bool debug = false;
   static LRESULT WndProc(HWND wnd, UINT msg, WPARAM wParam, LPARAM lParam)
   {
      if (msg == WM_CREATE)
      {
         LPCREATESTRUCT cs = (LPCREATESTRUCT)lParam;

         SetWindowLongPtr(wnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);

         SetWindowLong(wnd, GWL_STYLE, WS_VISIBLE);

         goto end;
      }

      end:
      return CallWindowProc(&DefWindowProc, wnd, msg, wParam, lParam);
   }
   static void GLCallback(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei size, const GLubyte *message ,const void *ptr)
   {
      printf("%.*s\n", size, message);
   }
   Window()
   {
      WNDCLASSA wc = { 0 };
      wc.lpszClassName = "OpenGL";
      wc.hInstance = GetModuleHandle(0);
      wc.hCursor = LoadCursor(0, IDC_ARROW);
      wc.lpfnWndProc = &Window::WndProc;
      atom = RegisterClassA(&wc);
   }
   bool Create(int width, int height, bool full_screen, const char *title = "OpenGL")
   {
      wnd = CreateWindowA((LPCSTR)atom, title, 0, 0, 0, width, height, 0, 0, 0, this);
      dc = GetDC(wnd);

      PIXELFORMATDESCRIPTOR pfd = { 0 };
      for (int cx = 1; DescribePixelFormat(dc, cx, sizeof(pfd), &pfd); cx++)
      {
         if (pfd.dwFlags & PFD_SUPPORT_OPENGL && pfd.dwFlags & PFD_DOUBLEBUFFER)
            SetPixelFormat(dc, cx, &pfd);
      }

      HGLRC rc = wglCreateContext(dc);
      wglMakeCurrent(dc, rc);

      if (debug)
      {

         GLint attribs[] = {
            WGL_CONTEXT_MAJOR_VERSION_ARB, 4,
            WGL_CONTEXT_MINOR_VERSION_ARB, 6,
            WGL_CONTEXT_FLAGS_ARB, WGL_CONTEXT_DEBUG_BIT_ARB,
            0,0
         };

         this->rc = wglCreateContextAttribsARB(dc, rc, attribs);
         if (!wglMakeCurrent(dc, this->rc))
         {
            printf("Could not make current the new rc\n");
         }
         GLint error;
         glDebugMessageCallback((GLDEBUGPROC)&Window::GLCallback, this);
         glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, 0, GL_TRUE);
         glEnable(GL_DEBUG_OUTPUT);
         glDebugMessageInsert(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 42, GL_DEBUG_SEVERITY_LOW, -1, "Debugging started");
      }
      else
         this->rc = rc;
      MoveWindow(wnd, 0, 0, width, height, TRUE);
      glViewport(0, 0, width, height);
      return true;
   }
   static bool Pump()
   {
      MSG msg;
      while (PeekMessage(&msg, 0, 0, 0, 1))
      {
         if (msg.message == WM_QUIT)
            return false;

         TranslateMessage(&msg);
         DispatchMessage(&msg);
      }
      return true;
   }
};

int main(void)
{
   Window wnd;
   wnd.debug = true;
   wnd.Create(512, 512, false);
   
   program p = program::CreateProgram(R"SHADER(
#version 460
layout (location=1) in vec2 pos;
out vec4 uv;

void main(void)
{
   uv = vec4(pos, 0, 1);
   gl_Position = uv;
}
)SHADER", R"SHADER(
#version 460

in vec4 uv;
layout (location=0) out vec4 color;

vec2 hash22(vec2 p)
{
	vec3 p3 = fract(vec3(p.xyx) * vec3(.1031, .1030, .0973));
    p3 += dot(p3, p3.yzx+33.33);
    return fract((p3.xx+p3.yz)*p3.zy);

}

vec2 center(vec2 g)
{
  
   return g + hash22(g);
}

float distance(vec3 x)
{
   vec2 pos = x.xy;
   float d = 100;
   for (int cx = 0; cx <= 1; cx ++)
      for (int cy = 0; cy <= 1; cy ++)
      {
         vec2 dx = floor(pos - (0.5).xx) + vec2(cx,cy);
         float t = length(x.xyz - vec3(center(dx), 0)) - 0.25;
         d = min(d, t);
      }
   return d;
}

vec3 normal(vec3 x)
{
      float s = distance(x);
      float fx = distance(x + vec3(0.001,0,0)) - s;
      float fy = distance(x + vec3(0,0.001,0)) - s;
      float fz = distance(x + vec3(0,0,0.001)) - s;

      return vec3(fx, fy, fz) * 1000;
}

void main(void)
{
   vec4 x = vec4(0,0,-10,1);
   vec4 d = vec4(uv.xy, 10, 0);
   d /= length(d);
   float s = 0;
   for (int cx = 0; cx < 10; cx ++)
   {
      s = distance(x.xyz);
      x += s * d;
   }
   if (s < 0.001)
   {
      vec3 norm = normal(x.xyz);

      float n = max(0, dot(-norm, d.xyz));

      color = vec4(n, n, 0, 0);
   }
   else
      color = vec4(0,0,0,0);

}
)SHADER");
   

   float pos[8] =
   {
      -1,-1,
      -1,1,
      1,-1,
      1,1
   };

   GLuint buffer;
   GLuint vao;

   glGenVertexArrays(1, &vao);
   glBindVertexArray(vao);
   p.Use();
   glGenBuffers(1, &buffer);
   glBindBuffer(GL_ARRAY_BUFFER, buffer);
   glBufferData(GL_ARRAY_BUFFER, sizeof(pos), pos, GL_DYNAMIC_COPY);
   glEnableVertexAttribArray(1);
   glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, 0);
   
   while (wnd.Pump())
   {
      glClear(GL_COLOR_BUFFER_BIT);


      glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
      glFlush();
      SwapBuffers(wnd.dc);
   }

}