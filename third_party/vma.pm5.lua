project( "x-vma" )
	kind "StaticLib"

	location "."

	filter "toolset:gcc or toolset:clang"
		buildoptions { 
			"-Wno-unused-variable",
			"-Wno-unused-function",
		}
	filter "toolset:clang"
		buildoptions {
			"-Wno-nullability-completeness"
		}
	filter {}

	files( "VulkanMemoryAllocator/src/*.cpp" )
	files( "VulkanMemoryAllocator/include/*.h" )

	uses "x-vulkan-headers"
	uses "x-volk"

	usage "PUBLIC"
		includedirs "VulkanMemoryAllocator/include"

	usage "INTERFACE"
		links "x-vma"

project ()

