#include "physicsDebugBoxes.h"

#include "../../src/component/basisComponent.h"
#include "../../src/component/sceneSystem.h"
#include "../../../gg/ecs/querier.hpp"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace {

RC::Vbo make_unit_cube_solid_vbo() {
	// 中心原点、边长 1（[-0.5,0.5]），与 Scale(extents) 配合即世界 AABB
	const f32 v = 0.5f;
	std::vector<f32> positions;
	std::vector<f32> normals;
	std::vector<f32> uvs;
	positions.reserve(36 * 3);
	normals.reserve(36 * 3);
	uvs.reserve(36 * 2);

	auto face = [&](f32 nx, f32 ny, f32 nz,
		f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1,
		f32 x2, f32 y2, f32 z2, f32 x3, f32 y3, f32 z3) {
		const f32 p[4][3] = { { x0, y0, z0 }, { x1, y1, z1 }, { x2, y2, z2 }, { x3, y3, z3 } };
		const int tri[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };
		for (const auto& t : tri) {
			for (int k = 0; k < 3; ++k) {
				const int i = t[k];
				positions.push_back(p[i][0]);
				positions.push_back(p[i][1]);
				positions.push_back(p[i][2]);
				normals.push_back(nx);
				normals.push_back(ny);
				normals.push_back(nz);
				uvs.push_back(0.0f);
				uvs.push_back(0.0f);
			}
		}
	};

	face(0.0f, 0.0f, 1.0f,
		-v, -v, v, v, -v, v, v, v, v, -v, v, v);
	face(0.0f, 0.0f, -1.0f,
		v, -v, -v, -v, -v, -v, -v, v, -v, v, v, -v);
	face(0.0f, 1.0f, 0.0f,
		-v, v, -v, -v, v, v, v, v, v, v, v, -v);
	face(0.0f, -1.0f, 0.0f,
		-v, -v, v, -v, -v, -v, v, -v, -v, v, -v, v);
	face(1.0f, 0.0f, 0.0f,
		v, -v, v, v, -v, -v, v, v, -v, v, v, v);
	face(-1.0f, 0.0f, 0.0f,
		-v, -v, -v, -v, -v, v, -v, v, v, -v, v, -v);

	RC::Vbo vbo;
	vbo.addVbo("position", 3, std::move(positions));
	vbo.addVbo("normal", 3, std::move(normals));
	vbo.addVbo("uv", 2, std::move(uvs));
	return vbo;
}

static void couple_rope_bead_rgb(int beadPaletteIndex, f32& cr, f32& cg, f32& cb) {
	// 麻绳/棕褐系，索引循环使相邻珠常见色交替
	static constexpr f32 palette[][3] = {
		{ 0.52f, 0.36f, 0.24f },
		{ 0.44f, 0.30f, 0.20f },
		{ 0.58f, 0.42f, 0.30f },
		{ 0.48f, 0.34f, 0.22f },
		{ 0.54f, 0.40f, 0.28f },
		{ 0.46f, 0.32f, 0.26f },
		{ 0.50f, 0.38f, 0.27f },
	};
	const int n = static_cast<int>(sizeof(palette) / sizeof(palette[0]));
	const int k = (beadPaletteIndex % n + n) % n;
	cr = palette[k][0];
	cg = palette[k][1];
	cb = palette[k][2];
}

RC::Vbo make_unit_icosahedron_vbo(f32 cr, f32 cg, f32 cb) {
	// 12 顶点二十面体，顶点到原点距离归一化后再缩到半径 0.5（与 debug 立方体同量级）
	const f32 t = (1.0f + std::sqrt(5.0f)) * 0.5f;
	const f32 raw[12][3] = {
		{ -1.0f, t, 0.0f },
		{ 1.0f, t, 0.0f },
		{ -1.0f, -t, 0.0f },
		{ 1.0f, -t, 0.0f },
		{ 0.0f, -1.0f, t },
		{ 0.0f, 1.0f, t },
		{ 0.0f, -1.0f, -t },
		{ 0.0f, 1.0f, -t },
		{ t, 0.0f, -1.0f },
		{ t, 0.0f, 1.0f },
		{ -t, 0.0f, -1.0f },
		{ -t, 0.0f, 1.0f },
	};
	f32 p[12][3]{};
	for (int i = 0; i < 12; ++i) {
		const f32 x = raw[i][0];
		const f32 y = raw[i][1];
		const f32 z = raw[i][2];
		const f32 len = std::sqrt(x * x + y * y + z * z);
		if (len > 1.0e-8f) {
			const f32 s = 0.5f / len;
			p[i][0] = x * s;
			p[i][1] = y * s;
			p[i][2] = z * s;
		}
	}
	static const int faces[20][3] = {
		{ 0, 11, 5 },
		{ 0, 5, 1 },
		{ 0, 1, 7 },
		{ 0, 7, 10 },
		{ 0, 10, 11 },
		{ 1, 5, 9 },
		{ 5, 11, 4 },
		{ 11, 10, 2 },
		{ 10, 7, 6 },
		{ 7, 1, 8 },
		{ 3, 9, 4 },
		{ 3, 4, 2 },
		{ 3, 2, 6 },
		{ 3, 6, 8 },
		{ 3, 8, 9 },
		{ 4, 9, 5 },
		{ 2, 4, 11 },
		{ 6, 2, 10 },
		{ 8, 6, 7 },
		{ 9, 8, 1 },
	};

	std::vector<f32> positions;
	std::vector<f32> normals;
	std::vector<f32> uvs;
	std::vector<f32> colors;
	positions.reserve(20 * 3 * 3);
	normals.reserve(20 * 3 * 3);
	uvs.reserve(20 * 3 * 2);
	colors.reserve(20 * 3 * 3);

	for (const auto& f : faces) {
		const f32* a = p[f[0]];
		const f32* b = p[f[1]];
		const f32* c = p[f[2]];
		f32 e1x = b[0] - a[0];
		f32 e1y = b[1] - a[1];
		f32 e1z = b[2] - a[2];
		f32 e2x = c[0] - a[0];
		f32 e2y = c[1] - a[1];
		f32 e2z = c[2] - a[2];
		f32 nx = e1y * e2z - e1z * e2y;
		f32 ny = e1z * e2x - e1x * e2z;
		f32 nz = e1x * e2y - e1y * e2x;
		const f32 nl = std::sqrt(nx * nx + ny * ny + nz * nz);
		if (nl > 1.0e-8f) {
			nx /= nl;
			ny /= nl;
			nz /= nl;
		}
		for (int k = 0; k < 3; ++k) {
			const f32* v = p[f[k]];
			positions.push_back(v[0]);
			positions.push_back(v[1]);
			positions.push_back(v[2]);
			normals.push_back(nx);
			normals.push_back(ny);
			normals.push_back(nz);
			uvs.push_back(0.0f);
			uvs.push_back(0.0f);
			colors.push_back(cr);
			colors.push_back(cg);
			colors.push_back(cb);
		}
	}

	RC::Vbo vbo;
	vbo.addVbo("position", 3, std::move(positions));
	vbo.addVbo("normal", 3, std::move(normals));
	vbo.addVbo("uv", 2, std::move(uvs));
	vbo.addVbo("color", 3, std::move(colors));
	return vbo;
}

} // namespace

gg::EntityID physics_debug_spawn_aabb_box(gg::Commands& cmd, const gm::vec3& minB, const gm::vec3& maxB) {
	const gm::vec3 center{
		(minB[0] + maxB[0]) * 0.5f,
		(minB[1] + maxB[1]) * 0.5f,
		(minB[2] + maxB[2]) * 0.5f
	};
	const gm::vec3 ext{
		maxB[0] - minB[0],
		maxB[1] - minB[1],
		maxB[2] - minB[2]
	};

	RC::Vbo vbo = make_unit_cube_solid_vbo();
	const std::string dbgTex = "assets/textures/cat.png";

	//std::cout << "成功 " << std::endl;

	return cmd.spawnEntity<Position, Rotation, Scale, RC::RenderObject, RC::Vbo, RC::Material, RC::Uniforms>(
		Position(center[0], center[1], center[2]),
		Rotation(0.0f, 0.0f, 0.0f),
		Scale(ext[0], ext[1], ext[2]),
		RC::RenderObject("game"),
		std::move(vbo),
		RC::Material(RC::MaterialType::PBR),
		RC::Uniforms(RC::make_uniform(RC::MaterialInfo::DiffuseMap, dbgTex)));
}

gg::EntityID physics_debug_spawn_rope_visual(gg::Commands& cmd) {
	RC::Vbo vbo = make_unit_cube_solid_vbo();
	const std::string dbgTex = "assets/textures/cat.png";
	return cmd.spawnEntity<Position, Rotation, Scale, RC::RenderObject, RC::Vbo, RC::Material, RC::Uniforms>(
		Position(0.0f, 0.0f, 0.0f),
		Rotation(0.0f, 0.0f, 0.0f),
		Scale(1.0f, 1.0f, 1.0f),
		RC::RenderObject("game"),
		std::move(vbo),
		RC::Material(RC::MaterialType::PBR),
		RC::Uniforms(RC::make_uniform(RC::MaterialInfo::DiffuseMap, dbgTex)));
}

void physics_debug_sync_rope_visual(gg::Querier* q, gg::EntityID rope, const gm::vec3& pa, const gm::vec3& pb, f32 thickness) {
	if (!rope || !q)
		return;
	if (!q->isHasComponent<Position>(rope) || !q->isHasComponent<Rotation>(rope) || !q->isHasComponent<Scale>(rope))
		return;

	const f32 dx = pb[0] - pa[0];
	const f32 dz = pb[2] - pa[2];
	f32 dist = std::sqrt(dx * dx + dz * dz);
	if (dist < 1.0e-4f)
		dist = 1.0e-4f;

	const f32 midX = (pa[0] + pb[0]) * 0.5f;
	const f32 midY = (pa[1] + pb[1]) * 0.5f + 0.5f;
	const f32 midZ = (pa[2] + pb[2]) * 0.5f;

	const f32 yawRad = std::atan2(dx, dz);
	const f32 yawDeg = gm::radians_to_degrees(yawRad);

	auto* ps = q->getComponent<Position>(rope);
	auto* rot = q->getComponent<Rotation>(rope);
	auto* sc = q->getComponent<Scale>(rope);
	ps->setPosition(midX, midY, midZ);
	rot->setRotation<0>(0.0f);
	rot->setRotation<1>(yawDeg);
	rot->setRotation<2>(0.0f);
	sc->setScale<0>(dist);
	sc->setScale<1>(thickness);
	sc->setScale<2>(thickness);
}

gg::EntityID physics_debug_spawn_rope_bead(gg::Commands& cmd, f32 uniformScale, int beadPaletteIndex) {
	if (uniformScale <= 0.0f || !std::isfinite(static_cast<double>(uniformScale)))
		uniformScale = kCoupleRopeBeadUniformScale;
	f32 cr = 0.5f, cg = 0.35f, cb = 0.24f;
	couple_rope_bead_rgb(beadPaletteIndex, cr, cg, cb);
	RC::Vbo vbo = make_unit_icosahedron_vbo(cr, cg, cb);
	// PBR：无贴图，顶点色作 albedo（meshPbr 含 color chunk）
	return cmd.spawnEntity<Position, Rotation, Scale, RC::RenderObject, RC::Vbo, RC::Material, RC::Uniforms>(
		Position(0.0f, 0.0f, 0.0f),
		Rotation(0.0f, 0.0f, 0.0f),
		Scale(uniformScale, uniformScale, uniformScale),
		RC::RenderObject("game"),
		std::move(vbo),
		RC::Material(RC::MaterialType::PBR),
		RC::Uniforms());
}
