#include <Windows.h>
#include "../gldl.h"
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
   program &UpdateProgram(const char *vertex, const char *fragment)
   {
      glDeleteProgram(p);
      GLint vertex_shader = CreateShader(GL_VERTEX_SHADER, vertex);
      GLint fragment_shader = CreateShader(GL_FRAGMENT_SHADER, fragment);
      p = glCreateProgram();
      glAttachShader(p, vertex_shader);
      glAttachShader(p, fragment_shader);
      glLinkProgram(p);
      GLint status;
      glGetProgramiv(p, GL_LINK_STATUS, &status);
      glDeleteShader(vertex_shader);
      glDeleteShader(fragment_shader);
      if (!status)
      {
         GLchar buffer[1024];
         GLsizei length = 1024;
         glGetProgramInfoLog(p, 1024, &length, buffer);
         printf("%.*s\n", length, buffer);
         glDeleteProgram(p);
         p = 0;
         return *this;
      }
      return *this;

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
      printf("%.*s\r", size, message);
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
      wnd = CreateWindowA((LPCSTR)atom, title, 0, width, height, width, height, 0, 0, 0, this);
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
         glDebugMessageCallback((GLDEBUGPROC)&Window::GLCallback, this);
         glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, 0, GL_TRUE);
         glEnable(GL_DEBUG_OUTPUT);
         glDebugMessageInsert(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 42, GL_DEBUG_SEVERITY_LOW, -1, "Debugging started");
      }
      else
         this->rc = rc;
//      MoveWindow(wnd, 0, 0, width, height, TRUE);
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

struct mem_file
{
   const char *content;
   operator const char *()
   {
      return content;
   }
   HANDLE file;
   HANDLE mapping;
   mem_file(const char *name)
   {
      int retry = 10;
      do
      {
         file = CreateFileA(name, GENERIC_ALL, 0, 0, OPEN_EXISTING, 0, 0);
         if (file != INVALID_HANDLE_VALUE)
            break;
         Sleep(100);
      } while (retry--);
      if (file == INVALID_HANDLE_VALUE)
      {
         char message[1024];
         FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, 0, GetLastError(), 0, message, 1024, 0);
         printf("Error: %s\n", message);
         throw "File not found";
      }
      int size = GetFileSize(file, 0);
      mapping = CreateFileMappingA(file, 0, PAGE_READONLY, 0, size, 0);
      content = (char *)MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, size);
   }
   ~mem_file()
   {
      UnmapViewOfFile(content);
      CloseHandle(mapping);
      CloseHandle(file);
   }
};

int main(void) try
{
   Window wnd;
   wnd.debug = true;
   wnd.Create(512, 512, false);

   char cwd[MAX_PATH];
   GetCurrentDirectoryA(MAX_PATH, cwd);
   HANDLE monitor = FindFirstChangeNotificationA(cwd, FALSE, FILE_NOTIFY_CHANGE_LAST_WRITE);


   program p = program::CreateProgram(mem_file("vertex.shader"), mem_file("fragment.shader"));
   
   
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
   glEnableVertexAttribArray(0);
   glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
   float time = 0;
   float time0 = GetTickCount64() / 1000.f;

   while (wnd.Pump())
   {
      time = GetTickCount64() / 1000.f - time0;
      glUniform1f(1, time);
      glClear(GL_COLOR_BUFFER_BIT);


      glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
      glFlush();
      SwapBuffers(wnd.dc);

      if (WAIT_OBJECT_0 == WaitForSingleObject(monitor, 0))
      {
         printf("\nChange!\n");
         glUseProgram(0);
         p.UpdateProgram(mem_file("vertex.shader"), mem_file("fragment.shader")).Use();
         FindNextChangeNotification(monitor);
      }

   }

}
catch (const char *error)
{
   printf("%s\n", error);
}