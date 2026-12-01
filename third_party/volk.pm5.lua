project( "x-volk" )
	kind "StaticLib"

	location "."

	files( "volk/src/*.c" )
	files( "volk/include/*.h" )

	uses "x-vulkan-headers"

	usage "PUBLIC"
		includedirs "volk/include"

	usage "INTERFACE"
		links "x-volk"

project ()

