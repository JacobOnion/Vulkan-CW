project( "x-tgen" )
	kind "StaticLib"

	location "."

	files( "tgen/src/*.cpp" )
	files( "tgen/include/*.h" )

	usage "PUBLIC"
		includedirs "tgen/include"

	usage "INTERFACE"
		links "x-tgen"

project ()

