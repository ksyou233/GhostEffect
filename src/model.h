#ifndef EAA3A03C_7FAA_48AC_B9A2_375289C27509
#define EAA3A03C_7FAA_48AC_B9A2_375289C27509
#include <string>
#include <vector>
#include <glm/glm.hpp>

struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

class Model {
public:
    unsigned int VAO;
    size_t vertexCount;
    unsigned int EBO;
    size_t indexCount;
    bool hasIndices = false;
    glm::vec3 center;
    bool loaded = false;
    unsigned int textureID = 0;
    bool hasTexture = false;
    Model();
    bool loadFromGLB(const std::string &path);
    void draw();
};


#endif /* EAA3A03C_7FAA_48AC_B9A2_375289C27509 */
