project( "x-vulkan-headers" )
	kind "Utility"

	location "."

	files( "vulkan/include/**.h*" )

	usage "PUBLIC"
		includedirs "vulkan/include"

project ()

