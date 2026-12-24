#include "shaderLib/meshBasicShader.h"
#include "shaderLib/meshScreenSpaceShader.h"
#include "shaderLib/cubeShader.h"
#include "shaderLib/meshPhongShader.h"
#include "shaderLib/meshPbrShader.h"
#include "shaderLib/depthShader.h"
#include "shaderLib/sphereCubeShader.h"
#include "shaderLib/mousePickShader.h"
#include "../../global/constant.h"
#include "uniformsLib.h"

namespace ff {

	struct Shader {
		//当前这个Shader，特殊的必须要的UniformMap
		UniformHandleMap mUniformMap{};
		std::string mVertex;
		std::string mFragment;
	};

	//key-materialtypeName  value ->shader struct object
	static const std::unordered_map<std::string, Shader> ShaderLib = {
		{
			MaterialName::MeshBasicMaterial,

			//第一个参数是拿出我下面vertex 和 fragment所需要的全部unifrom
		    //并且键值都是空的,需要在后面添加,在后面添加
			{
				merge({
					UniformsLib.at("common")
				}),

				meshBasic::vertex, 
				meshBasic::fragment
			}
		},
		{
			MaterialName::MeshScreenSpaceMaterial,
			{
				merge({
					UniformsLib.at("common")
				}),
				meshScreenSpace::vertex,
				meshScreenSpace::fragment
			}
		},
		{
			MaterialName::MeshPhongMaterial ,
			{
				merge({
					UniformsLib.at("common"),
					UniformsLib.at("normalMap"),
					UniformsLib.at("specularMap")
				}),

				meshPhong::vertex,
				meshPhong::fragment
			}
		},
		{
			MaterialName::MeshPbrMaterial,
			{
				merge({
					UniformsLib.at("common"),
					UniformsLib.at("normalMap"),
					UniformsLib.at("pbrMaps")
				}),

				meshPbr::vertex,
				meshPbr::fragment
			}
		},
		{
			MaterialName::CubeMaterial ,
			{
				merge({
					UniformsLib.at("envMap")
				}),

				cube::vertex,
				cube::fragment
			}
		},
		{
			MaterialName::DepthMaterial ,
			{
				merge({}),

				depth::vertex,
				depth::fragment
			}
		},
		{
			MaterialName::SphereCubeMaterial ,
      		{
			    merge({
					UniformsLib.at("sphereCubeMap")
					}),

				sphereEntCube::vertex,
				sphereEntCube::fragment
            }
        },
		{
			MaterialName::MousePickMaterial ,
			{
				merge({
					UniformsLib.at("mousePickColor")
					}),

				mousePick::vertex,
				mousePick::fragment
			}
		},
		{
			MaterialName::ShaderMaterial ,
			{
				merge({
					}),
				shaderMaterial::vertex,
				shaderMaterial::fragment
			}
		}
	};

}