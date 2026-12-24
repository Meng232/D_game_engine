#pragma once
#include "../global/base.h"
#include "../global/constant.h"
#include "../textures/texture.h"
#include "../textures/cubeTexture.h"

namespace ff {
	//材质类，描述一个mesh绘制的时候，用什么贴图，走什么样的管线，过什么样的shader
	//根据材质类型不同，可能会有一些特殊参数
	//多个mesh可以应用同一个材质Material Ptr
	class MaterialTypeChecker {
	public:
		bool mIsMaterial = false;
		bool mIsMeshBasicMaterial = false;
		bool mIsMeshPhongMaterial = false;
		bool mIsMeshPbrMaterial = false;
		bool mIsLineBasicMaterial = false;
		bool mIsCubeMaterial = false;
		bool mIsSphereCubeMaterial = false;
		bool mIsDepthMaterial = false;
		bool mIsMousePickMaterial = false; //鼠标点选唯一颜色
		bool mIsShaderMaterial = false;
		bool mIsMeshScreenSpaceMaterial = false;
	};

	class Material:public MaterialTypeChecker {
	public:
		//使用智能指针管理
		using Ptr = std::shared_ptr<Material>;
		static Ptr create() {
			return std::make_shared <Material>();
		}

		Material() noexcept;

		~Material() noexcept;

	public:
		std::string getType() const noexcept { return mType; }
		ID getID() const noexcept { return mID; }

		//表示再backend里面，是否需要更新材质参数
		bool		mNeedsUpdate{ true };

		//version 用于首次解析
		uint32_t	mVersion{ 1 };

		//raster
		FrontFace	mFrontFace{ FrontFace::FrontCounterClockWise };
		Side		mSide{ Side::DoubleSide };
		//现在要绘制的mesh，是使用三角形啊 线啊
		DrawMode	mDrawMode{ DrawMode::Triangles };

		//blending
		bool				mTransparent{ false };//控制是否开启blending
		float				mOpacity{ 1.0f };//透明度，越小，越透明
		BlendingType		mBlendingType{ BlendingType::CustomBlending };
		BlendingFactor		mBlendSrc{ BlendingFactor::SrcAlpha };
		BlendingFactor		mBlendDst{ BlendingFactor::OneMinusSrcAlpha };
		BlendingEquation	mBlendEquation{ BlendingEquation::AddEquation };
		// Alpha 通道须用 (ONE, ONE_MINUS_SRC_ALPHA) 才能与 RGB 的 (SRC_ALPHA, ONE_MINUS_SRC_ALPHA) 组成正确的「over」；
		// 否则 A_dst = As²，且 RGB 已预乘时再乘 A 会导致叠到主缓冲时几乎看不见（剧情 PNG 等）。
		BlendingFactor		mBlendSrcAlpha{ BlendingFactor::One };
		BlendingFactor		mBlendDstAlpha{ BlendingFactor::OneMinusSrcAlpha };
		BlendingEquation	mBlendEquationAlpha{ BlendingEquation::AddEquation };
		
		//depth
		bool mDepthTest{ true }; //是否开启深度检测
		bool mDepthWrite{ true };//是否在深度检测通过后，用本物体的深度覆盖原来的深度
		CompareFunction mDepthFunction{ CompareFunction::LessOrEqual };
		double mDepthClearColor{ 1.0 };

		//diffuse
		Texture::Ptr	mDiffuseMap{ nullptr };

		//envMap
		CubeTexture::Ptr	mEnvMap{ nullptr };

		//sphereEnvMap
		Texture::Ptr    mSphereEnvMap{ nullptr };

		//normalMap
		Texture::Ptr	mNormalMap{ nullptr };

		//specularMap
		Texture::Ptr	mSpecularMap{ nullptr };
	public:
		void setType(std::string _type) { mType = _type; }

	protected:
		ID mID{ 0 };
		std::string mType;
	};
}