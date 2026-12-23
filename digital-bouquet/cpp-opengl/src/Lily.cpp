#include "Flower.h"

#include <algorithm>
#include <cmath>

namespace FlowerGen {

void buildLily(
    std::vector<VoxelSample>& out,
    const glm::vec3& center,
    float scale,
    float rotation,
    float density
) {
    const glm::vec3 pinkDark(0.43f, 0.13f, 0.29f);
    const glm::vec3 pinkLight(1.00f, 0.68f, 0.79f);
    const glm::vec3 white(1.00f, 0.88f, 0.90f);
    const glm::vec3 yellow(0.91f, 0.55f, 0.19f);
    const glm::vec3 greenLight(0.39f, 0.52f, 0.29f);

    const float pi = 3.14159265f;
    const int nu = std::max(14, static_cast<int>(std::round(24.0f * density)));
    const int nv = std::max(9, static_cast<int>(std::round(15.0f * density)));

    auto evalPoint = [&](float u, float v, float angle, float whorlOffset) -> glm::vec3 {
        const float reach = scale * (0.22f + 0.80f * u);
        const float spread = (0.35f * (1.0f - u) + 0.06f) * (1.0f - 0.25f * u * u);
        const float theta = angle + v * spread;
        return glm::vec3(
            center.x + reach * std::cos(theta),
            center.y + reach * std::sin(theta),
            center.z + scale * (0.26f + whorlOffset) * std::sin(pi * u) - scale * 0.16f * std::pow(u, 1.6f) + scale * 0.075f * v * v
        );
    };

    for (int k = 0; k < 6; ++k) {
        const float whorlOffset = (k % 2 == 0) ? 0.06f : -0.04f;
        const float angle = rotation + static_cast<float>(k) * (2.0f * pi / 6.0f);

        for (int iu = 0; iu < nu; ++iu) {
            const float u = 0.04f + 0.96f * static_cast<float>(iu) / static_cast<float>(nu - 1);
            for (int iv = 0; iv < nv; ++iv) {
                const float v = -1.0f + 2.0f * static_cast<float>(iv) / static_cast<float>(nv - 1);
                const glm::vec3 p = evalPoint(u, v, angle, whorlOffset);
                const glm::vec3 pu = evalPoint(u + 0.02f, v, angle, whorlOffset);
                const glm::vec3 pv = evalPoint(u, v + 0.04f, angle, whorlOffset);
                const glm::vec3 n = computeGridNormal(p, pu, pv);

                const float tone = std::clamp(0.50f + 0.38f * std::sin(pi * u) + 0.10f * std::cos(v * 4.0f), 0.0f, 1.0f);
                glm::vec3 col = (std::abs(v) > 0.80f) ? white : glm::mix(pinkDark, pinkLight, tone);
                out.push_back({p, n, col, 1.0f});
            }
        }
    }

    const int stamenSteps = std::max(6, static_cast<int>(std::round(10.0f * density)));
    for (int i = 0; i < 5; ++i) {
        const float a = rotation + static_cast<float>(i) * (2.0f * pi / 5.0f) + 0.25f;
        for (int s = 0; s < stamenSteps; ++s) {
            const float t = static_cast<float>(s) / static_cast<float>(stamenSteps - 1);
            const glm::vec3 p(
                center.x + 0.18f * scale * t * std::cos(a),
                center.y + 0.18f * scale * t * std::sin(a),
                center.z + scale * (0.04f + 0.16f * std::sin(pi * 0.55f * t))
            );
            const bool isTip = (s == stamenSteps - 1);
            out.push_back({p, glm::vec3(0.0f, 0.0f, 1.0f), isTip ? yellow : greenLight, isTip ? 1.35f : 0.85f});
        }
    }
}

}  // namespace FlowerGen
