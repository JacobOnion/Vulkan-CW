#pragma once

#include <chrono>
#include <ratio>
#include <vulkan/vulkan.h>
#include "../labut2/angle.hpp"
using namespace labut2::literals;

using Clock_ = std::chrono::steady_clock;
using Secondsf_ = std::chrono::duration<float, std::ratio<1>>;

namespace cfg
{
    #define SHADERDIR_ "assets/a12/shaders/"
    inline constexpr char const* kVertShaderPath = SHADERDIR_ "default.vert.spv";
    inline constexpr char const* kFragShaderPath = SHADERDIR_ "default.frag.spv";
	inline constexpr char const* kFAlphaFragShaderPath = SHADERDIR_ "default_alpha.frag.spv";
	inline constexpr char const* kDebugFragShaderPath = SHADERDIR_ "debug.frag.spv";
	inline constexpr char const* kFullscreenVertShaderPath = SHADERDIR_ "fullscreen.vert.spv";
	inline constexpr char const* kFullscreenFragShaderPath = SHADERDIR_ "fullscreen.frag.spv";
#		undef SHADERDIR_

	// Model
#		define MODELDIR_ "assets/a12/"
	constexpr char const* kTempleModel = MODELDIR_ "suntemple202627.comp5892mesh";
#		undef MODEL_DIR

    // Textures
#		define ASSETDIR_ "assets/a12/suntemple202627-tex/"
    constexpr char const* kTempleTex = ASSETDIR_ "M_Arch_Inst_0_BaseColor.png";  // Obviously temp, change later
#		undef ASSETDIR_

	constexpr glm::vec3 const lightPos = glm::vec3(-0.2972f, 7.3100f, -11.9532f);
	constexpr glm::vec3 const lightCol = glm::vec3(1.f, 1.f, 1.f);
	constexpr float const ambientBrightness = 0.1f;


    inline constexpr float kCameraNear = 0.1f;
    constexpr float kCameraFar   = 100.f;

    constexpr auto kCameraFov = 60.0_degf;


		// Camera settings.
		//
		// These are determined empirically (i.e., by testing and picking something that felt OK).
		//
		// General rule: for debugging, you want to be able to move around quickly in the scene (but slow down if
		// necessary). The exact settings here depend on the scene scale and similar settings.
		constexpr float kCameraBaseSpeed = 10.f; // units/second
		constexpr float kCameraFastMult = 3.5f; // speed multiplier
		constexpr float kCameraSlowMult = 0.05f; // speed multiplier
		
		constexpr float kCameraMouseSensitivity = 0.005f; // radians per pixel


		// Depth buffer format
		constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
}