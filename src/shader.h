#ifndef CCA49A70_2E75_4193_A7C8_C65CE88B9FD8
#define CCA49A70_2E75_4193_A7C8_C65CE88B9FD8
#include <string>
#include <glm/glm.hpp>

class Shader {
public:
    unsigned int ID;
    Shader() = default;
    Shader(const char* vertexPath, const char* fragmentPath);
    void use();
    void setBool(const std::string &name, bool value) const;
    void setInt(const std::string &name, int value) const;
    void setFloat(const std::string &name, float value) const;
    void setVec3(const std::string &name, const glm::vec3 &value) const;
    void setMat4(const std::string &name, const glm::mat4 &mat) const;
};


#endif /* CCA49A70_2E75_4193_A7C8_C65CE88B9FD8 */
