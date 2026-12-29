// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

#include <memory>


#define EXPAND_MACRO(x) x

#define VX_DEBUG 1
#if defined(_DEBUG)
	#define IMGUI_IMPL_OPENGL_DEBUG 1
#endif

#define VX_DEBUG_DRAW 1

#define VX_PROFILING 1
#if VX_PROFILING
	#if defined(TRACY_ENABLE)
		#define VX_USE_TRACY 0
	#endif // defined(TRACY_ENABLE)
#endif // VX_PROFILING

//move
#define PROFILE_MEM_ALLOC 0

#define TEST_CONTACT_CONSTRAINT_MT 1
#define USE_ISLAND_COORD 1

#if TEST_CONTACT_CONSTRAINT_MT
#define USE_MULTITHREAD 1
#endif // TEST_CONTACT_CONSTRAINT_MT

#define VX_STRINGIFY(x) #x

//selector when a macro takes 1 or 2 arguments
#define VX_SELECT_2(__1, __2, TARGET_MACRO, ...) TARGET_MACRO
#define VX_SELECT_3(__1, __2, __3, TARGET_MACRO, ...) TARGET_MACRO

#ifndef VX_CONCAT_IMPL
	#define VX_CONCAT_IMPL(a, b) a##b
#endif // !VX_CONCAT_IMPL
	#ifndef VX_CONCAT
#define VX_CONCAT(a, b) VX_CONCAT_IMPL(a, b)
#endif // !VX_CONCAT

//#define VX_DEBUG_ALLOCATOR
#define VX_DEBUG_ISLAND_SPLITTER 0


/// Detect platform
#if defined(_WIN32) || defined(_WIN64)
	#define VX_PLATFORM_WINDOWS
#elif defined(__linux__)
	#define VX_PLATFORM_LINUX
#endif // defined(_WIN32) || defined(_WIN64)



/// Detect compiler 
#if defined(__clang__)
	#define VX_COMPILER_CLANG
	//#pragma message("__clang__ is defined (Clang complier)")
#elif defined(_MSC_VER)
	#define VX_COMPILER_MSVC
	//#pragma message("_MSC_VER is defined (MSVC compiler). Value = " VX_STRINGIFY(_MSC_VER))
#elif defined(__GNUC__)
	#pragma message("__GNUC__ is defined (GCC complier)")
	#error "Unknown compiler"
#else
	#error "Unknown compiler"
#endif // defined(_MSC_VER)


/// CPU arch
/// __x86_64 -> 64 bits x86   --- GCC/Clang
/// __i386/__i386__ 32 bits x86 -- GCC/Clang
/// __arm__ ARM 32 bit
/// __aarch64 ARM 64 bit
/// 
/// _M_IX86 -> 32-bit x86 -- MSVC
/// _M_X64 -> 64-bit x86 -- MSVC
/// _M_AMD64

//CPU arch detection 
#if defined(_M_X64) || defined(__x86_64__) || defined(_M_AMD64)
	#define VX_ARCH_X64 
#elif defined(_M_IX86) || defined(__i386__) || defined(__i386)
	#define VX_ARCH_X86
#endif // defined(_M_X64) || defined(__x86_64__) || defined(_M_AMD64)



#define VX_SIMD_SSE

#if defined(VX_SIMD_SSE)

	#include <xmmintrin.h>

	#if defined(VX_ARCH_X64) || defined(VX_ARCH_X86)
	
		#if defined(__FMA__) || defined(__AVX2__)
			#define VX_SIMD_FMA
		#endif // defined(__FMA__) || defined(__AVX2__)

	#endif // defined(VX_ARCH_X64) || defined(VX_ARCH_X86)
#endif // defined(USE_SIMD_SSE)


//#define VX_DISABLE_FORCE_INLINE
#if defined(VX_DISABLE_FORCE_INLINE)
	#define VX_INLINE inline
#elif defined(VX_COMPILER_MSVC)
	#define VX_INLINE __forceinline
#elif defined(VX_COMPILER_CLANG)
	#define VX_INLINE inline __attribute__((always_inline))
#else
	#define VX_INLINE inline
#endif

#if defined(VX_COMPILER_MSVC)
	#define VX_DEBUG_BREAK __debugbreak()
#elif defined(VX_COMPILER_CLANG)
	#define VX_DEBUG_BREAK __builtin_trap()
#else
	#error Unknown compiler for break trap
#endif // defined(_MSC_VER)


#ifdef _WIN32
	#ifdef VX_SHARED_LIBRARY
		#ifdef VX_BUILD_SHARED_LIBRARY
			#define VX_API __declspec(dllexport)
		#else
			#define VX_API __declspec(dllimport)
		#endif // VX_BUILD_SHARED_LIBRARY
	#else
		#define VX_API 
	#endif // VPHX_SHARED_LIBRARY
#else
	#define VX_API __attribute__((visibility("default")))
#endif // _WIN32


#if defined(VX_COMPILER_MSVC) || defined(VX_COMPILER_CLANG)
	#define VX_PACK_PUSH(n)		VX_PRAGMA(pack(push, n))
	#define VX_PACK_POP			VX_PRAGMA(pack(pop))
#else
	#error "Unknown compiler for push/pop structure padding"
#endif // defined(VX_COMPILER_MSVC) || defined(VX_COMPILER_CLANG)



#if defined(VX_COMPILER_CLANG)
	#define VX_PRAGMA(x) _Pragma(#x)
	//#define VX_SUPPRESS_WARNING(x)			VX_PRAGMA(clang diagnostic ignored x)
	#define VX_CLANG_SUPPRESS_WARNING(x)		VX_PRAGMA(clang diagnostic ignored x)

	#define VX_CLANG_SUPPRESS_WARNING_PUSH(x) VX_PRAGMA(clang diagnostic push) \
			VX_CLANG_SUPPRESS_WARNING(x)

	#define VX_CLANG_SUPPRESS_WARNING_POP	VX_PRAGMA(clang diagnostic pop)
	#define VX_SUPPRESS_WARNING_POP		VX_CLANG_SUPPRESS_WARNING_POP	

#else
	#define VX_CLANG_SUPPRESS_WARNING_PUSH(x) 
	#define VX_CLANG_SUPPRESS_WARNING(x)
	#define VX_CLANG_SUPPRESS_WARNING_POP
#endif // defined(VX_COMPILER_CLANG)


#if defined(VX_COMPILER_MSVC)
	#define VX_PRAGMA(x) __pragma(x)

	#define VX_MSVC_SUPPRESS_WARNING_PUSH(x) \
			VX_PRAGMA(warning (push)) \
			VX_PRAGMA(warning (disable : x))

	#define VX_MSVC_SUPPRESS_WARNING(x)		VX_PRAGMA(warning (disable : x))

	#define VX_MSVC_SUPPRESS_WARNING_POP		VX_PRAGMA(warning (pop))
	#define VX_SUPPRESS_WARNING_POP		VX_MSVC_SUPPRESS_WARNING_POP		

#else
	#define VX_MSVC_SUPPRESS_WARNING_PUSH(x)
	#define VX_MSVC_SUPPRESS_WARNING(x) 
	#define VX_MSVC_SUPPRESS_WARNING_POP
#endif // defined(VX_COMPILER_MSVC)

#define VX_SUPPRESS_WARNINGS_PUSH \
	VX_CLANG_SUPPRESS_WARNING_PUSH("-Wgnu-anonymous-struct") \
	VX_CLANG_SUPPRESS_WARNING("-Wnested-anon-types") \
	\
	VX_MSVC_SUPPRESS_WARNING_PUSH(4201)  /// nonstandard extension: nameless struct/union
	VX_MSVC_SUPPRESS_WARNING(4324)  /// nonstandard extension: structure was padded due to alignment specifier




#define VX_STACK_ALLOC(n)		alloca(n)

///  a lot i do not know, about compiler warning 
/// could not use flags /Wall /WX
/// as it break when treating all warnings as Error 
/// 
/// in future need to look into suppressing some complier warning 
/// for now keep all warning and as warnings


//standard c++ includes
#include <vector>

#include <filesystem>

namespace vx
{


	/// using std smart pointer so now, 
	/// which causes extra memory allocation for strong/weak ref, vtable pointer
	/// and not fully thread safe for multithread 
	/// later would create custom inspired by Jolt physics 
	/// \brief safe and scoped pointer to an object. [Like unique_ptr]
	template<typename T>
	using Scope = std::unique_ptr<T>; 
	template<typename T, typename... Args>
	constexpr Scope<T> MakeScope(Args&& ...args) { return std::make_unique<T>(std::forward<Args>(args)...); }

	/// \brief ref counted pointer to an object. [Usually used for resources]
	template<typename T>
	using Ref = std::shared_ptr<T>;
	template<typename T>
	using RefConst = std::shared_ptr<const T>;
	template<typename T, typename... Args>
	constexpr Ref<T> MakeRef(Args&& ...args) { return std::make_shared<T>(std::forward<Args>(args)...); }

	using uint = unsigned int;
	using uint8 = uint8_t;
	using uint16 = uint16_t;
	using uint32 = uint32_t;
	using uint64 = uint64_t;


	using int8 = int8_t;
	using int16 = int16_t;
	using int32 = int32_t;
	using int64 = int64_t;

	//to prevent truncation of 64-bit pointer to 32-bit
	using intptr = intptr_t; //<-- sweet for bitwise ops (address math, masking, hashing)
	using uintptr = uintptr_t; //<-- sweet for numerical interpretation (differences, offsets).


	template<typename T>
	VX_INLINE T AlignUp(T value, size_t alignment)
	{
		return T((size_t(value) + (alignment - 1)) & ~(alignment - 1));
	}

	///Bytes -> kB
	VX_INLINE double ToKilobyte(uint32_t bytes)
	{
		return static_cast<double>(bytes) / 1000;
	}
	///Bytes -> KiB
	VX_INLINE double ToKibibyte(uint32_t bytes)
	{
		return static_cast<double>(bytes) / 1024;
	}

	///Bytes -> MB
	VX_INLINE double ToMegabyte(uint32_t bytes)
	{
		return static_cast<double>(bytes) * 1e-6;
	}
	///Bytes -> MiB
	VX_INLINE double ToMebibyte(uint32_t bytes)
	{
		return static_cast<double>(bytes) / (1024 * 1024);
	}


	//TODO(Conqster): later use a build system CMAKE for PROJECT_SOURCE_DIR rather than in code
//#define PROJECT_SOURCE_DIR "C:\\Users\\okeja\\Desktop\\Personal Projects\\PhysicsEngineRendering\\"

	inline std::string StripProjectPath(const char* file_path)
	{
#if defined(PROJECT_SOURCE_DIR)
		//if (const char* base = std::strstr(file_path, PROJECT_SOURCE_DIR))
		//	return base + std::strlen(PROJECT_SOURCE_DIR);

		return std::filesystem::relative(file_path, PROJECT_SOURCE_DIR).string();
#endif // defined(PROJECT_SOURCE_DIR)


		return file_path;
	}


	inline bool FileExist(const char* file)
	{
		namespace fs = std::filesystem;
		const fs::path _path(file);
		return fs::is_regular_file(_path);
	}



	template<typename T, typename CompareT>
	static void InsertSort(T* arr, int left, int right, CompareT compare)
	{
		int first = left;

		if (left != right)
		{
			for (int i = left + 1; i <= right; ++i)
			{
				//copy value before corrupt
				T x = std::move(arr[i]);

				//less than first 
				if (compare(arr[i], arr[first]))
				{
					//move up 
					for (int j = i; j != first; --j) //and tranvers backwards 
					{
						//swap is bad, going to ping pong data 
						arr[j] = arr[j - 1];
					}

					//move resident back to new location
					arr[first] = std::move(x);
				}
				else
				{
					int w = i; //stand by to look ahead first
					for (int j = w - 1; j >= first && compare(x, arr[j]); w = j, --j)
						arr[w] = std::move(arr[j]);

					arr[w] = std::move(x);
				}
			}
		}
	}
	
	///Quick sort 
	template<typename T, typename CompareT>
	static void QuickSort(T* arr, int left, int right, CompareT compare)
	{
		//constexpr int threshold = 64 / sizeof(T);
		if ((right - left) < 32)
			return InsertSort(arr, left, right, compare);


		int i = left;
		int j = right;

		const T& pivot = arr[(left + right) / 2];

		while (i <= j)
		{
			//first element that is bigger than pivot 
			while (compare(arr[i], pivot)) ++i;
			while (compare(pivot, arr[j])) --j;

			if (i <= j)
			{
				std::swap(arr[i], arr[j]);
				++i;
				--j;
			}
		}


		if (left < j)
			QuickSort(arr, left, j, compare);
		if(i < right)
			QuickSort(arr, i, right, compare);
	}

} // vx namespace
