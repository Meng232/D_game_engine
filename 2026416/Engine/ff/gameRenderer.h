#pragma once

// FF渲染引擎核心头文件
#include "global/base.h"
#include "global/config.h"
#include "global/constant.h"
#include "global/eventDispatcher.h"

// FF核心组件
#include "core/object3D.h"
#include "core/geometry.h"

// FF几何体
#include "geometries/boxGeometry.h"
#include "geometries/planeGeometry.h"

// FF相机
#include "camera/camera.h"
#include "camera/perspectiveCamera.h"
#include "camera/orthographicCamera.h"

// FF相机控制
#include "cameraControl/cameraControl.h"
#include "cameraControl/gameCameraControl.h"
#include "cameraControl/surroundCameraControl.h"

// FF材质
#include "material/material.h"
#include "material/meshBasicMaterial.h"
#include "material/meshPhongMaterial.h"
#include "material/cubeMaterial.h"

// FF光源
#include "lights/light.h"
#include "lights/ambientLight.h"
#include "lights/directionalLight.h"

// FF对象
#include "objects/mesh.h"
#include "objects/group.h"

// FF场景
#include "scene/scene.h"

// FF渲染器
#include "render/renderer.h"
#include "render/renderTarget.h"

// FF加载器
#include "loader/loader.h"
#include "loader/textureLoader.h"

// FF数学工具
#include "tools/timer.h"
#include "tools/identity.h"

#include <memory>