cmake_minimum_required(VERSION 3.18)

#generate project
project(VortrixPhysics VERSION 0.1.1 LANGUAGES CXX)

message(STATUS "CMake C++ compiler: ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "CMake C++ compiler ver: ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "CMake system name: ${CMAKE_SYSTEM_NAME}")
message(STATUS "CMake host system processor: ${CMAKE_HOST_SYSTEM_PROCESSOR}")

option(ENABLE_ALL_WARNINGS "Enable all warning" ON)
# When turning this option on, the library will be compiled with debug symbols
option(GENERATE_DEBUG_SYMBOLS "Generate debug symbols" ON)
# When turning this on, the library will be compiled with C++ exceptions enabled.
# This adds some overhead and Vortrix doesn't use exceptions so by default it is off.
option(CPP_EXCEPTIONS_ENABLED "Enable C++ exceptions" OFF)

option(PROFILE_SIM "Profile simulation informations" ON)
option(PROFILE_BROAD "Profile Broadphase" ON)
option(PROFILE_NARROW "Profile Narrowphase" ON)
option(PROFILE_SOLVER "Profile Constraint Solver" ON)

option(USE_TRACY_PROFILER "Enable Tracy Profiler" ON)

option(USE_SSE "Enable SSE Optimisations" ON)
option(USE_SSE4 "Enable SS4.1 Optimisations" ON)
option(USE_AVX2 "Enable AVX2 & FMA Optimisations" ON) #only use for fmadd... at the moment

#later
#option(BUILD_TESTS "build unit tests" ON)
#option(BUILD_PLAYGROUND "build playground" ON)

option(VX_BUILD_SHARED_LIBS "Compile Vortrix as shared dynamic library" %{BUILD_SHARED_LIBS})

#utilities
option(USE_IMGUI "Enable ImGui for Sample Framework Editing" ON)


if(BUILD_SHARED_LIBS)
	message(STATUS "BUILD_SHARED_LIBS is on by default compiling as DLL")
else()
	message(STATUS "BUILD_SHARED_LIBS is off by default compiling as LIB")
endif()

set(CMAKE_CONFIGURATION_TYPES "Debug;Development;Release;Distribution;ReleaseASan" CACHE STRING "" FORCE)
	
if(MSVC)
	
	#Base flags
	set(VX_GLOBAL_FLAGS "/Zc:__cplusplus /MP /nologo /Zc:inline /fp:except- /Gm-")
	
	# RTTI
	set(VX_GLOBAL_FLAGS "${VX_GLOBAL_FLAGS} /GR-")
	
	# Enable exceptions
	set(VX_GLOBAL_FLAGS "${VX_GLOBAL_FLAGS} /EHsc")
	
	set(VX_GLOBAL_FLAGS "${VX_GLOBAL_FLAGS} /Zc:sizedDealloc")
	if("${CMAKE_CXX_COMPILER_ID}" STREQUAL "MSVC")
		message(STATUS "under MSVC machine compiler detects MSVC")
		set(VX_GLOBAL_FLAGS "${VX_GLOBAL_FLAGS} /fp:fast")
	elseif("${CMAKE_CXX_COMPILER_ID}" STREQUAL "Clang")
		message(STATUS "under MSVC machine complier detects Clang")
		set(VX_GLOBAL_FLAGS "${VX_GLOBAL_FLAGS} /fp:precise")
	endif()
	
	
	#common optimisation block
	set(PHYSICS_OPTS "${VX_GLOBAL_FLAGS} /O2 /Oi /Ot")
	
	set(CMAKE_CXX_FLAGS_DEBUG "/Zi /nologo /GS /fp:except- /Gm- /RTC1" CACHE STRING "" FORCE)
	set(CMAKE_EXE_LINKER_FLAGS_DEBUG "/DEBUG:FULL " CACHE STRING "" FORCE)
		 
	#Development (Release speed + uProf/VTune profiling)
	set(CMAKE_CXX_FLAGS_DEVELOPMENT "${PHYSICS_OPTS} /Zo /Zi /GS" CACHE STRING "" FORCE)
	set(CMAKE_EXE_LINKER_FLAGS_DEVELOPMENT "/DEBUG /OPT:REF /OPT:ICF" CACHE STRING "" FORCE)
	
	#Release Speed with no symbol but some profiling benchmarking support
	set(CMAKE_CXX_FLAGS_RELEASE "${PHYSICS_OPTS} /DNDEBUG /GS- /Gy /GL" CACHE STRING "" FORCE)
	set(CMAKE_EXE_LINKER_FLAGS_RELEASE "/OPT:REF /OPT:ICF" CACHE STRING "" FORCE)
	
	#Distribution with Link Time Code Gen
	set(CMAKE_CXX_FLAGS_DISTRIBUTION "${PHYSICS_OPTS} /DNDEBUG /GS- /Gy /GL" CACHE STRING "" FORCE)
	set(CMAKE_EXE_LINKER_FLAGS_DISTRIBUTION "/LTCG /OPT:REF /OPT:ICF" CACHE STRING "" FORCE)
	
	#Release Speed with no symbol but some profiling benchmarking support
	set(CMAKE_CXX_FLAGS_RELEASEASAN "${PHYSICS_OPTS} /fsanitize=address /Zi" CACHE STRING "" FORCE)
	set(CMAKE_EXE_LINKER_FLAGS_RELEASEASAN  "/DEBUG" CACHE STRING "" FORCE)

	if(ENABLE_ALL_WARNINGS)
		#  a lot i do not know, about compiler warning 
		#could not use flags /Wall or /WX
		#as it break when treating all warnings as Error 
		#
		#in future need to look into suppressing some complier warning 
		#for now keep all warning and as warnings
		#set(VX_GLOBAL_FLAGS "${VX_GLOBAL_FLAGS} /Wall /WX") 
		#set(VX_GLOBAL_FLAGS "${VX_GLOBAL_FLAGS} /Wall") 
		set(VX_WARNING_FLAGS 
			/W4
			$<$<OR:$<CONFIG:DEBUG>,$<CONFIG:Development>>:/WX>
			)
	endif()
	
else()


	#Base flags
	set(VX_GLOBAL_FLAGS "-fno-math-errno")
	
	# Enable RTTI
	set(VX_GLOBAL_FLAGS "${VX_GLOBAL_FLAGS} -fno-rtti")
	
	# Enable exceptions
	set(VX_GLOBAL_FLAGS "${VX_GLOBAL_FLAGS} -fexceptions")
	
	#Enable warnings
	set(VX_GLOBAL_FLAGS "${VX_GLOBAL_FLAGS} -Wall -Werror")
	
	set(PHYSICS_OPTS "${VX_GLOBAL_FLAGS} -O2")
	
	set(CMAKE_CXX_FLAGS_DEBUG 
		"-g -O0 -fno-omit-frame-pointer" 
		CACHE STRING "" FORCE)
	set(CMAKE_EXE_LINKER_FLAGS_DEBUG "-g" CACHE STRING "" FORCE)	 
	
	#Development (Release speed + uProf/VTune profiling)
	set(CMAKE_CXX_FLAGS_DEVELOPMENT 
		"${PHYSICS_OPTS} -g -fno-omit-frame-pointer"
		CACHE STRING "" FORCE)
	set(CMAKE_EXE_LINKER_FLAGS_DEVELOPMENT "-g" CACHE STRING "" FORCE)
	
	#Release Speed with no symbol but some profiling benchmarking support
	set(CMAKE_CXX_FLAGS_RELEASE 
		"${PHYSICS_OPTS} -DNDEBUG -ffunction-sections -fdata-sections -flto" 
		CACHE STRING "" FORCE)
	set(CMAKE_EXE_LINKER_FLAGS_RELEASE "-flto -Wl,--gc-sections" CACHE STRING "" FORCE)
		
	#Distribution with Link Time Code Gen
	set(CMAKE_CXX_FLAGS_DISTRIBUTION 
		"${PHYSICS_OPTS} -DNDEBUG -ffunction-sections -fdata-sections -flto" 
		CACHE STRING "" FORCE)
	set(CMAKE_EXE_LINKER_FLAGS_DISTRIBUTION "-flto -Wl,--gc-sections" CACHE STRING "" FORCE)
	
	#Release Speed with no symbol but some profiling benchmarking support
	set(CMAKE_CXX_FLAGS_RELEASEASAN 
		"${PHYSICS_OPTS} /fsanitize=address -fno-omit-frame-pointer" 
		CACHE STRING "" FORCE)
	set(CMAKE_EXE_LINKER_FLAGS_RELEASEASAN  "-fsanitize=address" CACHE STRING "" FORCE)
	
	#Warnings 
	if(ENABLE_ALL_WARNINGS)
		set(VX_WARNING_FLAGS
			-Wall
			-Wextra
			-Wpedantic
			-Werror
			
			-Wno-gnu-zero-variadic-macro-arguments
			-Wno-unused-parameter
			-Wno-invalid-offsetof
		)
	endif()
	
endif()


set(VX_ROOT_DIR ${CMAKE_SOURCE_DIR})


# shared between Vortrix library & sample framework
add_compile_definitions(
	$<$<CONFIG:Debug>:VX_DEBUG>
	$<$<CONFIG:Development>:VX_DEV>
	$<$<CONFIG:Release>:VX_REL>
	$<$<CONFIG:Distribution>:VX_DIST>
	$<$<CONFIG:ReleaseASan>:VX_REL_ASAN>
	
	#outputs Debug; Release etc
	VX_BUILD_NAME="$<CONFIG>"
	
	#string print outputs DEBUG; DEV, REL etc
	$<$<CONFIG:Debug>:VX_BUILD_STR=\"DEBUG\">
	$<$<CONFIG:Development>:VX_BUILD_STR=\"DEV\">
	$<$<CONFIG:Release>:VX_BUILD_STR=\"REL\">
	$<$<CONFIG:Distribution>:VX_BUILD_STR=\"DIST\">
	$<$<CONFIG:ReleaseASan>:VX_BUILD_STR=\"REL_ASAN\">
)





# Vortrix Library 
include(${VX_ROOT_DIR}/Vortrix/Vortrix.cmake)

# Sample framework executable
set(VX_TARGET_SAMPLE_EXE VortrixPhysicsSample)
set(VX_SAMPLE_FRAMEWORK_DIR ${VX_ROOT_DIR}/SampleFramework)
include(${VX_SAMPLE_FRAMEWORK_DIR}/VxSampleFramework.cmake)


set_target_properties(${VX_TARGET_SAMPLE_EXE} PROPERTIES 
						#VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
						#VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
						VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:${VX_TARGET_SAMPLE_EXE}>"
						VS_STARTUP_PROJECT TRUE)
						
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${VX_TARGET_SAMPLE_EXE})


#Build Events - Post-Build Event
#Command Line
#	xcopy /y /e /d "$(SolutionDir)assets" "$(OutDir)assets\"
#	xcopy /y /d "$(SolutionDir)external\glew\glew-2.1.0\bin\Release\x64\*.dll" "$(OutDir)"


if(UNIX)
	set_target_properties(${VX_TARGET_SAMPLE_EXE} PROPERTIES
		BUILD_RPATH "$ORIGIN"
		INSTALL_RPATH "$ORIGIN"
	)
endif()

#suppressing warning C4127 (conditional expression is constant) vs 2022 (v143 toolset)
	if(MSVC AND MSVC_VERSION GREATER_EQUAL 1930 AND MSVC_VERSION LESS 1950)
		target_compile_options(Vortrix PRIVATE /wd4127 /wd4702)
		target_compile_options(${VX_TARGET_SAMPLE_EXE} PRIVATE /wd4127 /wd4702)
	endif()
	



# FIX THIS LATER - FOR LINUX
get_filename_component(MSVC_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
set(ASAN_DLL "${MSVC_DIR}/clang_rt.asan_dynamic-x86_64.dll")

#copy require data to output directory
#Assets deployment
add_custom_command(TARGET ${VX_TARGET_SAMPLE_EXE} POST_BUILD
	#Assets 
	COMMAND ${CMAKE_COMMAND} -E copy_directory
	"${PROJECT_SOURCE_DIR}/Assets/"
	"$<TARGET_FILE_DIR:${VX_TARGET_SAMPLE_EXE}>/Assets"
	
	COMMENT "Depolying Assets to output directory"
)

# SHARED LIBARIES
#Windows dlls
if(WIN32)

	if(CMAKE_SIZEOF_VOID_P EQUAL 8)
		set(GLEW_DLL_DIR "${PROJECT_SOURCE_DIR}/External/glew/glew-2.1.0/bin/Release/x64/glew32.dll")
	elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
		set(GLEW_DLL_DIR "${PROJECT_SOURCE_DIR}/External/glew/glew-2.1.0/bin/Release/Win32/glew32.dll")
	endif()
	
	
	add_custom_command(TARGET ${VX_TARGET_SAMPLE_EXE} POST_BUILD
		#dlls
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
		#"${PROJECT_SOURCE_DIR}/External/glew/glew-2.1.0/bin/Release/x64/glew32.dll"
		"${GLEW_DLL_DIR}"
		"$<TARGET_FILE_DIR:${VX_TARGET_SAMPLE_EXE}>"
	
	
	
		#copy Asan dll
		COMMAND 
		$<$<CONFIG:ReleaseASan>:${CMAKE_COMMAND}>
		$<$<CONFIG:ReleaseASan>:-E>
		$<$<CONFIG:ReleaseASan>:copy_if_different>
		$<$<CONFIG:ReleaseASan>:${ASAN_DLL}>
		$<$<CONFIG:ReleaseASan>:$<TARGET_FILE_DIR:${VX_TARGET_SAMPLE_EXE}>>
	
		COMMENT "Depolying DLLs to output directory"
	)

# Linux .so (shared objects)	
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
	add_custom_command(TARGET ${VX_TARGET_SAMPLE_EXE} POST_BUILD
		#dlls
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
		"${PROJECT_SOURCE_DIR}/External/glew/glew-2.1.0/lib/Release/Linux/libGLEW.so"
		"$<TARGET_FILE_DIR:${VX_TARGET_SAMPLE_EXE}>"
	
		# NEED TO SUPPORT ADDRESS FOR LINUX LATER
		COMMENT "Depolying shared objects to output directory"
	)
endif()