#include "Flower.h"

#include <algorithm>
#include <cmath>

namespace FlowerGen {

void buildLeaf(
    std::vector<VoxelSample>& out,
    const glm::vec3& center,
    float angle,
    float scale,
    float tilt,
    float density
) {
    const glm::vec3 green(0.18f, 0.34f, 0.20f);
    const glm::vec3 greenLight(0.39f, 0.52f, 0.29f);
    const float pi = 3.14159265f;

    const int nu = std::max(12, static_cast<int>(std::round(22.0f * density)));
    const int nv = std::max(8, static_cast<int>(std::round(13.0f * density)));

    auto evalPoint = [&](float u, float v) -> glm::vec3 {
        const float len = scale * u;
        const float wid = scale * 0.24f * std::sin(pi * std::pow(u, 0.85f));
        return glm::vec3(
            center.x + len * std::cos(angle) - wid * v * std::sin(angle),
            center.y + len * std::sin(angle) + wid * v * std::cos(angle),
            center.z + tilt * scale * std::sin(pi * u) - 0.08f * scale * u * u + 0.055f * scale * v * v
        );
    };

    for (int iu = 0; iu < nu; ++iu) {
        const float u = static_cast<float>(iu) / static_cast<float>(nu - 1);
        for (int iv = 0; iv < nv; ++iv) {
            const float v = -1.0f + 2.0f * static_cast<float>(iv) / static_cast<float>(nv - 1);
            const glm::vec3 p = evalPoint(u, v);
            const glm::vec3 pu = evalPoint(u + 0.02f, v);
            const glm::vec3 pv = evalPoint(u, v + 0.04f);
            const glm::vec3 n = computeGridNormal(p, pu, pv);

            const float midrib = std::exp(-18.0f * v * v);
            const float tone = std::clamp(0.42f + 0.40f * std::sin(pi * u) + 0.18f * midrib, 0.0f, 1.0f);
            const glm::vec3 col = glm::mix(green, greenLight, tone);
            out.push_back({p, n, col, 0.95f});
        }
    }
}

void buildStem(
    std::vector<VoxelSample>& out,
    float x,
    float y,
    float height,
    int count,
    float phase
) {
    const glm::vec3 green(0.18f, 0.34f, 0.20f);
    const glm::vec3 greenLight(0.39f, 0.52f, 0.29f);
    const int steps = std::max(20, count);

    for (int i = 0; i < steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps - 1);
        const float z = -1.30f + t * (height + 1.30f);
        const glm::vec3 p(
            x + 0.028f * std::sin(z * 2.1f + phase),
            y + 0.028f * std::cos(z * 2.0f + phase),
            z
        );
        const glm::vec3 col = glm::mix(green, greenLight, 0.25f + 0.35f * t);
        out.push_back({p, glm::vec3(0.0f, 0.0f, 1.0f), col, 0.90f});
    }
}

}  // namespace FlowerGen
