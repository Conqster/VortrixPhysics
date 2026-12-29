// Part of Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#include <SampleFramework/SampleFramework.h>
#include "ApplicationWindow.h"

#include "SampleFramework/VxGLPlatform.h"

#include "Vortrix/Core/Profiler.h"

#include "SampleFramework/Input/InputSystem.h"

unsigned int ApplicationWindow::mWindowWidth;
unsigned int ApplicationWindow::mWindowHeight;


void QuickErrorCallback(int error, const char* desc)
{
	fprintf(stderr, "GLFW ERROR %d: %s\n", error, desc);
}



//void QuickDebugCallback(GLenum src, GLenum type,
//	GLuint id, GLenum severity,
//	GLsizei length, const GLchar* msg,
//	const void* user_param)
//{
//	if (severity == GL_DEBUG_SEVERITY_NOTIFICATION)
//		return;
//	printf("OpenGL DEBUG: %s\n", msg);
//}

//---------------------------------------------------------------------
#define ANSI_RED_COLOUR "\033[1;31m"	   //4
#define ANSI_GREEN_COLOUR "\033[1;32m"	   //2
#define ANSI_YELLOW_COLOUR "\033[1;33m"	   //3
#define ANSI_BLUE_COLOUR "\033[1;34m"      //1
#define ANSI_RESET_COLOUR "\033[0m"


enum class SeverityLvl : uint8_t
{
	High = 3,
	Meduim = 2,
	Low = 1,
	Notification = 0
};


constexpr const char* GL_SeverityEnumToText(GLenum severity)
{
	switch (severity)
	{
	case GL_DEBUG_SEVERITY_NOTIFICATION: return "GL_DEBUG_NOTIFICATION";
	case GL_DEBUG_SEVERITY_MEDIUM: return "GL_DEBUG_WARNING";
	case GL_DEBUG_SEVERITY_LOW: return "GL_DEBUG_MINOR_ISSUE";
	case GL_DEBUG_SEVERITY_HIGH: return "GL_DEBUG_ERROR";
	default: return "GL_DEBUG_UNKNOWN";
	}
}

constexpr const char* GL_TypeEnumToText(GLenum type)
{
	switch (type)
	{
	case GL_DEBUG_TYPE_ERROR: return "API or shader error";
	case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: return "Using deprecated features";
	case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR: return "Undefined behaviour";
	case GL_DEBUG_TYPE_PORTABILITY: return "Non-portable use (vendor-specific feature)";
	case GL_DEBUG_TYPE_PERFORMANCE: return "Performance warning";
	case GL_DEBUG_TYPE_OTHER: return "Misc driver message";
	case GL_DEBUG_TYPE_MARKER: return "Debug marker by application";
	case GL_DEBUG_TYPE_PUSH_GROUP: return "Group push event";
	case GL_DEBUG_TYPE_POP_GROUP: return "Group pop event";
	default: return "Unknown";
	}
}


constexpr const char* GL_SourceEnumToText(GLenum src)
{
	switch (src)
	{
	case GL_DEBUG_SOURCE_API: return "OpenGL API";
	case GL_DEBUG_SOURCE_WINDOW_SYSTEM: return "Window system";
	case GL_DEBUG_SOURCE_SHADER_COMPILER: return "shader compiler";
	case GL_DEBUG_SOURCE_THIRD_PARTY: return "Third party/driver";
	case GL_DEBUG_SOURCE_APPLICATION: return "Custom Application";
	case GL_DEBUG_SOURCE_OTHER: return "Misc driver source";
	default: return "Unknown";
	}
}


inline constexpr const char* ANSI_GL_DebugCol(GLenum severity)
{
	switch (severity)
	{
	case GL_DEBUG_SEVERITY_NOTIFICATION: return ANSI_BLUE_COLOUR;
	case GL_DEBUG_SEVERITY_LOW: return ANSI_GREEN_COLOUR;
	case GL_DEBUG_SEVERITY_MEDIUM: return ANSI_YELLOW_COLOUR;
	case GL_DEBUG_SEVERITY_HIGH: return ANSI_RED_COLOUR;
	default: return ANSI_GREEN_COLOUR;
	}
}

bool ApplicationWindow::sSupportsBindless = false;

void APIENTRY ErrorMessageCallback(GLenum source, GLenum type, GLuint /*id*/,
	GLenum severity, GLsizei /*length*/,
	const GLchar* message, const void*)
{

	std::cout << ANSI_GL_DebugCol(severity) << "GL Debug [" << GL_SeverityEnumToText(severity) <<
		"] (" << GL_SourceEnumToText(source) << ": " << GL_TypeEnumToText(type) <<
		"): " << message << ".\n" << ANSI_RESET_COLOUR;
}

bool ApplicationWindow::Init(const char* base_name, const WindowSpecification& win_spec, bool full_screen, const char* name_detail)
{
	mBaseTitle = base_name;

#if defined(VX_PLATFORM_LINUX)
	glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
	//glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_WAYLAND);
#endif // defined(VX_PLATFORM_LINUX)

	if (!glfwInit())
	{
		VX_LOG_ERROR("Failed to initialise GLFW!!!!!!");
		return false;
	}
	 

	mWindowWidth = win_spec.windowSize[0];
	mWindowHeight = win_spec.windowSize[1];

	int win_pos_x = win_spec.windowPos[0];
	int win_pos_y = win_spec.windowPos[1];

	if (win_spec.centerWindow)
	{
		if(win_pos_x == -1 || win_pos_y == -1)
		{
			win_pos_x = 0;
			win_pos_y = 0;
		}
		//get screen size
#ifdef VX_PLATFORM_WINDOWS
		int screen_width = GetSystemMetrics(SM_CXSCREEN);
		int screen_height = GetSystemMetrics(SM_CYSCREEN);

		int hw = static_cast<int>(static_cast<float>(screen_width) * 0.5f);
		int hh = static_cast<int>(static_cast<float>(screen_height) * 0.5f);

		int win_hw = static_cast<int>(static_cast<float>(win_spec.windowSize[0]) * 0.5f);
		int win_hh = static_cast<int>(static_cast<float>(win_spec.windowSize[1]) * 0.5f);

		win_pos_x = hw - win_hw;
		win_pos_y = hh - win_hh;
#else
		VX_ASSERT(false);
#endif //VX_PLATFORM_WINDOWS

	}


	if (!CreateDisplayWindow((std::string(base_name) + name_detail).c_str(), full_screen))
		return false;


	int frame_top_egde;
	int frame_left_egde;
	glfwGetWindowFrameSize(mWindow, &frame_left_egde, &frame_top_egde, nullptr, nullptr);
	if (win_pos_x != 0 && win_pos_y != 0)
		glfwSetWindowPos(mWindow, win_pos_x + frame_left_egde, win_pos_y + frame_top_egde);

	glfwSwapInterval(int(mVSync));

	glfwSetInputMode(mWindow, GLFW_CURSOR, (mLockCursor) ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
#ifndef VX_PLATFORM_WINDOWS
	if (glfwRawMouseMotionSupported())
	{
		VX_LOG_INFO("Disabling raw mouse motion");
		glfwSetInputMode(mWindow, GLFW_RAW_MOUSE_MOTION, GLFW_FALSE);
		//glfwSetInputMode(mWindow, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
	}
#endif //VX_PLATFORM_WINDOWS
	glfwSetFramebufferSizeCallback(mWindow, OnWindowResizeCallback);
	glfwSetWindowPosCallback(mWindow, OnWindowPosCallback);
	glfwSetWindowIconifyCallback(mWindow, OnWindowMinimisedCallback);
	glfwSetWindowUserPointer(mWindow, this);

	///quick test 
	// glfwSetWindowFocusCallback(mWindow, 
	// 	[](GLFWwindow* win, int focused)
	// {
	// 	if(!focused)	
	// 	{
	// 		glfwSetInputMode(win, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
	// 	}
	// });

	VX_LOG_INFO("OpenGL version supported: ", (const char*)(glGetString(GL_VERSION)));

	GLenum GlewInitResult = glewInit();
	VX_LOG_INFO("GLEW result ", (unsigned int)GlewInitResult);
	VX_LOG_INFO("GLEW version: ", reinterpret_cast<const char*>(glewGetString(GLEW_VERSION)));

	{
		[[maybe_unused]] int platform = glfwGetPlatform();
		VX_LOG_INFO("GLFW platform: ", 
		platform == GLFW_PLATFORM_WAYLAND ? "Wayland" : 
		platform == GLFW_PLATFORM_X11 ? "X11" :
		platform == GLFW_PLATFORM_WIN32 ? "WIN32" : "Other");
	}

	//int glfw_ver[3];
	//glfwGetVersion(/*major*/&glfw_ver[2], /*minor*/&glfw_ver[1], /*rev*/&glfw_ver[0]);
	//VX_LOG_INFO("GLFW ver: ", glfw_ver[2], ".", glfw_ver[1], ".", glfw_ver[0]);
	VX_LOG_INFO("GLFW ver: ", glfwGetVersionString());

	if (GlewInitResult != GLEW_OK && GlewInitResult != 4)
	{
		[[maybe_unused]] const GLubyte* err_msg = glewGetErrorString(GlewInitResult);
		VX_LOG_ERROR("Glew Init failed. Err Code", 
			static_cast<unsigned int>(GlewInitResult),
			", ERROR: ", reinterpret_cast<const char*>(err_msg));
		glfwDestroyWindow(mWindow);
		glfwTerminate();
		return false;
	}

	bool bindless_tex_was_support = glfwExtensionSupported("GL_ARB_bindless_texture");
	if(!bindless_tex_was_support)
	{
		VX_LOG_INFO("GL_ARB_bindless_texture was not supported");
		bindless_tex_was_support = glfwExtensionSupported("GL_NV_bindless_texture");
	}

	(bindless_tex_was_support) ? VX_LOG_INFO("Device supports bindless_texture") : VX_LOG_INFO("Device doesnt supports bindless_texture");
	sSupportsBindless = (win_spec.disableBindlessSupport) ? false : bindless_tex_was_support;
	VX_ASSERT_WARN(!win_spec.disableBindlessSupport, "Bindless Support was disabled");
	VX_ASSERT_WARN(bindless_tex_was_support, "GL_ARB_bindless_texture not supported");

	
	if(win_spec.iconPixel)
	{
		GLFWimage img;
		img.width = win_spec.iconWidth;
		img.height = win_spec.iconHeight;
		img.pixels = win_spec.iconPixel;
		glfwSetWindowIcon(mWindow, 1, &img);
	}
	
	//unsigned char pixels[16 * 16 * 4];


	if (win_spec.cursorIconPixel)
	{
		GLFWimage image;
		image.width = win_spec.cursorIconWidth;
		image.height = win_spec.cursorIconHeight;
		image.pixels = (unsigned char*)win_spec.cursorIconPixel;
		mCameraModeCursor = glfwCreateCursor(&image, 0, 0);
	}
	else
	{
		const int w = 32, h = 32;
		unsigned char pixels[w * h * 4];//16x16 x 4(rgba)
		memset(pixels, 0xff, sizeof(pixels));

		GLFWimage image;
		image.width = w;
		image.height = h;
		image.pixels = (unsigned char*)pixels;
		mCameraModeCursor = glfwCreateCursor(&image, 0, 0);
	}

	if (!mCameraModeCursor)
		VX_LOG_ERROR("Failed to create cursor image");

	glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);

	glEnable(GL_DEBUG_OUTPUT);
	glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
	glDebugMessageCallback(ErrorMessageCallback, nullptr);

	if (full_screen != IsFullScreen()) FullScreen(full_screen);
	if (!full_screen && win_spec.maximise) Maximise();

	return true;
}

void ApplicationWindow::ToggleLockCursor()
{
	LockCursor(!mLockCursor);
}

void ApplicationWindow::LockCursor(bool state)
{
	mLockCursor = state;
	if (!mLockCursor)
		glfwSetInputMode(mWindow, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
	else
	{
		glfwSetInputMode(mWindow, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

#ifndef VX_PLATFORM_WINDOWS
		double x, y;
		glfwGetCursorPos(mWindow, &x, &y);
		//	VX_LOG_INFO("Inital disabled pos: ", x, ", ", y);
		InputSystem::EventHandler::Instance().ForceMouseDt(float(-x), float(-y)); //cancel out any input

		if (glfwRawMouseMotionSupported())
		{
			VX_LOG_INFO("Disabling raw mouse motion");
			glfwSetInputMode(mWindow, GLFW_RAW_MOUSE_MOTION, GLFW_FALSE);
			//glfwSetInputMode(mWindow, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
		}

		const char* err_desc;
		if (glfwGetError(&err_desc) != GLFW_NO_ERROR)
			VX_LOG_INFO("error occured during cursor toggle: ", err_desc);

#endif //VX_PLATFORM_WINDOWS
	}
}

void ApplicationWindow::UseCameraModeCursorIcon(bool v)
{
	glfwSetCursor(mWindow, (v) ? mCameraModeCursor : nullptr);
}

void ApplicationWindow::ChangeWindowTitle(const char* name)
{
	glfwSetWindowTitle(mWindow, name);
}

const char* ApplicationWindow::FullTitle() const
{
	return glfwGetWindowTitle(mWindow);
}

void ApplicationWindow::SetVSync(bool value)
{
	if (mVSync != value)
	{
		mVSync = value;
		glfwSwapInterval(int(mVSync));
	}
}

vx::Vec2 ApplicationWindow::MouseCursorPosition() const
{
	double x, y;
	glfwGetCursorPos(mWindow, &x, &y);
	return vx::Vec2(static_cast<float>(x), static_cast<float>(y));
}

vx::Vec2 ApplicationWindow::ComputePosition() const
{
	int x, y;
	glfwGetWindowPos(mWindow, &x, &y);
	return vx::Vec2(float(x), float(y));
}

void ApplicationWindow::FlushAndSwapBuffer()
{
	glfwSwapBuffers(mWindow);
	glfwPollEvents();
}

void ApplicationWindow::SwapBuffer() const
{
	VX_VARIABLE_PROFILE_FUNCTION();
	glfwSwapBuffers(mWindow);
}

void ApplicationWindow::PollEvents() const
{
	VX_VARIABLE_PROFILE_FUNCTION();
	glfwPollEvents();
}

bool ApplicationWindow::ProgramActive() const
{
	return !glfwWindowShouldClose(mWindow);
}

bool ApplicationWindow::Maximise()
{
	VX_ASSERT_WARN_RETURN(mWindow != nullptr, false, "Non existing window handle to maximise");

	glfwMaximizeWindow(mWindow);
	return true;
}

bool ApplicationWindow::Maximised() const
{
	int maximised = glfwGetWindowAttrib(mWindow, GLFW_MAXIMIZED);
	return (maximised == GLFW_TRUE);
}

void ApplicationWindow::Close()
{
	glfwSetWindowShouldClose(mWindow, true);
}

void ApplicationWindow::Destroy() const
{
	glfwDestroyCursor(mCameraModeCursor);
	glfwDestroyWindow(mWindow);
	glfwTerminate();
}



bool ApplicationWindow::CreateDisplayWindow(const char* name, bool /*full_screen*/)
{
	mWindow = glfwCreateWindow(mWindowWidth, mWindowHeight, name, nullptr, nullptr);

	const char* err_desc;
	if (!mWindow)
	{
		glfwGetError(&err_desc);
		VX_LOG_ERROR("Failed to create GLFW Window: ", err_desc);
		glfwTerminate();
		return false;
	}

	VX_LOG_INFO("Successfully create window");

	glfwMakeContextCurrent(mWindow);

	return true;
}

bool ApplicationWindow::InitGraphicsInterface()
{
	//opengl hint for glfw
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	//glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
	return false;
}

int ApplicationWindow::ComputeWindowCurrentMonitorIdx() const
{
	int win_x, win_y;
	glfwGetWindowPos(mWindow, &win_x, &win_y);

	int num_monitors;
	GLFWmonitor** monitors = glfwGetMonitors(&num_monitors);

	int best = -1;
	int best_overlap = 0;

	for (size_t i = 0; i < (size_t)num_monitors; i++)
	{
		GLFWmonitor* curr_monitor = monitors[i];
		const GLFWvidmode* mode = glfwGetVideoMode(curr_monitor);
		int mx, my;
		glfwGetMonitorPos(curr_monitor, &mx, &my);

		int width =mode->width, height = mode->height;

		//compute overlap area btw window rect and monitor rect
		int x1 = vx::Max(win_x, mx);
		int y1 = vx::Max(win_y, my);
		int x2 = vx::Min(win_x + int(mWindowWidth), mx + width);
		int y2 = vx::Min(win_y + int(mWindowHeight), my + height);

		int overlap = vx::Max(0, x2 - x1) * vx::Max(0, y2 - y1);
		if (overlap > best_overlap)
		{
			best_overlap = overlap;
			best = static_cast<int>(i);
		}
	}
	return int(best);
}

void ApplicationWindow::FullScreen(bool value)
{
	if (IsFullScreen() != value)
	{

		///cache old pos & size 
		static int win_x = 0, win_y = 0,
			width = 1280, height = 720;

		if (value == false)
		{
			glfwSetWindowMonitor(mWindow, nullptr,
				win_x, win_y,
				width, height, 0);

			return;
		}

		int curr_monitor_idx = ComputeWindowCurrentMonitorIdx();
		GLFWmonitor* curr_monitor;
		if (curr_monitor_idx == -1)
			curr_monitor = glfwGetPrimaryMonitor();
		else
		{
			int num_monitors;
			GLFWmonitor** monitors = glfwGetMonitors(&num_monitors);
			curr_monitor = monitors[curr_monitor_idx];
		}

		/// cache old data
		glfwGetWindowPos(mWindow, &win_x, &win_y);
		glfwGetWindowSize(mWindow, &width, &height);

		const GLFWvidmode* mode = glfwGetVideoMode(curr_monitor);
		glfwSetWindowMonitor(mWindow, curr_monitor,
			0, 0,
			mode->width, mode->height, mode->refreshRate);
	}
}

bool ApplicationWindow::IsFullScreen() const
{
	GLFWmonitor* monitor = glfwGetWindowMonitor(mWindow);
	return (monitor != nullptr);
}

void ApplicationWindow::OnWindowResizeCallback(GLFWwindow* window, int width, int height)
{
	ApplicationWindow* win = (ApplicationWindow*)(glfwGetWindowUserPointer(window));
	if (!win) return;

	mWindowHeight = height;
	mWindowWidth = width;

	if (width <= 0 || height <= 0)
	{
		win->mMinimised = true;
		return;
	}
	
	win->mMinimised = false;

	if (win->mWindowResizeListener)
		win->mWindowResizeListener(width, height);
}

void ApplicationWindow::OnWindowPosCallback(GLFWwindow* /*window*/, int, int)
{
	//if (ApplicationWindow* win = (ApplicationWindow*)glfwGetWindowUserPointer(window))
	//{
	//	//win->mWindowPos[0] = x;
	//	//win->mWindowPos[1] = y;

	//}
}

void ApplicationWindow::OnWindowMinimisedCallback(GLFWwindow* window, int iconified)
{
	if (ApplicationWindow* win = (ApplicationWindow*)glfwGetWindowUserPointer(window))
		win->mMinimised = (iconified == GLFW_TRUE) ? true : false;
	VX_LOG_INFO("Minimised: ", iconified);
}
