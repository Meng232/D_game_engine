#include "driverPrograms.h"
#include "../../tools/identity.h"
#include "../shaders/shaderLib.h"
#include "../../material/depthMaterial.h"
#include "../../log/debugLog.h"
#include "../../objects/skinnedMesh.h"
#include "../../tools/shaderInclude.h"
#include "../../material/ShaderMaterial.h"
#include "../../material/meshPbrMaterial.h"

namespace ff {

	namespace {

		// ShaderMaterial 源文件首行自带 #version；在下一行注入与内置材质相同的 extension + 功能宏（对齐 meshPhong 骨骼/阴影/贴图分支）
		void insertDefinesAfterVersionLine(std::string& shaderSource, const std::string& extensionAndPrefixes) {
			if (extensionAndPrefixes.empty())
				return;
			const auto notSpace = shaderSource.find_first_not_of(" \t\r\n");
			if (notSpace != std::string::npos && shaderSource.compare(notSpace, 8, "#version") == 0) {
				const size_t lineEnd = shaderSource.find('\n', notSpace);
				if (lineEnd == std::string::npos)
					shaderSource.append("\n").append(extensionAndPrefixes);
				else
					shaderSource.insert(lineEnd + 1, extensionAndPrefixes);
				return;
			}
			shaderSource.insert(0, extensionAndPrefixes);
		}

	} // namespace

	//1 需要对很多功能进行#define的操作，从而决定打开哪些代码段
	//2 占位字符串的替换,比如POSITION_LOCATION占位字符串替换为0
	DriverProgram::DriverProgram(const Parameters::Ptr& parameters) noexcept {
		mID = Identity::generateID();



		std::string prefixVertex;
		std::string prefixFragment;

		//1 shader版本字符串（内置材质源码不含 #version；ShaderMaterial 文件自带 #version）
		std::string versionString;

		//2 shader扩展字符串
		std::string extensionString = getExtensionString();

	    prefixVertex.append(parameters->mHasNormal ? "#define HAS_NORMAL\n" : "");
 	    prefixVertex.append(parameters->mHasUV ? "#define HAS_UV\n" : "");
	    prefixVertex.append(parameters->mHasColor ? "#define HAS_COLOR\n" : "");

	    prefixVertex.append(parameters->mShadowMapEnabled ? "#define USE_SHADOWMAP\n" : "");
	    prefixVertex.append(parameters->mSkinning ? "#define USE_SKINNING\n" : "");
	    prefixVertex.append(parameters->mSkinning ? std::string("#define MAX_BONES ") + std::to_string(parameters->mMaxBones) + "\n" : "");
	    prefixVertex.append(parameters->mUseNormalMap ? "#define USE_NORMALMAP\n" : "");
	    prefixVertex.append(parameters->mUseTangent ? "#define USE_TANGENT\n" : "");

		prefixFragment.append(parameters->mHasNormal ? "#define HAS_NORMAL\n" : "");
		prefixFragment.append(parameters->mHasUV ? "#define HAS_UV\n" : "");
		prefixFragment.append(parameters->mHasColor ? "#define HAS_COLOR\n" : "");
		prefixFragment.append(parameters->mHasDiffuseMap ? "#define HAS_DIFFUSE_MAP\n" : "");
		prefixFragment.append(parameters->mHasEnvCubeMap ? "#define USE_ENVMAP\n" : "");
		prefixFragment.append(parameters->mHasSphereEnvCubeMap ? "#define USE_SPHERECUBE\n" : "");
		prefixFragment.append(parameters->mHasSpecularMap ? "#define USE_SPECULARMAP\n" : "");

		prefixFragment.append(parameters->mShadowMapEnabled ? "#define USE_SHADOWMAP\n" : "");
		prefixFragment.append(parameters->mDepthPacking == DepthMaterial::RGBADepthPacking ? "#define DEPTH_PACKING_RGBA\n" : "");
	    prefixFragment.append(parameters->mUseNormalMap ? "#define USE_NORMALMAP\n" : "");
	    prefixFragment.append(parameters->mUseTangent ? "#define USE_TANGENT\n" : "");
	    prefixFragment.append(parameters->mHasRoughnessMap ? "#define HAS_ROUGHNESS_MAP\n" : "");

		if (parameters->mShaderID != MaterialName::ShaderMaterial)
			versionString = "#version 330 core\n";



		//4 从parameters里面取出来vs/fs基础功能代码
		auto vertexString = parameters->mVertex;
		auto fragmentString = parameters->mFragment;

		replaceAttributeLocations(vertexString);
		replaceAttributeLocations(fragmentString);

		replaceLightNumbers(vertexString, parameters);
		replaceLightNumbers(fragmentString, parameters);

		if (parameters->mShaderID == MaterialName::ShaderMaterial) {
			const std::string injV = extensionString + prefixVertex;
			const std::string injF = extensionString + prefixFragment;
			insertDefinesAfterVersionLine(vertexString, injV);
			insertDefinesAfterVersionLine(fragmentString, injF);
		} else {
			vertexString = versionString + extensionString + prefixVertex + vertexString;
			fragmentString = versionString + extensionString + prefixFragment + fragmentString;
		}

		auto vertex = vertexString.c_str();
		auto fragment = fragmentString.c_str();

		/*std::cout << "位置在diverPrograms.cpp" << std::endl;
		std::cout << "打印信息在driverProgram::DriverProgram构造函数里" << std::endl;
		std::cout << vertex << std::endl;
		std::cout << fragment << std::endl;
		std::cout << "----------------------------------------------------" << std::endl;
		std::cout << std::endl;
		std::cout << std::endl;*/

		//shader的编译与链接
		uint32_t vertexID = 0, fragID = 0;
		char infoLog[512];
		int  successFlag = 0;

		vertexID = glCreateShader(GL_VERTEX_SHADER);
		glShaderSource(vertexID, 1, &vertex, NULL);
		glCompileShader(vertexID);

		//获取错误信息
		glGetShaderiv(vertexID, GL_COMPILE_STATUS, &successFlag);
		if (!successFlag)
		{
			glGetShaderInfoLog(vertexID, 512, NULL, infoLog);
			std::cout << infoLog << std::endl;
		}

		fragID = glCreateShader(GL_FRAGMENT_SHADER);
		glShaderSource(fragID, 1, &fragment, NULL);
		glCompileShader(fragID);

		glGetShaderiv(fragID, GL_COMPILE_STATUS, &successFlag);
		if (!successFlag)
		{
			glGetShaderInfoLog(fragID, 512, NULL, infoLog);
			std::cout << infoLog << std::endl;
		}

		//链接
		mProgram = glCreateProgram();
		glAttachShader(mProgram, vertexID);
		glAttachShader(mProgram, fragID);
		glLinkProgram(mProgram);

		glGetProgramiv(mProgram, GL_LINK_STATUS, &successFlag);
		if (!successFlag)
		{
			glGetProgramInfoLog(mProgram, 512, NULL, infoLog);
			std::cout << infoLog << std::endl;
		}
		glDeleteShader(vertexID);
		glDeleteShader(fragID);

		DebugLog::getInstance()->beginPrintUniformInfo(parameters->mShaderID);
		mUniforms = DriverUniforms::create(mProgram);
		DebugLog::getInstance()->end();
	}

	DriverProgram::~DriverProgram() noexcept {
		glDeleteProgram(mProgram);
	}

	/*
	* 替换占位,因为glsl中 location = 0 有个数字,需要替换,这个LOCATION_MAP就是这个
	*/
	void DriverProgram::replaceAttributeLocations(std::string& shader) noexcept {
		//1 通过正则表达式，匹配相应的占位符，比如可以匹配  POSITION_LOCATION
		//2 匹配成功之后，replace功能来将POSITION_LOCATION字符串替换为“0”
		
		//pattern-replace
		std::unordered_map<std::string, std::string> replaceMap = {
			{"POSITION_LOCATION", std::to_string(LOCATION_MAP.at("position"))},
			{"NORMAL_LOCATION", std::to_string(LOCATION_MAP.at("normal"))},
			{"UV_LOCATION", std::to_string(LOCATION_MAP.at("uv"))},
			{"COLOR_LOCATION", std::to_string(LOCATION_MAP.at("color"))},
			{"SKINNING_INDICES_LOCATION", std::to_string(LOCATION_MAP.at("skinIndex"))},
			{"SKINNING_WEIGHTS_LOCATION", std::to_string(LOCATION_MAP.at("skinWeight"))},
			{"TANGENT_LOCATION", std::to_string(LOCATION_MAP.at("tangent"))},
			{"BITANGENT_B_LOCATION", std::to_string(LOCATION_MAP.at("bitangent"))},
		};

		for (const auto& iter : replaceMap) {
			//iter.first = 占位符字符串
			//iter.second = location数字的字符串

			//使用c++的正则表达式进行替换，直接使用占位符的字符串初始化了regex
			std::regex pattern(iter.first);

			//扫描整个shader字符串，只要发现符合pattern的字符串，就要替换为iter.second
			shader = std::regex_replace(shader, pattern, iter.second);
		}
	}

	void DriverProgram::replaceLightNumbers(std::string& shader, const Parameters::Ptr& parameters) noexcept {
		//pattern-replace
		std::unordered_map<std::string, std::string> replaceMap = {
			{"NUM_DIR_LIGHTS", std::to_string(parameters->mDirectionalLightCount)},
			{"NUM_DIR_LIGHT_SHADOWS", std::to_string(parameters->mNumDirectionalLightShadows)},
		};

		for (const auto& iter : replaceMap) {
			std::regex pattern(iter.first);
			shader = std::regex_replace(shader, pattern, iter.second);
		}
	}

	std::string DriverProgram::getExtensionString() noexcept {
		std::string extensionString = "";
		extensionString.append("#extension GL_ARB_separate_shader_objects : enable\n");

		return extensionString;
	}

	void DriverProgram::uploadUniforms(UniformHandleMap& uniformMap, const DriverTextures::Ptr& textures) {
		mUniforms->upload(uniformMap, textures);
	}

//--------driver programs----------------------------
	DriverPrograms::DriverPrograms() noexcept {}

	DriverPrograms::~DriverPrograms() noexcept {}

	DriverProgram::Ptr DriverPrograms::acquireProgram(const DriverProgram::Parameters::Ptr& parameters, HashType cacheKey) noexcept {
		//虽然在当前Material对应的DriverMaterial当中，并没有找到曾经使用过的符合本Paramters的DriverProgram
		//但是从全局角度，其他Material可能曾经使用过符合本Parameters的DriverProgram
		auto iter = mPrograms.find(cacheKey);

		if (iter != mPrograms.end()) {
			return iter->second;
		}

		auto program = DriverProgram::create(parameters);
		program->mCacheKey = cacheKey;
		mPrograms.insert(std::make_pair(cacheKey, program));
		//一旦调用本函数，则外部肯定有一个renderItem需要引用本program
		//可能有多个material都曾经使用过当前这个DriverProgram,假设当前存活两个物体，两个不同的materials。而且假设
		//这两个materials都使用了本DriverProgram，那么RefCount就是2
		program->mRefCount++;

		return program;
	}

	//本函数被调用，意味着外界某个renderItem释放了对本Driverprogram的使用
	void DriverPrograms::release(const DriverProgram::Ptr& program) noexcept {
		if (--program->mRefCount == 0) {
			mPrograms.erase(program->mCacheKey);
		}
	}

	DriverProgram::Parameters::Ptr DriverPrograms::getParameters(
		const Material::Ptr& material,
		const Object3D::Ptr& object,
		const DriverLights::Ptr& lights,
		const DriverShadowMap::Ptr& shadowMap
	) noexcept {

		auto renderObject = std::static_pointer_cast<RenderableObject>(object);
		auto geometry = renderObject->getGeometry();

		//新建一个parameters
		auto parameters = DriverProgram::Parameters::create();

        //shaderID 就是 material的类型
		auto shaderID = material->getType();
		auto shaderIter = ShaderLib.find(shaderID);
		if (shaderIter == ShaderLib.end()) {
			//std::cout << "渲染出错" << std::endl;
			return nullptr;
		}

		parameters->mShaderID = material->getType();
		//shaderIter->second 即 shader struct object
		parameters->mVertex = shaderIter->second.mVertex;
		parameters->mFragment = shaderIter->second.mFragment;

		parameters->mShadowMapEnabled = shadowMap->mEnabled;
		parameters->mDirectionalLightCount = lights->mState.mDirectionalCount;
		parameters->mNumDirectionalLightShadows = lights->mState.mNumDirectionalShadows;

		if (geometry->hasAttribute("normal")) {
			parameters->mHasNormal = true;
		}

		if (geometry->hasAttribute("uv")) {
			parameters->mHasUV = true;
		}

		if (geometry->hasAttribute("color")) {
			parameters->mHasColor = true;
		}

		if (material->mDiffuseMap != nullptr) {
			parameters->mHasDiffuseMap = true;
		}

		if (material->mEnvMap != nullptr) { //这里要改一下
			parameters->mHasEnvCubeMap = true;
		}

		if (material->mSphereEnvMap != nullptr) {
			parameters -> mHasSphereEnvCubeMap = true;
		}

		if (material->mSpecularMap != nullptr) {
			parameters->mHasSpecularMap = true;
		}

		if (material->mNormalMap != nullptr) {
			parameters->mUseNormalMap = true;
		}

		if (material->mIsMeshPbrMaterial) {
			auto pbrMat = std::static_pointer_cast<MeshPbrMaterial>(material);
			if (pbrMat->mRoughnessMap != nullptr)
				parameters->mHasRoughnessMap = true;
		}
		
		if (object->mIsRenderableObject) {
			auto renderableObject = std::static_pointer_cast<RenderableObject>(object);
			auto geometry = renderableObject->getGeometry();
			parameters->mUseTangent = geometry->hasAttribute("tangent");
		}

		if (material->mIsDepthMaterial) {
			auto depthMaterial = std::static_pointer_cast<DepthMaterial>(material);
			parameters->mDepthPacking = depthMaterial->mPacking;
		}

		if (object->mIsSkinnedMesh) {
			auto skinnedMesh = std::static_pointer_cast<SkinnedMesh>(object);
			parameters->mSkinning = true;
			parameters->mMaxBones = skinnedMesh->mSkeleton->mBones.size();
		}


		if (material->mIsShaderMaterial) {


			auto materialP = std::static_pointer_cast<ShaderMaterial>(material);

			auto& verStr = parameters->mVertex;
			std::string error = "";
			if (!ff::ShaderIncludeLoader::loadWithIncludes(materialP->mVertexShaderPath, verStr, &error)) {
				assert(((void)error, false));
			}
			auto& fraStr = parameters->mFragment;
			if (!ff::ShaderIncludeLoader::loadWithIncludes(materialP->mFragmentShaderPath, fraStr, &error)) {
				assert(((void)error, false));
			}

		}
		return parameters;
	}

	//根据传入Material类型的不同，返回其必须的UniformHandleMap
	UniformHandleMap DriverPrograms::getUniforms(const Material::Ptr& material) noexcept {
		UniformHandleMap uniforms{};

		auto shaderID = material->getType();
		auto shaderIter = ShaderLib.find(shaderID);

		if (shaderIter != ShaderLib.end()) {
			uniforms = shaderIter->second.mUniformMap;
		}

		return uniforms;
	}

	//这里改成在预处理中算
	HashType DriverPrograms::getProgramCacheKey(const DriverProgram::Parameters::Ptr& parameters) noexcept {
		std::hash<std::string> hasher;

		std::string keyString;

		keyString.append(parameters->mShaderID);
		keyString.append(parameters->mVertex);
		keyString.append(parameters->mFragment);
		keyString.append(std::to_string(parameters->mHasNormal));
		keyString.append(std::to_string(parameters->mHasUV));
		keyString.append(std::to_string(parameters->mHasColor));
		keyString.append(std::to_string(parameters->mHasDiffuseMap));
		keyString.append(std::to_string(parameters->mHasEnvCubeMap));
		keyString.append(std::to_string(parameters->mHasSphereEnvCubeMap));
		keyString.append(std::to_string(parameters->mHasSpecularMap));
		keyString.append(std::to_string(parameters->mDirectionalLightCount));
		keyString.append(std::to_string(parameters->mNumDirectionalLightShadows));
		keyString.append(std::to_string(parameters->mSkinning));
		keyString.append(std::to_string(parameters->mMaxBones));
		keyString.append(std::to_string(parameters->mUseNormalMap));
		keyString.append(std::to_string(parameters->mUseTangent));
		keyString.append(std::to_string(parameters->mDepthPacking));
		keyString.append(std::to_string(parameters->mHasRoughnessMap));

		return hasher(keyString);
	}
}