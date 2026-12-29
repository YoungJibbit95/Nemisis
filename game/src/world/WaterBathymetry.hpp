#pragma once

// One-time Aurelia water depth from the placed shoreline geometry. UV1 is used
// only when it is absent from the source mesh and no material requests it.
#include "nemisis/world/AuthoredMeshes.hpp"
#include "novacore/assets/GltfDocument.hpp"
#include "novacore/render/Renderer.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <vector>

namespace nemisis::world::bathymetry {
using novacore::math::Vec3;
using novacore::world::WorldMeshInstance;
using novacore::world::WorldObject;

inline Vec3 worldPoint(Vec3 p, const WorldObject& o, const WorldMeshInstance& m) {
    constexpr float radians = 0.01745329251994329577F;
    p = {p.x * m.scale.x, p.y * m.scale.y, p.z * m.scale.z};
    const auto r = m.rotationDegrees;
    const float cz = std::cos(r.z * radians), sz = std::sin(r.z * radians);
    p = {cz * p.x - sz * p.y, sz * p.x + cz * p.y, p.z};
    const float cx = std::cos(r.x * radians), sx = std::sin(r.x * radians);
    p = {p.x, cx * p.y - sx * p.z, sx * p.y + cx * p.z};
    const float cy = std::cos(r.y * radians), sy = std::sin(r.y * radians);
    return {cy * p.x + sy * p.z + o.position.x, p.y + o.position.y, -sy * p.x + cy * p.z + o.position.z};
}
inline bool finite(Vec3 p) {
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}
inline float edgeDistance(Vec3 p, Vec3 a, Vec3 b) {
    const float x = b.x - a.x, z = b.z - a.z, d = x * x + z * z;
    const float t = d > 1e-12F ? std::clamp(((p.x - a.x) * x + (p.z - a.z) * z) / d, 0.F, 1.F) : 0.F;
    return std::hypot(p.x - (a.x + t * x), p.z - (a.z + t * z));
}
inline bool materialUsesUv1(const novacore::assets::GltfMaterialData& m) {
    const std::array<int, 5> indices{m.baseColorTextureIndex, m.metallicRoughnessTextureIndex, m.normalTextureIndex,
                                     m.emissiveTextureIndex, m.occlusionTextureIndex};
    const std::array<std::uint32_t, 5> coords{m.baseColorTexCoord, m.metallicRoughnessTexCoord, m.normalTexCoord,
                                              m.emissiveTexCoord, m.occlusionTexCoord};
    for (std::size_t i = 0; i < indices.size(); ++i)
        if (indices[i] >= 0 &&
            (m.textureTransforms[i].texCoord == 1 || (m.textureTransforms[i].texCoord < 0 && coords[i] == 1)))
            return true;
    return false;
}

// False leaves the shared mesh untouched. Bounded work keeps authored maps safe.
inline bool apply(AuthoredMeshes& set) {
#if !defined(NOVACORE_RENDER_HAS_MESH_WATER_DEPTH)
    (void)set;
    return false;
#else
    constexpr std::string_view lakeId = "env_aur_lago_acqua";
    const WorldObject* lakeObject = nullptr;
    for (const auto& o : set.instances) {
        const auto* i = std::get_if<WorldMeshInstance>(&o.data);
        if (i && i->assetId == lakeId) {
            if (lakeObject)
                return false; // a shared mesh cannot hold per-instance depths
            lakeObject = &o;
        }
    }
    auto found = set.assets.find(std::string(lakeId));
    if (!lakeObject || found == set.assets.end() || !found->second)
        return false;
    const auto& original = *found->second;
    if (original.primitives.size() != 1)
        return false;
    for (const auto& m : original.materials)
        if (materialUsesUv1(m))
            return false;
    const auto& water = original.primitives.front();
    if (!water.texcoords1.empty() || water.positions.size() < 3 || water.positions.size() > 32768 ||
        water.indices.empty() || water.indices.size() % 3 || water.indices.size() > 393216)
        return false;
    const auto& instance = std::get<WorldMeshInstance>(lakeObject->data);
    std::vector<Vec3> points;
    points.reserve(water.positions.size());
    float minX = std::numeric_limits<float>::max(), maxX = -minX, minZ = minX, maxZ = -minX;
    for (auto p : water.positions) {
        p = worldPoint(p, *lakeObject, instance);
        if (!finite(p))
            return false;
        points.push_back(p);
        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
        minZ = std::min(minZ, p.z);
        maxZ = std::max(maxZ, p.z);
    }
    if (!std::isfinite(maxX - minX) || !std::isfinite(maxZ - minZ) || maxX - minX < 0.01F || maxZ - minZ < 0.01F)
        return false;
    using Edge = std::pair<std::uint32_t, std::uint32_t>;
    std::map<Edge, unsigned> edges;
    for (std::size_t i = 0; i < water.indices.size(); i += 3) {
        const auto a = water.indices[i], b = water.indices[i + 1], c = water.indices[i + 2];
        if (a >= points.size() || b >= points.size() || c >= points.size())
            return false;
        for (auto e : std::array<Edge, 3>{{{a, b}, {b, c}, {c, a}}}) {
            if (e.first > e.second)
                std::swap(e.first, e.second);
            ++edges[e];
        }
    }
    std::vector<Edge> boundary;
    for (const auto& [e, count] : edges) {
        if (count == 1)
            boundary.push_back(e);
        else if (count != 2)
            return false;
    }
    if (boundary.empty() || boundary.size() > 8192 || boundary.size() * points.size() > 16000000)
        return false;
    std::vector<float> depths(points.size());
    for (std::size_t i = 0; i < points.size(); ++i) {
        float distance = std::numeric_limits<float>::max();
        for (auto [a, b] : boundary)
            distance = std::min(distance, edgeDistance(points[i], points[a], points[b]));
        // The uncooked lake has no continuous bottom. Extend the shoal inward
        // from its actual contour with a bounded 18% grade and 0.85 m basin.
        depths[i] = std::min(0.85F, distance * 0.18F);
    }
    constexpr int grid = 64;
    const auto cell = [](float p, float low, float high) {
        return p <= low ? 0 : p >= high ? grid - 1 : std::min(grid - 1, int((p - low) / (high - low) * grid));
    };
    const auto cellX = [&](float x) { return cell(x, minX, maxX); };
    const auto cellZ = [&](float z) { return cell(z, minZ, maxZ); };
    std::vector<std::vector<std::uint32_t>> cells(grid * grid);
    for (std::uint32_t i = 0; i < points.size(); ++i)
        cells[cellZ(points[i].z) * grid + cellX(points[i].x)].push_back(i);
    std::vector<float> top(points.size(), -std::numeric_limits<float>::infinity());
    std::size_t examined = 0, triangles = 0, hits = 0;
    for (const auto& o : set.instances) {
        const auto* inst = std::get_if<WorldMeshInstance>(&o.data);
        if (!inst || !(inst->assetId == "env_aur_riva_ghiaia" || inst->assetId.starts_with("env_aur_approdo_")))
            continue;
        const auto asset = set.assets.find(inst->assetId);
        if (asset == set.assets.end() || !asset->second)
            continue;
        for (const auto& primitive : asset->second->primitives) {
            if (primitive.indices.size() % 3)
                return false;
            for (std::size_t k = 0; k < primitive.indices.size(); k += 3) {
                if (++triangles > 200000)
                    return false;
                const auto ia = primitive.indices[k], ib = primitive.indices[k + 1], ic = primitive.indices[k + 2];
                if (ia >= primitive.positions.size() || ib >= primitive.positions.size() ||
                    ic >= primitive.positions.size())
                    return false;
                const Vec3 a = worldPoint(primitive.positions[ia], o, *inst),
                           b = worldPoint(primitive.positions[ib], o, *inst),
                           c = worldPoint(primitive.positions[ic], o, *inst);
                if (!finite(a) || !finite(b) || !finite(c))
                    return false;
                const float loX = std::min({a.x, b.x, c.x}), hiX = std::max({a.x, b.x, c.x});
                const float loZ = std::min({a.z, b.z, c.z}), hiZ = std::max({a.z, b.z, c.z});
                if (hiX < minX || loX > maxX || hiZ < minZ || loZ > maxZ)
                    continue;
                const float denom = (b.z - c.z) * (a.x - c.x) + (c.x - b.x) * (a.z - c.z);
                if (!std::isfinite(denom) || std::abs(denom) < 1e-9F)
                    continue;
                for (int z = cellZ(loZ); z <= cellZ(hiZ); ++z)
                    for (int x = cellX(loX); x <= cellX(hiX); ++x)
                        for (auto index : cells[z * grid + x]) {
                            if (++examined > 8000000)
                                return false;
                            const auto p = points[index];
                            const float u = ((b.z - c.z) * (p.x - c.x) + (c.x - b.x) * (p.z - c.z)) / denom;
                            const float v = ((c.z - a.z) * (p.x - c.x) + (a.x - c.x) * (p.z - c.z)) / denom;
                            if (u < -1e-5F || v < -1e-5F || u + v > 1.00001F)
                                continue;
                            const float h = u * a.y + v * b.y + (1.F - u - v) * c.y;
                            // Geometry well above the surface is not the bed.
                            if (h <= p.y + 1.F) {
                                top[index] = std::max(top[index], h);
                                ++hits;
                            }
                        }
            }
        }
    }
    if (!hits)
        return false;
    auto result = std::make_shared<novacore::assets::GltfMeshData>(original);
    auto& uv = result->primitives.front().texcoords1;
    uv.reserve(points.size());
    for (std::size_t i = 0; i < points.size(); ++i) {
        const float d = std::isfinite(top[i]) ? std::min(depths[i], std::max(0.F, points[i].y - top[i])) : depths[i];
        uv.push_back({std::clamp(d, 0.F, 3.75F), novacore::render::RenderFrameInfo::waterDepthTag});
    }
    found->second = std::move(result);
    return true;
#endif
}
} // namespace nemisis::world::bathymetry
