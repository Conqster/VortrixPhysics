// Part of Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once
#include "Vortrix/Core/Core.h"
#include "Vortrix/Core/NonCopyable.h"

#include "Vortrix/Maths/Common.h"

#include <array>
#include <string_view>

struct GLFWwindow;
namespace InputSystem
{
	constexpr int NUM_ACTIONS = 2; //PRESS -- RELEASE 
	constexpr int NUM_KEYS = 1024;

	enum class InputMode : int
	{
		Release = 0,
		Press = 1
	};

	class EventHandler : public vx::NonCopyable
	{
	public:
		static inline EventHandler& Instance()
		{
			static EventHandler inst;
			return inst;
		}
		void CreateCallbacks(GLFWwindow* window);

		void FlushFrameInputs();

		void ForceMouseDt(float x, float y)
		{
			mMouseDt[0] = x, mMouseDt[1] = y;
		}
	private:
		EventHandler() {}
		bool mKeys[NUM_KEYS][NUM_ACTIONS] = { {false} };
		float mMouseDt[2] = {0.0f};
		[[maybe_unused]] bool mMouseMoved = false;
		float mScroll[2] = { 0.0f };

		//utility key repeating key over frame
		bool mHeldKey[NUM_KEYS / 2] = { false };

		static void KeyboardInputCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
		static void MouseCursorInputCallback(GLFWwindow* window, double x_pos, double y_pos);
		static void MouseButtonInputCallback(GLFWwindow* window, int button, int action, int mods);
		static void MouseScrollInputCallback(GLFWwindow* window, double x_offset, double y_offset);

		friend class Input;
	};

	enum class InputAxis;
	enum class InputKeyCode;
	class Input
	{
	public:
		/// <summary>
		/// Returns true during the frame user presses the key identified by InputKeyCode
		/// </summary>
		/// <param name="key"></param>
		/// <returns></returns>
		static bool GetKeyDown(InputKeyCode key);
		/// <summary>
		/// Returns true during the frame user releases the key identified by InputKeyCode
		/// </summary>
		/// <param name="key"></param>
		/// <returns></returns>
		static bool GetKeyUp(InputKeyCode key);
		/// <summary>
		/// Returns true while the user hold the key identified by InputKeyCode
		/// </summary>
		/// <param name="key"></param>
		/// <returns></returns>
		static bool GetKey(InputKeyCode key);
		static bool GetMouse(InputKeyCode key);
		static bool GetMousePressed(InputKeyCode key);
		static float GetMouseAxisFloat(InputAxis axis);
		static vx::Vec2 GetMouseAxisDt();

		static float GetScrollWheel();
	};


	enum class InputAxis : int
	{
		Vertical = 0,
		Horizontal = 1,
	};// InputAxis enum class

	




	//replica of GLFW input
#define KEY_CODES(X) \
		X(Space, 32)		\
		X(Apostrophe,39)	\
		X(Comma,44)			\
		X(Minus,45)			\
		X(Period ,46)			\
		X(Slash ,47)			\
		X(Keypad0, 48)			\
		X(Keypad1, 49)			\
		X(Keypad2, 50)			\
		X(Keypad3, 51)			\
		X(Keypad4, 52)			\
		X(Keypad5, 53)			\
		X(Keypad6, 54)			\
		X(Keypad7, 55)			\
		X(Keypad8, 56)			\
		X(Keypad9, 57)			\
		X(Semicolon, 59)			\
		X(Equal, 61)			\
		X(A, 65)			\
		X(B, 66)			\
		X(C, 67)			\
		X(D, 68)			\
		X(E, 69)			\
		X(F, 70)			\
		X(G, 71)			\
		X(H, 72)			\
		X(I, 73)			\
		X(J, 74)			\
		X(K, 75)			\
		X(L, 76)			\
		X(M, 77)			\
		X(N, 78)			\
		X(O, 79)			\
		X(P, 80)			\
		X(Q, 81)			\
		X(R, 82)			\
		X(S, 83)			\
		X(T, 84)			\
		X(U, 85)			\
		X(V, 86)			\
		X(W, 87)			\
		X(X, 88)			\
		X(Y, 89)			\
		X(Z, 90)			\
		X(LeftBracket, 91)			\
		X(Backslash, 92)			\
		X(RightBracket, 93)			\
		X(GraveAccent, 96)			\
		X(Mouse0, 0)			\
		X(Mouse1, 1)			\
		X(Mouse2, 2)			\
		X(Mouse3, 3)			\
		X(Mouse4, 4)			\
		X(Mouse5, 5)			\
		X(Mouse6, 6)			\
		X(Escape, 256)		\
		X(Enter, 257)		\
		X(Tab, 258)		\
		X(Backspace, 259)		\
		X(Insert, 260)		\
		X(Delete, 261)		\
		X(RightArrow, 262)		\
		X(LeftArrow, 263)		\
		X(DownArrow, 264)		\
		X(UpArrow, 265)		\
		X(PageUp, 266)		\
		X(PageDown, 267)		\
		X(Home, 268)		\
		X(End, 269)		\
		X(CapsLock, 280)		\
		X(ScrollLock, 281)		\
		X(NumLock, 282)		\
		X(PrintScreen, 283)		\
		X(Pause, 284)		\
		X(F1, 290)		\
		X(F2, 291)		\
		X(F3, 292)		\
		X(F4, 293)		\
		X(F5, 294)		\
		X(F6, 295)		\
		X(F7, 296)		\
		X(F8, 297)		\
		X(F9, 298)		\
		X(F10, 299)		\
		X(F11, 300)		\
		X(F12, 301)		\
		X(F13, 302)		\
		X(F14, 303)		\
		X(F15, 304)		\
		X(F16, 305)		\
		X(F17, 306)		\
		X(F18, 307)		\
		X(F19, 308)		\
		X(F20, 309)		\
		X(F21, 310)		\
		X(F22, 311)		\
		X(F23, 312)		\
		X(F24, 313)		\
		X(F25, 314)		\
		X(KP_0, 320)		\
		X(KP_1, 321)		\
		X(KP_2, 322)		\
		X(KP_3, 323)		\
		X(KP_4, 324)		\
		X(KP_5, 325)		\
		X(KP_6, 326)		\
		X(KP_7, 327)		\
		X(KP_8, 328)		\
		X(KP_9, 329)		\
		X(KP_DECIMAL, 330)		\
		X(KP_DIVIDE, 331)		\
		X(KP_MULTIPLY, 332)		\
		X(KP_SUBTRACT, 333)		\
		X(KP_ADD, 334)		\
		X(KP_ENTER, 335)		\
		X(KP_EQUAL, 336)		\
		X(LeftShift, 340)		\
		X(LeftControl, 341)		\
		X(LeftAlt, 342)		\
		X(LeftSuper, 343)		\
		X(RightShift, 344)		\
		X(RightControl, 345)		\
		X(RightAlt, 346)		\
		X(RightSuper, 347)		\
		X(Menu, 348)		

enum class InputKeyCode : int
{
#define X(name, code) name = code,
	KEY_CODES(X)
#undef X


	MouseLeftButton = Mouse0,
	//MouseRightButton = int(Mouse1),
	MouseRightButton = Mouse1,
	MouseMiddleButton = Mouse2
};

//static_assert();

enum class InputKeyIndex : vx::uint16//vx::uint16
{
#define X(name, code) name,
	KEY_CODES(X)
#undef X

	Count
};

constexpr std::array<std::string_view, static_cast<size_t>(InputKeyIndex::Count)> IKeyCodeNames =
{
#define X(name, code) #name,
	KEY_CODES(X)
#undef X
};

constexpr std::array<const char*, static_cast<size_t>(InputKeyIndex::Count)> IKeyCodeNamesChar =
{
#define X(name, code) #name,
	KEY_CODES(X)
#undef X
};


namespace internals{
	constexpr std::array<InputKeyCode, static_cast<size_t>(InputKeyIndex::Count)> IKeyIndexToCodeMap =
	{
	#define X(name, code) InputKeyCode::name,
		KEY_CODES(X)
	#undef X
	};

	static constexpr vx::uint16 kInvalidKeyCodeSlot = vx::uint16(-1);
	constexpr auto IKeyCodeToIndexMap = []()
	{
		std::array<vx::uint16, 349> temp{};
		//temp.fill(kInvalidKeyCodeSlot);

		for (auto& v : temp)
			v = kInvalidKeyCodeSlot;

#define X(name, code) temp[code] = static_cast<vx::uint16>(InputKeyIndex::name);
		KEY_CODES(X)
#undef X
		return temp;
	}();
}


constexpr InputKeyCode KeyIndexToCode(InputKeyIndex index) { return internals::IKeyIndexToCodeMap[static_cast<size_t>(index)];}


constexpr int KeyCodeToIndex(InputKeyCode code)
{
	const int v = static_cast<int>(code);
	if (v < 0 || v >= static_cast<int>(internals::IKeyCodeToIndexMap.size()))
		return -1;

	return internals::IKeyCodeToIndexMap[v];
}



}//# InputSystem namespace

