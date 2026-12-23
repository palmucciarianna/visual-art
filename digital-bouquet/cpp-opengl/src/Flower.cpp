#include "Flower.h"

namespace FlowerGen {

glm::vec3 computeGridNormal(const glm::vec3& p, const glm::vec3& pu, const glm::vec3& pv) {
    const glm::vec3 c = glm::cross(pu - p, pv - p);
    const float len = glm::length(c);
    if (len < 1e-6f) {
        return glm::vec3(0.0f, 0.0f, 1.0f);
    }
    return c / len;
}

}  // namespace FlowerGen
