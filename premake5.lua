workspace "COMP5892M-vulkan"
	language "C++"
	cppdialect "C++23"

	platforms { "x64" }
	configurations { "debug", "release" }

	enablepch "Off"
	multiprocessorcompile "On"
	--visibility "Hidden"
	vectorextensions "AVX2"

	startproject "a12"

	debugdir "%{wks.location}"
	objdir "_build_/%{cfg.buildcfg}-%{cfg.platform}-%{cfg.toolset}"
	targetsuffix "-%{cfg.buildcfg}-%{cfg.platform}-%{cfg.toolset}"
	
	-- Default toolset options
	filter "toolset:gcc or toolset:clang"
		linkoptions { "-pthread" }
		buildoptions { "-march=native", "-Wall", "-pthread" }

	filter "toolset:gcc"

	filter "toolset:msc-*"
		buildoptions { "/utf-8" }
		buildoptions { "/permissive-" }
		defines { "_CRT_SECURE_NO_WARNINGS=1" }
		defines { "_SCL_SECURE_NO_WARNINGS=1" }

	filter "*"

	-- default options for GLSLC
	-- target-env = vulkan1.4 implies target-spv >= spv1.6. Spv1.6 generates
	-- OpDemoteToHelperInvocation instead of OpKill with "discard;". This, in
	-- turn, requires the feature bit shaderDemoteToHelperInvocation (Vulkan
	-- 1.3) to be enabled. To keep the device setup simple(r), lower the
	-- target-spv = spv1.5, which still emits OpKill.
	glslcOptions = "-O --target-env=vulkan1.4 --target-spv=spv1.5"

	-- default libraries
	filter "system:linux"
		links "dl"
		links { "stdc++exp" }
	
	filter "system:windows"

	filter "*"

	-- default outputs
	filter "kind:StaticLib"
		targetdir "lib/"

	filter "kind:ConsoleApp"
		targetdir "bin/"
		targetextension ".exe"
	
	filter "*"

	--configurations
	filter "debug"
		symbols "On"
		defines { "_DEBUG=1" }

	filter "release"
		optimize "On"
		defines { "NDEBUG=1" }

	filter "*"

-- Third party dependencies
include "third_party" 

-- GLSLC helpers
dofile( "util/glslc.lua" )

-- Projects
project "a12"
	local sources = { 
		"a12/**.cpp",
		"a12/**.hpp",
		"a12/**.hxx"
	}

	kind "ConsoleApp"
	location "a12"

	files( sources )

	dependson "a12-shaders"

	uses "x-vulkan-headers"
	uses "x-volk"
	uses "x-glfw"
	uses "x-stb"
	uses "x-glm"
	uses "x-vma"

	links "labut2"

project "a12-shaders"
	local shaders = { 
		"a12/shaders/*.vert",
		"a12/shaders/*.frag",
		"a12/shaders/*.comp",
		"a12/shaders/*.geom",
		"a12/shaders/*.tesc",
		"a12/shaders/*.tese"
	}

	kind "Utility"
	location "a12/shaders"

	files( shaders )

	handle_glsl_files( glslcOptions, "assets/a12/shaders", {} )

project "a12-bake"
	local sources = { 
		"a12-bake/**.cpp",
		"a12-bake/**.hpp",
		"a12-bake/**.hxx"
	}

	kind "ConsoleApp"
	location "a12-bake"

	files( sources )

	uses "x-glm" 
	uses "x-rapidobj"
	uses "x-tgen"
	uses "x-zstd"

	links "labut2" -- for lut::Error

project "labut2"
	local sources = {
		"labut2/**.cpp",
		"labut2/**.hpp",
		"labut2/**.hxx"
	}

	kind "StaticLib"
	location "labut2"

	files( sources )

	uses "x-vulkan-headers"
	uses "x-volk"
	uses "x-stb"
	uses "x-glfw"
	uses "x-vma"
	uses "x-reflect"

project()

--EOF
