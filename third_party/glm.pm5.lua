project( "x-glm" )
	kind "Utility"

	location "."

	files( "glm/include/**.h" )
	files( "glm/include/**.hpp" )
	files( "glm/include/**.inl" )

	usage "PUBLIC"
		includedirs "glm/include"

		-- Same settings for all GLM users.
		defines( "GLM_FORCE_RADIANS=1" )
		defines( "GLM_FORCE_SIZE_T_LENGTH=1" )
		defines( "GLM_ENABLE_EXPERIMENTAL=1" )

project ()

