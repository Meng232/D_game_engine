#pragma once
#include "base.h"
#include <stb_image.h>

namespace ff {

	using KeyboardAction = uint64_t;

	static constexpr KeyboardAction WKey = 1;
	static constexpr KeyboardAction SKey = 2;
	static constexpr KeyboardAction AKey = 3;
	static constexpr KeyboardAction DKey = 4;
	static constexpr KeyboardAction JKey = 5;
	static constexpr KeyboardAction SpaceKey = 6;
	static constexpr KeyboardAction EscapeKey = 7;
	static constexpr KeyboardAction EnterKey = 8;
	static constexpr KeyboardAction TabKey = 9;
	static constexpr KeyboardAction ShiftKey = 10;
	static constexpr KeyboardAction CtrlKey = 11;
	static constexpr KeyboardAction UpKey = 12;
	static constexpr KeyboardAction DownKey = 13;
	static constexpr KeyboardAction LeftKey = 14;
	static constexpr KeyboardAction RightKey = 15;
	static constexpr KeyboardAction Kp1Key = 16;
	static constexpr KeyboardAction Kp2Key = 17;
	static constexpr KeyboardAction Kp3Key = 18;
	static constexpr KeyboardAction Kp4Key = 19;
	static constexpr KeyboardAction Kp5Key = 20;
	static constexpr KeyboardAction Kp6Key = 21;
	static constexpr KeyboardAction Kp7Key = 22;
	static constexpr KeyboardAction Kp8Key = 23;
	static constexpr KeyboardAction Kp9Key = 24;
	static constexpr KeyboardAction Kp0Key = 25;
	static constexpr KeyboardAction Num1Key = 26;
	static constexpr KeyboardAction Num2Key = 27;
	static constexpr KeyboardAction Num3Key = 28;
	static constexpr KeyboardAction F1Key = 29;
	static constexpr KeyboardAction F2Key = 30;
	static constexpr KeyboardAction KeyNONE = 31;

#define DOWN	0
#define UP		1

	//key :代表了某一个按键
	//value:代表了,我们规定的一个键盘编号
	using KeyboardMapType = std::unordered_map<uint32_t, KeyboardAction>;

	// GLFW 按键 -> 引擎内部编号，补全常用键位及双人跑酷 2P 小键盘
	static const KeyboardMapType KeyboardActionMap = {
		// WASD + 常用
		{ GLFW_KEY_W, WKey },
		{ GLFW_KEY_S, SKey },
		{ GLFW_KEY_A, AKey },
		{ GLFW_KEY_D, DKey },
		{ GLFW_KEY_J, JKey },
		{ GLFW_KEY_SPACE, SpaceKey },
		{ GLFW_KEY_ESCAPE, EscapeKey },
		{ GLFW_KEY_ENTER, EnterKey },
		{ GLFW_KEY_TAB, TabKey },
		{ GLFW_KEY_LEFT_SHIFT, ShiftKey },
		{ GLFW_KEY_RIGHT_SHIFT, ShiftKey },
		{ GLFW_KEY_LEFT_CONTROL, CtrlKey },
		{ GLFW_KEY_RIGHT_CONTROL, CtrlKey },
		// 方向键
		{ GLFW_KEY_UP, UpKey },
		{ GLFW_KEY_DOWN, DownKey },
		{ GLFW_KEY_LEFT, LeftKey },
		{ GLFW_KEY_RIGHT, RightKey },
		// 小键盘 (2P)
		{ GLFW_KEY_KP_1, Kp1Key },
		{ GLFW_KEY_KP_2, Kp2Key },
		{ GLFW_KEY_KP_3, Kp3Key },
		{ GLFW_KEY_KP_4, Kp4Key },
		{ GLFW_KEY_KP_5, Kp5Key },
		{ GLFW_KEY_KP_6, Kp6Key },
		{ GLFW_KEY_KP_7, Kp7Key },
		{ GLFW_KEY_KP_8, Kp8Key },
		{ GLFW_KEY_KP_9, Kp9Key },
		{ GLFW_KEY_KP_0, Kp0Key },
		// 数字行
		{ GLFW_KEY_1, Num1Key },
		{ GLFW_KEY_2, Num2Key },
		{ GLFW_KEY_3, Num3Key },
		// 功能键
		{ GLFW_KEY_F1, F1Key },
		{ GLFW_KEY_F2, F2Key },
	};

	enum class MouseAction :uint8_t {
		LeftDown,
		RightDown,
		MiddleDown,
		LeftUp,
		RightUp,
		MiddleUp,
		NONE,
	};

	//key:当前哪个按键发生了反应
	//value:对应的up or down, tuple来表达,tuple拥有顺序,std::get<0>拿到的就是第一个mouseAction
	using MouseActionMapType = std::unordered_map<uint32_t, std::tuple<MouseAction, MouseAction>>;

	static const MouseActionMapType MouseActionMap = {
		MouseActionMapType::value_type(GLFW_MOUSE_BUTTON_LEFT, {MouseAction::LeftDown, MouseAction::LeftUp}),
		MouseActionMapType::value_type(GLFW_MOUSE_BUTTON_RIGHT, {MouseAction::RightDown, MouseAction::RightUp}),
		MouseActionMapType::value_type(GLFW_MOUSE_BUTTON_MIDDLE, {MouseAction::MiddleDown, MouseAction::MiddleUp}),
	};

	enum class DataType {
		UnsignedByteType,
		ByteType,
		Int32Type,
		UInt32Type,
		FloatType
	};

	template<typename T>
	static DataType toDataType() {
		if (typeid(T) == typeid(float)) {
			return DataType::FloatType;
		}

		if (typeid(T) == typeid(int)) {
			return DataType::Int32Type;
		}

		if (typeid(T) == typeid(char)) {
			return DataType::ByteType;
		}

		if (typeid(T) == typeid(unsigned char)) {
			return DataType::UnsignedByteType;
		}

		if (typeid(T) == typeid(uint32_t)) {
			return DataType::UInt32Type;
		}

		return DataType::FloatType;
	}

	static unsigned int toGL(const DataType& value) {
		switch (value) {
		case DataType::UnsignedByteType:
			return GL_UNSIGNED_BYTE;
		case DataType::FloatType:
			return GL_FLOAT;
		case DataType::ByteType:
			return GL_BYTE;
		case DataType::Int32Type:
			return GL_INT;
		case DataType::UInt32Type:
			return GL_UNSIGNED_INT;
		default:
			std::cout << "bad" << std::endl;
			return 0;
		}
	}

	static size_t toSize(const DataType& value) {
		switch (value) {
		case DataType::UnsignedByteType:
			return sizeof(unsigned char);
		case DataType::FloatType:
			return sizeof(float);
		case DataType::ByteType:
			return sizeof(char);
		case DataType::Int32Type:
			return sizeof(int);
		case DataType::UInt32Type:
			return sizeof(uint32_t);
		default:
			return 0;
		}
	}

	//events-----------------
	static const std::string DISPOSE = "dispose";

	//material---------------
	namespace MaterialName {
		static const std::string Material = "Material";
		static const std::string MeshBasicMaterial = "MeshBasicMaterial";
		static const std::string MeshPhongMaterial = "MeshPhongMaterial";
		static const std::string MeshPbrMaterial = "MeshPbrMaterial";
		static const std::string CubeMaterial = "CubeMaterial";
		static const std::string DepthMaterial = "DepthMaterial";
		static const std::string SphereCubeMaterial = "SphereCubeMaterial";//球面天空盒shader
		static const std::string MousePickMaterial = "MousePickMaterial"; //鼠标点选
		static const std::string ShaderMaterial = "ShaderMaterial"; //自定义material,另开管线这个有可能没有用
		/// 全屏/NDC 四边形：顶点即裁剪空间，无 model 矩阵；配合 diffuseMap + opacity
		static const std::string MeshScreenSpaceMaterial = "MeshScreenSpaceMaterial";
	};



	//geometry---------------
	enum class BufferAllocType {
		StaticDrawBuffer,
		DynamicDrawBuffer
	};

	static uint32_t toGL(const BufferAllocType& value) {
		switch (value) {
		case BufferAllocType::StaticDrawBuffer:
			return GL_STATIC_DRAW;
		case BufferAllocType::DynamicDrawBuffer:
			return GL_DYNAMIC_DRAW;
		default:
			return 0;
		}
	}

	enum class BufferType {
		ArrayBuffer,
		IndexBuffer
	};

	static uint32_t toGL(const BufferType& value) {
		switch (value) {
		case BufferType::ArrayBuffer:
			return GL_ARRAY_BUFFER;
		case BufferType::IndexBuffer:
			return GL_ELEMENT_ARRAY_BUFFER;
		default:
			return 0;
		}
	}


	//texture----------------
	static constexpr uint32_t MAX_TEXUTRE_COUNT = 8;
	static constexpr GLuint MAX_TEXTURE = GL_TEXTURE0 + 7;

	enum class TextureType {
		Texture2D,
		TextureCubeMap,
		MultiTexture2D // 2026.3.29更新多重纹理类型,真tm难
	};

	static GLuint toGL(const TextureType& value) noexcept {
		switch (value) {
		case TextureType::Texture2D:
			return GL_TEXTURE_2D;
		case TextureType::TextureCubeMap:
			return GL_TEXTURE_CUBE_MAP;
		case TextureType::MultiTexture2D:
			return GL_TEXTURE_2D_MULTISAMPLE; // 2026.3.29更新多重纹理类型
		default:
			return GL_NONE;
		}
	}

	enum class TextureFormat {
		RGB,
		RGBA,
		DepthFormat,
		DepthStencilFormat
	};

	static GLuint toGL(const TextureFormat& format) noexcept {
		switch (format) {
		case TextureFormat::RGB:
			return GL_RGB;
		case TextureFormat::RGBA:
			return GL_RGBA;
		case TextureFormat::DepthFormat:
			return GL_DEPTH_COMPONENT32F;
		case TextureFormat::DepthStencilFormat:
			return GL_DEPTH24_STENCIL8;
		default:
			return 0;
		}
	}

	static uint32_t toStbImageFormat(const TextureFormat& format) {
		switch (format) {
		case TextureFormat::RGB:
			return STBI_rgb;
		case TextureFormat::RGBA:
			return STBI_rgb_alpha;
		default:
			return 0;
		}
	}

	static uint32_t toPixelSize(const TextureFormat& format) {
		switch (format) {
		case TextureFormat::RGB:
			return 24;
		case TextureFormat::RGBA:
			return 32;
		default:
			return 0;
		}
	}

	static uint32_t toByteSize(const TextureFormat& format) {
		switch (format) {
		case TextureFormat::RGB:
			return 3;
		case TextureFormat::RGBA:
			return 4;
		default:
			return 0;
		}
	}

	enum class TextureWrapping {
		RepeatWrapping,
		ClampToEdgeWrapping,
		ClampToBorder,
		MirroredRepeatWrapping,
	};

	static uint32_t toGL(const TextureWrapping& value) {
		switch (value) {
		case TextureWrapping::RepeatWrapping:
			return GL_REPEAT;
		case TextureWrapping::ClampToEdgeWrapping:
			return GL_CLAMP_TO_EDGE;
		case TextureWrapping::MirroredRepeatWrapping:
			return GL_MIRRORED_REPEAT;
		case TextureWrapping::ClampToBorder:
			return GL_CLAMP_TO_BORDER;
		default:
			return 0;
		}
	}

	enum class TextureFilter {
		LinearFilter,
		NearestFilter,
	};

	static uint32_t toGL(const TextureFilter& value) {
		switch (value) {
		case TextureFilter::LinearFilter:
			return GL_LINEAR;
		case TextureFilter::NearestFilter:
			return GL_NEAREST;
		default:
			return 0;
		}
	}

	enum class TextureUsage {
		SamplerTexture,
		RenderTargetTexture
	};

	enum class Side {
		FrontSide,
		BackSide,
		DoubleSide,
		None
	};

	static uint32_t toGL(const Side& side) {
		switch (side) {
		case Side::FrontSide:
			return GL_BACK;
		case Side::BackSide:
			return GL_FRONT;
		default:
			return GL_BACK;
		}
	}

	enum class FrontFace {
		FrontClockWise,
		FrontCounterClockWise,
		None
	};

	static uint32_t toGL(const FrontFace& value) {
		switch (value) {
		case FrontFace::FrontCounterClockWise:
			return GL_CCW;
		case FrontFace::FrontClockWise:
			return GL_CW;
		default:
			return GL_NONE;
		}
	}

	enum class BlendingType {
		DefaultBlending,
		CustomBlending,
		NoBlending,
		None
	};
	enum class BlendingFactor {
		Zero,
		One,
		SrcAlpha,
		OneMinusSrcAlpha,
		None
	};

	static uint32_t toGL(const BlendingFactor& value) {
		switch (value) {
		case BlendingFactor::SrcAlpha:
			return GL_SRC_ALPHA;
		case BlendingFactor::OneMinusSrcAlpha:
			return GL_ONE_MINUS_SRC_ALPHA;
		case BlendingFactor::One:
			return GL_ONE;
		case BlendingFactor::Zero:
			return GL_ZERO;
		default:
			return GL_NONE;
		}
	}

	enum class BlendingEquation {
		AddEquation,
		MinEquation,
		MaxEquation,
		None
	};

	static uint32_t toGL(const BlendingEquation& value) {
		switch (value) {
		case BlendingEquation::AddEquation:
			return GL_FUNC_ADD;
		case BlendingEquation::MaxEquation:
			return GL_MAX;
		case BlendingEquation::MinEquation:
			return GL_MIN;
		default:
			return GL_NONE;
		}
	}

	enum class CompareFunction {
		Less,
		LessOrEqual,
		Bigger,
		BiggerOrEqual,
		None
	};

	static uint32_t toGL(const CompareFunction& value) {
		switch (value) {
		case CompareFunction::Less:
			return GL_LESS;
		case CompareFunction::Bigger:
			return GL_GREATER;
		case CompareFunction::LessOrEqual:
			return GL_LEQUAL;
		case CompareFunction::BiggerOrEqual:
			return GL_GEQUAL;
		default:
			return GL_NONE;
		}
	}

	enum class DrawMode {
		Lines,
		LinesStrip,
		Triangles
	};

	static uint32_t toGL(const DrawMode& value) {
		switch (value) {
		case DrawMode::Lines:
			return GL_LINES;
		case DrawMode::LinesStrip:
			return GL_LINE_STRIP;
		case DrawMode::Triangles:
			return GL_TRIANGLES;
		default:
			return GL_NONE;
		}
	}

	//attributes
	static const std::unordered_map<std::string, uint32_t>  LOCATION_MAP = {
		{"position", 0},
		{"normal", 1},
		{"color", 2},
		{"uv", 3},
		{"skinIndex", 4},
		{"skinWeight", 5},
		{"tangent", 6},
		{"bitangent", 7}
	};

}