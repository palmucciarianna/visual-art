#include "Flower.h"

#include <algorithm>
#include <cmath>

namespace FlowerGen {

void buildRose(
    std::vector<VoxelSample>& out,
    const glm::vec3& center,
    float scale,
    float rotation,
    float density
) {
    const glm::vec3 pinkDark(0.43f, 0.13f, 0.29f);
    const glm::vec3 pink(0.87f, 0.29f, 0.52f);
    const glm::vec3 pinkLight(1.00f, 0.68f, 0.79f);
    const glm::vec3 white(1.00f, 0.88f, 0.90f);

    const float goldenAngle = 2.39996323f;
    const float pi = 3.14159265f;

    const int nu = std::max(10, static_cast<int>(std::round(16.0f * density)));
    const int nv = std::max(8, static_cast<int>(std::round(12.0f * density)));

    auto evalPoint = [&](float u, float v, float angle, float reach, float span, float q) -> glm::vec3 {
        const float cup = 0.24f + 0.76f * u + 0.14f * std::sin(pi * u) * std::cos(v * pi * 0.5f);
        const float r = reach * cup;
        const float theta = angle + v * span * (1.0f - u * 0.62f);
        const float tipCurl = -0.055f * q * std::pow(u, 2.5f);
        return glm::vec3(
            center.x + r * std::cos(theta),
            center.y + r * std::sin(theta),
            center.z + scale * (0.31f - 0.13f * q) + scale * 0.14f * std::sin(pi * u) - scale * 0.06f * v * v + scale * tipCurl
        );
    };

    const int layers = 5;
    for (int layer = 0; layer < layers; ++layer) {
        const int petals = 7 + layer * 2;
        const float q = static_cast<float>(layer) / static_cast<float>(layers - 1);
        const float reach = scale * (0.20f + 0.27f * q);
        const float span = 1.38f - 0.52f * q;

        for (int k = 0; k < petals; ++k) {
            const float angle = rotation + layer * goldenAngle + 2.0f * pi * static_cast<float>(k) / static_cast<float>(petals);
            for (int iu = 0; iu < nu; ++iu) {
                const float u = 0.05f + 0.95f * static_cast<float>(iu) / static_cast<float>(nu - 1);
                for (int iv = 0; iv < nv; ++iv) {
                    const float v = -1.0f + 2.0f * static_cast<float>(iv) / static_cast<float>(nv - 1);
                    const glm::vec3 p = evalPoint(u, v, angle, reach, span, q);
                    const glm::vec3 pu = evalPoint(u + 0.02f, v, angle, reach, span, q);
                    const glm::vec3 pv = evalPoint(u, v + 0.04f, angle, reach, span, q);
                    const glm::vec3 n = computeGridNormal(p, pu, pv);

                    const float tone = std::clamp(0.22f + 0.58f * u + 0.14f * std::cos(v * 2.0f) + 0.10f * q, 0.0f, 1.0f);
                    const glm::vec3 mid = glm::mix(pinkDark, pink, q * 0.35f);
                    glm::vec3 col = glm::mix(mid, pinkLight, tone);
                    if (u > 0.88f && q > 0.45f) {
                        col = glm::mix(col, white, 0.28f);
                    }
                    out.push_back({p, n, col, 1.0f});
                }
            }
        }
    }
}

}  // namespace FlowerGen
