#ISO c++ 17 standard required for features like (std::hash, std::unorderedmap, std::filesystem, etc)
 
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)



file(GLOB_RECURSE VX_APP_FILES
								${VX_SAMPLE_FRAMEWORK_DIR}/*.h
								${VX_SAMPLE_FRAMEWORK_DIR}/*.inl
								${VX_SAMPLE_FRAMEWORK_DIR}/*.cpp)
#for code organisation 
source_group(TREE ${VX_SAMPLE_FRAMEWORK_DIR} PREFIX "SampleFramework" FILES ${VX_APP_FILES})
message(STATUS "VX_SAMPLE_FRAMEWORK_DIR: ${VX_SAMPLE_FRAMEWORK_DIR}")

set(VX_SAMPLE_FRAMEWORK_FILES ${VX_APP_FILES})

#required imgui code
if(USE_IMGUI)
	set(VX_EXTERNAL_IMGUI_DIR ${VX_ROOT_DIR}/external/imgui)
	file(GLOB_RECURSE IMGUI_FILES 
						${VX_EXTERNAL_IMGUI_DIR}/*.h 
						${VX_EXTERNAL_IMGUI_DIR}/*.c 
						${VX_EXTERNAL_IMGUI_DIR}/*.cpp)
						
						
						
	set(VX_SAMPLE_FRAMEWORK_FILES ${VX_SAMPLE_FRAMEWORK_FILES} ${IMGUI_FILES})	
	source_group(TREE ${VX_EXTERNAL_IMGUI_DIR}
			PREFIX "UI-ImGui" 
			FILES ${IMGUI_FILES})					
			
endif()



add_executable(${VX_TARGET_SAMPLE_EXE} ${VX_SAMPLE_FRAMEWORK_FILES})

#if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
#	#target_compile_options(${VX_TARGET_SAMPLE_EXE} PRIVATE
#		-Wno-gnu-zero-variadic-macro-arguments
#		-Wno-unused-parameter
#		-Wno-invalid-offsetof
#	)
#endif()

if(USE_IMGUI AND "${CMAKE_CXX_COMPILER_ID}" STREQUAL "Clang")
	if(MSVC)
		set_source_files_properties(${IMGUI_FILES} 
			PROPERTIES COMPILE_OPTIONS 
			"-Wno-nontrivial-memcall;-Wno-uninitialized-const-pointer")
	endif()
	target_include_directories(${VX_TARGET_SAMPLE_EXE} 
		SYSTEM PRIVATE ${VX_EXTERNAL_IMGUI_DIR})	
endif()


target_compile_options(${VX_TARGET_SAMPLE_EXE} PRIVATE ${VX_WARNING_FLAGS})
target_compile_definitions(${VX_TARGET_SAMPLE_EXE} PUBLIC
		APP_ASSET_DIR="${PROJECT_SOURCE_DIR}/Assets/"
		PROJECT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")

#additional include directory 
#	project directory	
# 	/external
# 	/external/glfw/include
# 	/external/glew/glew-2.1.0/include
target_include_directories(${VX_TARGET_SAMPLE_EXE} PUBLIC
												${PROJECT_SOURCE_DIR}
												${PROJECT_SOURCE_DIR}/external
												${VX_ROOT_DIR}
												${PROJECT_SOURCE_DIR}/external/glfw/include
												${PROJECT_SOURCE_DIR}/external/glew/glew-2.1.0/include)
												
												
# find OPENGL
find_package(OpenGL REQUIRED)


# link libraries (Vortrix OpenGL)
target_link_libraries(${VX_TARGET_SAMPLE_EXE} PRIVATE
	Vortrix
	OpenGL::GL)
	
#Platform-specfic libs
if(WIN32)
	message(STATUS "[SampleFramework] Configuring Windows libraries")
	
	if(CMAKE_GENERATOR STREQUAL "Visual Studio 17 2022")
		set(GLFW_VC_LIB_DIRNAME "lib-vc2022")
	elseif(CMAKE_GENERATOR STREQUAL "Visual Studio 18 2026")
		set(GLFW_VC_LIB_DIRNAME "lib-vc2026")
	else()
		message(FATAL_ERROR "Unknown cmake generator for win32 glfw lib VxSampleFramework specfic")
	endif()
	
	
	if(CMAKE_SIZEOF_VOID_P EQUAL 8)
		message(STATUS "Targeting 64-bit architecture.")
		set(TARGET_LINKING_DIR 
			${TARGET_LINKING_DIR} 
			${PROJECT_SOURCE_DIR}/external/glew/glew-2.1.0/lib/Release/x64
			${PROJECT_SOURCE_DIR}/external/glfw/Win64/${GLFW_VC_LIB_DIRNAME})
	elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
		message(STATUS "Targeting 32-bit architecture.")
		set(TARGET_LINKING_DIR 
			${TARGET_LINKING_DIR} 
			${PROJECT_SOURCE_DIR}/external/glew/glew-2.1.0/lib/Release/Win32
			${PROJECT_SOURCE_DIR}/external/glfw/Win32/${GLFW_VC_LIB_DIRNAME})
	endif()

	#target_link_directories(${VX_TARGET_SAMPLE_EXE} PUBLIC
	#						${PROJECT_SOURCE_DIR}/external/glew/glew-2.1.0/lib/Release/x64
	#						${PROJECT_SOURCE_DIR}/external/glfw/lib-vc2022)

	target_link_directories(${VX_TARGET_SAMPLE_EXE} PUBLIC ${TARGET_LINKING_DIR})
	
	target_link_libraries(${VX_TARGET_SAMPLE_EXE} PUBLIC
		glfw3.lib
		glew32.lib)
		
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
	message(STATUS "[SampleFramework] Configuring Linux libraries")

	target_link_directories(${VX_TARGET_SAMPLE_EXE} PUBLIC
							${PROJECT_SOURCE_DIR}/External/glew/glew-2.1.0/lib/Release/Linux
							${PROJECT_SOURCE_DIR}/External/glfw/lib-linux)

	#find_package(glfw3 REQUIRED)
	find_package(Threads REQUIRED)
	
	target_link_libraries(${VX_TARGET_SAMPLE_EXE} PUBLIC
		glfw3 #libglfw3.a
		GLEW
		Threads::Threads
		${CMAKE_DL_LIBS}
		rt
		m
		) #libGLEW.a)

endif()
												
#Linker 
#Additional Library directory
#	glew
# 	glfw
# Additional dependencies
#	opengl32.lib
#	glfw3.lib	
#	glew32.lib

#could use "link_directories" 
