project( "x-zstd" )
	kind "StaticLib"

	location "."

	defines( "ZSTD_DISABLE_ASM=1" ) -- this makes the build simpler

	files( "zstd/src/common/*.c" )
	files( "zstd/src/decompress/*.c" )
	files( "zstd/src/**.h" )

	usage "INTERFACE"
		links "x-zstd"
		includedirs "zstd/include"

project ()

