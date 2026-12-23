#include "Bouquet.h"

#include <algorithm>
#include <cmath>
#include <string>

void Bouquet::buildPaper(std::vector<VoxelSample>& out, float scale, float density) {
    const glm::vec3 paper(0.72f, 0.39f, 0.52f);
    const glm::vec3 paperLight(0.88f, 0.59f, 0.69f);
    const float pi = 3.14159265f;

    const int na = std::max(60, static_cast<int>(std::round(100.0f * density)));
    const int nh = std::max(35, static_cast<int>(std::round(60.0f * density)));

    auto evalPoint = [&](float a, float t) -> glm::vec3 {
        const float pleat = 0.045f * std::sin(a * 12.0f) * (1.0f - 0.65f * t);
        const float radius = scale * (0.96f - 0.68f * t + pleat);
        return glm::vec3(radius * std::cos(a), radius * std::sin(a), scale * (0.16f - 1.66f * t));
    };

    for (int ih = 0; ih < nh; ++ih) {
        const float t = static_cast<float>(ih) / static_cast<float>(nh - 1);
        for (int ia = 0; ia < na; ++ia) {
            const float a = (2.0f * pi) * static_cast<float>(ia) / static_cast<float>(na - 1);
            const glm::vec3 p = evalPoint(a, t);
            const glm::vec3 pa = evalPoint(a + 0.03f, t);
            const glm::vec3 pt = evalPoint(a, t + 0.02f);
            const glm::vec3 n = FlowerGen::computeGridNormal(p, pa, pt);

            const float stripe = std::sin(a * 12.0f) * 0.08f;
            const float tone = std::clamp(0.50f + stripe + 0.14f * t, 0.0f, 1.0f);
            out.push_back({p, n, glm::mix(paper, paperLight, tone), 1.0f});
        }
    }
}

void Bouquet::buildBow(std::vector<VoxelSample>& out, float scale, float density) {
    const glm::vec3 white(1.00f, 0.88f, 0.90f);
    const glm::vec3 pinkLight(1.00f, 0.68f, 0.79f);
    const float pi = 3.14159265f;

    const int nLoop = std::max(100, static_cast<int>(std::round(180.0f * density)));
    for (float sign : {-1.0f, 1.0f}) {
        for (float w : {-0.025f, 0.0f, 0.025f}) {
            for (int i = 0; i < nLoop; ++i) {
                const float t = (2.0f * pi) * static_cast<float>(i) / static_cast<float>(nLoop - 1);
                const glm::vec3 p(
                    scale * (sign * 0.28f + 0.27f * std::cos(t)),
                    scale * (0.31f + 0.11f * std::sin(t) + w),
                    scale * (-1.05f + 0.10f * std::sin(2.0f * t) + w * 0.5f)
                );
                out.push_back({p, glm::vec3(0.0f, 1.0f, 0.0f), white, 1.05f});
            }
        }
    }

    const int nTail = std::max(30, static_cast<int>(std::round(50.0f * density)));
    for (float sign : {-1.0f, 1.0f}) {
        for (int i = 0; i < nTail; ++i) {
            const float s = static_cast<float>(i) / static_cast<float>(nTail - 1);
            const glm::vec3 p(
                scale * (sign * (0.08f + 0.22f * s) + 0.02f * std::sin(s * 6.0f)),
                scale * (0.33f + 0.04f * s),
                scale * (-1.08f - 0.38f * s)
            );
            out.push_back({p, glm::vec3(0.0f, 1.0f, 0.0f), white, 1.0f});
        }
    }

    const int nKnot = std::max(30, static_cast<int>(std::round(50.0f * density)));
    for (int i = 0; i < nKnot; ++i) {
        const float tk = (2.0f * pi) * static_cast<float>(i) / static_cast<float>(nKnot - 1);
        const glm::vec3 p(
            scale * 0.10f * std::cos(tk),
            scale * (0.31f + 0.08f * std::sin(tk)),
            scale * (-1.05f + 0.03f * std::cos(2.0f * tk))
        );
        out.push_back({p, glm::vec3(0.0f, 1.0f, 0.0f), pinkLight, 1.15f});
    }
}

std::vector<VoxelSample> Bouquet::generate(const BouquetSettings& settings) const {
    std::vector<VoxelSample> samples;
    samples.reserve(40000);

    const int total = settings.numRoses + settings.numLilies;
    std::vector<std::string> kinds;
    kinds.reserve(static_cast<std::size_t>(total));
    int rRem = settings.numRoses;
    int lRem = settings.numLilies;
    while (rRem > 0 || lRem > 0) {
        if (rRem >= lRem && rRem > 0) {
            kinds.emplace_back("rose");
            --rRem;
        } else if (lRem > 0) {
            kinds.emplace_back("lily");
            --lRem;
        }
    }

    const float goldenAngle = 2.39996323f;
    for (int i = 0; i < total; ++i) {
        float r = 0.0f;
        float theta = 0.0f;
        float z = 1.35f;
        if (i > 0) {
            const float frac = static_cast<float>(i) / static_cast<float>(std::max(total - 1, 1));
            r = 0.38f + 0.52f * std::sqrt(frac);
            theta = static_cast<float>(i) * goldenAngle;
            z = 1.24f - 0.36f * frac;
        }
        const float x = settings.scale * r * std::cos(theta);
        const float y = settings.scale * r * std::sin(theta);
        const float fz = settings.scale * z;
        const float fScale = settings.flowerScale * settings.scale * (1.0f - 0.03f * static_cast<float>(i % 3));

        if (kinds[static_cast<std::size_t>(i)] == "lily") {
            FlowerGen::buildLily(samples, glm::vec3(x, y, fz), fScale, static_cast<float>(i) * 0.72f, settings.density);
        } else {
            FlowerGen::buildRose(samples, glm::vec3(x, y, fz), fScale, static_cast<float>(i) * 0.72f, settings.density);
        }
        FlowerGen::buildStem(samples, x, y, fz, static_cast<int>(std::round(90.0f * settings.density)), static_cast<float>(i) * 0.6f);
    }

    const float pi = 3.14159265f;
    const int nLeaves = std::max(4, settings.numLeaves);
    for (int i = 0; i < nLeaves; ++i) {
        const float angle = static_cast<float>(i) * (2.0f * pi / static_cast<float>(nLeaves));
        const glm::vec3 center(
            settings.scale * 0.27f * std::cos(angle),
            settings.scale * 0.27f * std::sin(angle),
            settings.scale * (-0.34f + 0.04f * std::sin(static_cast<float>(i) * 1.7f))
        );
        FlowerGen::buildLeaf(samples, center, angle, 0.78f * settings.scale, 0.14f, settings.density);
    }

    buildPaper(samples, settings.scale, settings.density);
    buildBow(samples, settings.scale, settings.density);

    return samples;
}
