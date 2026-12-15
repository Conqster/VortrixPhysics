#ISO c++ 17 standard required for features like (std::hash, std::unorderedmap, std::filesystem, etc)
#target_compile_features(crrt_compiler_flags INTERFACE cxx_std_17) 
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


#files 
set(VX_SRC_DIR ${VX_ROOT_DIR}/Vortrix)
file(GLOB_RECURSE VX_PHY_FILES CONFIGURE_DEPENDS
										${VX_SRC_DIR}/*.h
										${VX_SRC_DIR}/*.inl
										${VX_SRC_DIR}/*.cpp
										${VX_SRC_DIR}/Vortrix.natvis)
										
#for code organisation 
source_group(TREE ${VX_SRC_DIR} PREFIX "Vortrix" FILES ${VX_PHY_FILES})


if(VX_BUILD_SHARED_LIBS)
	add_library(Vortrix SHARED ${VX_PHY_FILES})
else()
	add_library(Vortrix STATIC ${VX_PHY_FILES})
endif()

target_compile_options(Vortrix PRIVATE ${VX_WARNING_FLAGS})

#if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
#	target_compile_options(Vortrix PRIVATE
#		-Wno-gnu-zero-variadic-macro-arguments
#		-Wno-unused-parameter
#		-Wno-invalid-offsetof
#	)
#endif()

#target instruction extension
if(USE_AVX2)
	message(STATUS "[Vortrix] Compiling with AVX2 hardware optimisations")

	if(MSVC)
		target_compile_options(Vortrix PRIVATE /arch:AVX2)
	elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
		target_compile_options(Vortrix PRIVATE
		-mavx2
		-mfma) #Avx2 doesnt auto enable fma3, so this for now
	endif()
endif()

if(USE_SSE4)
	if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
		target_compile_options(Vortrix PUBLIC -msse4.1)
	endif()
	target_compile_definitions(Vortrix PUBLIC VX_USE_SSE4)
endif()


if(PROFILE_NARROW)
	target_compile_definitions(Vortrix PUBLIC VX_PROFILE_NARROW)
endif()
if(PROFILE_BROAD)
	target_compile_definitions(Vortrix PUBLIC VX_PROFILE_BROAD)
endif()
if(PROFILE_SIM)
	target_compile_definitions(Vortrix PUBLIC VX_PROFILE_SIM)
endif()


#additional include directory 
#	project directory	
# 	/external
#	/vortrix
target_include_directories(Vortrix PUBLIC ${VX_ROOT_DIR})


# for now add trace profile to vortrix as public; making easy for easy ref		
# ONLY SUPPORT WINDOWS FOR NOW, FIX LATER
#if(WIN32 AND USE_TRACY_PROFILER)

if(USE_TRACY_PROFILER)

	set(TRACY_ZIP_SRC "${CMAKE_CURRENT_SOURCE_DIR}/External/TracyProfiler.zip")
	set(TRACY_TARGET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/External")
	
	
	if(NOT EXISTS "${TRACY_TARGET_DIR}/TracyProfiler")
		message(STATUS "Extracting ${TRACY_ZIP_SRC}...")
		
		file(ARCHIVE_EXTRACT
			INPUT "${TRACY_ZIP_SRC}"
			DESTINATION "${TRACY_TARGET_DIR}"
			)
			
	else()
		message(STATUS "Folder already extracted, skipping.")
	endif()
	
	set(TRACY_CLIENT_SRC
		"${TRACY_TARGET_DIR}/TracyProfiler/TracyClient.cpp"
		#"${TRACY_TARGET_DIR}/TracyProfiler/client/TracyProfiler.cpp"
		)
	
	# need to include TracyClient.cpp
	target_sources(Vortrix PRIVATE ${TRACY_CLIENT_SRC})
	source_group(TREE "${TRACY_TARGET_DIR}/TracyProfiler" 
		PREFIX "TracyClient" 
		#FILES "${TRACY_TARGET_DIR}/TracyProfiler/TracyClient.cpp")
		FILES ${TRACY_CLIENT_SRC})
	
	# unzip trace profiler folder
	target_compile_definitions(Vortrix PUBLIC
		VX_ENABLE_TRACY
		TRACY_ENABLE
	)
	
	if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		set_source_files_properties(${TRACY_CLIENT_SRC}
			PROPERTIES COMPILE_OPTIONS 
			#"-Wno-error=missing-field-initializers;-Wno-error=unused-parameter;-Wno-unused-function"
			"-Wno-missing-field-initializers;-Wno-unused-parameter;-Wno-unused-function;-Wno-c11-extensions"
			)
	endif()
endif()
												
												