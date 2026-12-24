#pragma once
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#endif
#include "ecs/events.hpp"
#include "ecs/entityAdmin.h"
#include "ecs/commands.hpp"
#include "ecs/register.hpp"
#include "ecs/entity.h"
#include "ecs/resource.hpp"

#include "../ff/render/renderer.h"
#include "../ff/camera/perspectiveCamera.h"
#include "../ff/camera/orthographicCamera.h"
#include "../ff/scene/scene.h"
#include "../ff/cameraControl/cameraControl.h"
#include "../ff/lights/directionalLight.h"
#include "../ff/lights/ambientLight.h"
#include "../ff/cameraControl/gameCameraControl.h"
#include "../ff/cameraControl/surroundCameraControl.h"

#include "../ff/loader/textureLoader.h"
#include "../ff/loader/assimpLoader.h"
#include "../ff/loader/cubeTextureLoader.h"
#include "../ff/tools/timer.h"

#include "../ff/render/mousePick/mousePick.hpp"

#include "../ff/render/renderTarget.h"

#include "../ff/geometries/planeGeometry.h"

#include "../ff/objects/group.h"
#include "../ff/objects/mesh.h"
#include "../ff/material/meshBasicMaterial.h"
