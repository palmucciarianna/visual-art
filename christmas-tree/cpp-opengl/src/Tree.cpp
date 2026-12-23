#include "Tree.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace TreeGen {

constexpr float kPi = 3.14159265f;

float treeRadiusAt(float z, float height, float baseRadius) {
    const float q = std::clamp(z / std::max(height, 1e-4f), 0.0f, 1.0f);
    return baseRadius * std::pow(1.0f - q, 0.82f);
}

glm::vec3 garlandPoint(float p, const TreeSettings& cfg) {
    const float z = 0.20f + (cfg.height - 0.22f) * p;
    const float r = treeRadiusAt(z, cfg.height, cfg.baseRadius) + 0.11f;
    const float angle = 2.0f * kPi * cfg.garlandTurns * p;
    return glm::vec3(r * std::cos(angle), r * std::sin(angle), z);
}

void buildSnowGround(std::vector<TreeVertex>& verts, std::vector<unsigned int>& indices) {
    verts.clear();
    indices.clear();
    const int segs = 48;
    const float radius = 4.2f;
    const glm::vec3 centerCol(0.86f, 0.91f, 0.92f);
    const glm::vec3 edgeCol(0.67f, 0.76f, 0.79f);

    verts.push_back({{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, centerCol, 0.0f});
    for (int i = 0; i <= segs; ++i) {
        const float a = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(segs);
        verts.push_back({{radius * std::cos(a), radius * std::sin(a), 0.0f}, {0.0f, 0.0f, 1.0f}, edgeCol, 0.0f});
    }
    for (int i = 1; i <= segs; ++i) {
        indices.push_back(0);
        indices.push_back(static_cast<unsigned int>(i));
        indices.push_back(static_cast<unsigned int>(i + 1));
    }
}

void buildTrunk(const TreeSettings& cfg, std::vector<TreeVertex>& verts, std::vector<unsigned int>& indices) {
    verts.clear();
    indices.clear();
    const int rings = 24;
    const int segs = 14;
    const glm::vec3 dark(0.24f, 0.15f, 0.10f);
    const glm::vec3 light(0.40f, 0.25f, 0.16f);

    for (int ir = 0; ir < rings; ++ir) {
        const float q = static_cast<float>(ir) / static_cast<float>(rings - 1);
        const float z = q * cfg.height * 0.88f;
        const float r = 0.13f * (1.0f - 0.78f * q);
        const glm::vec3 col = glm::mix(dark, light, 0.4f * q);
        for (int is = 0; is <= segs; ++is) {
            const float a = 2.0f * kPi * static_cast<float>(is) / static_cast<float>(segs);
            const float ca = std::cos(a);
            const float sa = std::sin(a);
            verts.push_back({{r * ca, r * sa, z}, {ca, sa, 0.08f}, col, q * 0.45f});
        }
    }

    const int stride = segs + 1;
    for (int i = 0; i < rings - 1; ++i) {
        for (int j = 0; j < segs; ++j) {
            const unsigned int a = static_cast<unsigned int>(i * stride + j);
            const unsigned int b = a + static_cast<unsigned int>(stride);
            indices.push_back(a); indices.push_back(a + 1); indices.push_back(b);
            indices.push_back(b); indices.push_back(a + 1); indices.push_back(b + 1);
        }
    }
}

void buildStar(const TreeSettings& cfg, std::vector<TreeVertex>& verts, std::vector<unsigned int>& indices) {
    verts.clear();
    indices.clear();
    const float cz = cfg.height + 0.28f;
    const float outerR = 0.30f;
    const float innerR = 0.125f;
    const float depth = 0.08f;
    const glm::vec3 gold(1.00f, 0.68f, 0.16f);

    verts.push_back({{0.0f, -depth, cz}, {0.0f, -1.0f, 0.0f}, gold, 0.82f});
    verts.push_back({{0.0f,  depth, cz}, {0.0f,  1.0f, 0.0f}, gold, 0.82f});
    for (int i = 0; i < 10; ++i) {
        const float angle = kPi * 0.5f + static_cast<float>(i) * kPi / 5.0f;
        const float r = (i % 2 == 0) ? outerR : innerR;
        verts.push_back({
            {r * std::cos(angle), 0.0f, cz + r * std::sin(angle)},
            {std::cos(angle), 0.0f, std::sin(angle)},
            gold,
            0.82f
        });
    }
    for (int i = 0; i < 10; ++i) {
        const unsigned int cur = static_cast<unsigned int>(2 + i);
        const unsigned int nxt = static_cast<unsigned int>(2 + (i + 1) % 10);
        indices.push_back(0); indices.push_back(cur); indices.push_back(nxt);
        indices.push_back(1); indices.push_back(nxt); indices.push_back(cur);
    }
}

std::vector<FoliageInstance> buildFoliage(const TreeSettings& cfg, unsigned int seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> u01(0.0f, 1.0f);
    std::uniform_real_distribution<float> uAngle(0.0f, 2.0f * kPi);
    std::normal_distribution<float> nCol(0.0f, 0.015f);

    const glm::vec3 pineDark(0.02f, 0.11f, 0.08f);
    const glm::vec3 pineMid(0.04f, 0.24f, 0.14f);
    const glm::vec3 pineLight(0.11f, 0.36f, 0.20f);

    const int levels = std::max(8, static_cast<int>(std::round(cfg.branchLevels * cfg.detail)));
    const int branches = std::max(6, static_cast<int>(std::round(cfg.branchesPerLevel * cfg.detail)));
    const int needles = std::max(4, static_cast<int>(std::round(cfg.needlesPerTwig * cfg.detail)));
    const float goldenAngle = 2.39996323f;

    std::vector<FoliageInstance> out;
    out.reserve(static_cast<std::size_t>(levels * branches * 11 * needles));

    for (int level = 0; level < levels; ++level) {
        const float z0 = 0.36f + (cfg.height - 0.56f) * static_cast<float>(level) / static_cast<float>(std::max(1, levels - 1));
        const float baseR = treeRadiusAt(z0, cfg.height, cfg.baseRadius);
        const float phase = static_cast<float>(level) * goldenAngle;

        for (int b = 0; b < branches; ++b) {
            const float angle = phase + 2.0f * kPi * static_cast<float>(b) / static_cast<float>(branches) + (u01(rng) - 0.5f) * 0.16f;
            const glm::vec3 dirXY(std::cos(angle), std::sin(angle), 0.0f);
            const float len = baseR * (0.72f + 0.32f * u01(rng));
            const float zSlope = -0.14f * len;

            for (int s = 0; s < 11; ++s) {
                const float u = static_cast<float>(s + 1) / 11.0f;
                const glm::vec3 twigCenter = dirXY * (len * u) + glm::vec3(0.0f, 0.0f, z0 + zSlope * u);
                for (int n = 0; n < needles; ++n) {
                    const float side = uAngle(rng);
                    const float spread = 0.04f + 0.11f * (1.0f - u);
                    const glm::vec3 pos = twigCenter + glm::vec3(std::cos(side) * spread, std::sin(side) * spread, -0.04f + 0.12f * u01(rng));
                    glm::vec3 ndir = dirXY + glm::vec3(std::cos(side) * 0.45f, std::sin(side) * 0.45f, 0.10f + 0.45f * u01(rng));
                    ndir = glm::normalize(ndir);

                    const float nlen = (0.12f + 0.12f * u01(rng)) * (0.7f + 0.4f * (1.0f - z0 / cfg.height));
                    const float nwid = 0.06f + 0.05f * u01(rng);

                    const float shade = u01(rng);
                    glm::vec3 col = (shade < 0.24f) ? pineDark : ((shade < 0.76f) ? pineMid : pineLight);
                    col = glm::clamp(col + glm::vec3(nCol(rng), nCol(rng), nCol(rng)), 0.0f, 1.0f);
                    const float birth = std::clamp(0.08f + 0.52f * (pos.z / cfg.height) + 0.06f * u, 0.0f, 0.75f);
                    out.push_back({pos, ndir, {nwid, nlen, nwid}, col, birth});
                }
            }
        }
    }
    return out;
}

std::vector<SphereInstance> buildOrnaments(const TreeSettings& cfg, unsigned int seed) {
    std::mt19937 rng(seed + 101);
    std::uniform_real_distribution<float> zDist(0.65f, cfg.height * 0.93f);
    std::uniform_real_distribution<float> aDist(0.0f, 2.0f * kPi);
    std::uniform_real_distribution<float> rDist(0.075f, 0.115f);

    const glm::vec3 palette[4] = {
        {0.80f, 0.05f, 0.08f},
        {1.00f, 0.68f, 0.16f},
        {0.80f, 0.88f, 0.92f},
        {0.96f, 0.98f, 1.00f},
    };
    std::vector<SphereInstance> out;
    out.reserve(static_cast<std::size_t>(cfg.ornamentCount));
    for (int i = 0; i < cfg.ornamentCount; ++i) {
        const float z = zDist(rng);
        const float a = aDist(rng);
        const float r = treeRadiusAt(z, cfg.height, cfg.baseRadius) + 0.06f;
        out.push_back({{r * std::cos(a), r * std::sin(a), z}, rDist(rng), palette[i % 4], 0.40f + 0.36f * (z / cfg.height)});
    }
    return out;
}

std::vector<SphereInstance> buildGarland(const TreeSettings& cfg) {
    const glm::vec3 gold(1.00f, 0.68f, 0.16f);
    std::vector<SphereInstance> out;
    out.reserve(static_cast<std::size_t>(cfg.garlandSamples));
    for (int i = 0; i < cfg.garlandSamples; ++i) {
        const float p = static_cast<float>(i) / static_cast<float>(cfg.garlandSamples - 1);
        out.push_back({garlandPoint(p, cfg), 0.032f, gold, 0.34f + 0.42f * p});
    }
    return out;
}

std::vector<SphereInstance> buildFairyLights(const TreeSettings& cfg) {
    const glm::vec3 warm(1.00f, 0.85f, 0.45f);
    std::vector<SphereInstance> out;
    out.reserve(static_cast<std::size_t>(cfg.fairyLightCount));
    for (int i = 0; i < cfg.fairyLightCount; ++i) {
        const float p = 0.02f + 0.97f * static_cast<float>(i) / static_cast<float>(cfg.fairyLightCount - 1);
        glm::vec3 pt = garlandPoint(p, cfg);
        pt.x *= 1.02f;
        pt.y *= 1.02f;
        out.push_back({pt, 0.048f, warm, 0.48f + 0.38f * p});
    }
    return out;
}

std::vector<SphereInstance> buildSkyStars(const TreeSettings& cfg, unsigned int seed) {
    std::mt19937 rng(seed + 202);
    std::uniform_real_distribution<float> xy(-7.0f, 7.0f);
    std::uniform_real_distribution<float> z(0.8f, cfg.height + 4.5f);
    std::uniform_real_distribution<float> sz(0.018f, 0.042f);
    const glm::vec3 col(0.85f, 0.94f, 0.95f);

    std::vector<SphereInstance> out;
    out.reserve(static_cast<std::size_t>(cfg.starCount));
    for (int i = 0; i < cfg.starCount; ++i) {
        out.push_back({{xy(rng), xy(rng), z(rng)}, sz(rng), col, 0.0f});
    }
    return out;
}

std::vector<SphereInstance> buildSnowParticles(const TreeSettings& cfg, unsigned int seed) {
    std::mt19937 rng(seed + 303);
    std::uniform_real_distribution<float> xy(-3.6f, 3.6f);
    std::uniform_real_distribution<float> z(0.1f, cfg.height + 2.0f);
    std::uniform_real_distribution<float> sz(0.018f, 0.036f);
    const glm::vec3 col(0.95f, 0.98f, 1.00f);

    std::vector<SphereInstance> out;
    out.reserve(static_cast<std::size_t>(cfg.snowCount));
    for (int i = 0; i < cfg.snowCount; ++i) {
        out.push_back({{xy(rng), xy(rng), z(rng)}, sz(rng), col, 0.0f});
    }
    return out;
}

}  // namespace TreeGen
