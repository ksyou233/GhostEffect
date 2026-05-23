#include "model.h"
#include <glad/glad.h>
#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <tiny_gltf.h>
#include <iostream>

Model::Model() : VAO(0), vertexCount(0), EBO(0), indexCount(0), hasIndices(false) {}

bool Model::loadFromGLB(const std::string &path) {
    tinygltf::Model gltfModel;
    tinygltf::TinyGLTF loader;
    std::string err;
    std::string warn;
    bool res = loader.LoadBinaryFromFile(&gltfModel, &err, &warn, path);
    if (!warn.empty()) std::cerr << "TinyGLTF 警告: " << warn << std::endl;
    if (!err.empty()) std::cerr << "TinyGLTF 错误: " << err << std::endl;
    if (!res) {
        std::cerr << "加载 glb 文件失败: " << path << std::endl;
        return false;
    }

    // Very small loader: only supports first mesh, first primitive, POSITION, NORMAL, TEXCOORD_0
    if (gltfModel.meshes.empty()) return false;
    const tinygltf::Mesh &mesh = gltfModel.meshes[0];
    if (mesh.primitives.empty()) return false;
    const tinygltf::Primitive &prim = mesh.primitives[0];

    std::vector<float> vertices; // interleaved pos(3)+normal(3)+uv(2)
    const tinygltf::Accessor &posAcc = gltfModel.accessors[prim.attributes.find("POSITION")->second];
    const tinygltf::BufferView &posView = gltfModel.bufferViews[posAcc.bufferView];
    const tinygltf::Buffer &posBuffer = gltfModel.buffers[posView.buffer];

    size_t vertCount = posAcc.count;

    // prepare buffer view pointers and strides to correctly handle interleaved data
    const tinygltf::BufferView &posViewRef = posView;
    const tinygltf::Buffer &posBufRef = posBuffer;
    const size_t posStride = posViewRef.byteStride ? posViewRef.byteStride : sizeof(float) * 3;

    bool hasNormal = (prim.attributes.find("NORMAL") != prim.attributes.end());
    tinygltf::Accessor nAcc;
    tinygltf::BufferView nView;
    const tinygltf::Buffer* nBufferPtr = nullptr;
    size_t nStride = 0;
    if (hasNormal) {
        nAcc = gltfModel.accessors[prim.attributes.find("NORMAL")->second];
        nView = gltfModel.bufferViews[nAcc.bufferView];
        nBufferPtr = &gltfModel.buffers[nView.buffer];
        nStride = nView.byteStride ? nView.byteStride : sizeof(float) * 3;
    }

    bool hasUV = (prim.attributes.find("TEXCOORD_0") != prim.attributes.end());
    tinygltf::Accessor tAcc;
    tinygltf::BufferView tView;
    const tinygltf::Buffer* tBufferPtr = nullptr;
    size_t tStride = 0;
    if (hasUV) {
        tAcc = gltfModel.accessors[prim.attributes.find("TEXCOORD_0")->second];
        tView = gltfModel.bufferViews[tAcc.bufferView];
        tBufferPtr = &gltfModel.buffers[tView.buffer];
        tStride = tView.byteStride ? tView.byteStride : sizeof(float) * 2;
    }

    vertices.reserve(vertCount * 8);
    // compute bounding box for center
    glm::vec3 minP(1e30f), maxP(-1e30f);
    for (size_t i = 0; i < vertCount; ++i) {
        const unsigned char* pBase = &posBufRef.data[posViewRef.byteOffset + posAcc.byteOffset + i * posStride];
        float px = *reinterpret_cast<const float*>(pBase + 0);
        float py = *reinterpret_cast<const float*>(pBase + sizeof(float));
        float pz = *reinterpret_cast<const float*>(pBase + 2 * sizeof(float));

        minP.x = std::min(minP.x, px);
        minP.y = std::min(minP.y, py);
        minP.z = std::min(minP.z, pz);
        maxP.x = std::max(maxP.x, px);
        maxP.y = std::max(maxP.y, py);
        maxP.z = std::max(maxP.z, pz);

        vertices.push_back(px);
        vertices.push_back(py);
        vertices.push_back(pz);

        if (hasNormal && nBufferPtr) {
            const unsigned char* nBase = &nBufferPtr->data[nView.byteOffset + nAcc.byteOffset + i * nStride];
            float nx = *reinterpret_cast<const float*>(nBase + 0);
            float ny = *reinterpret_cast<const float*>(nBase + sizeof(float));
            float nz = *reinterpret_cast<const float*>(nBase + 2 * sizeof(float));
            vertices.push_back(nx);
            vertices.push_back(ny);
            vertices.push_back(nz);
        } else {
            vertices.push_back(0.0f); vertices.push_back(1.0f); vertices.push_back(0.0f);
        }

        if (hasUV && tBufferPtr) {
            const unsigned char* tBase = &tBufferPtr->data[tView.byteOffset + tAcc.byteOffset + i * tStride];
            float u = *reinterpret_cast<const float*>(tBase + 0);
            float v = *reinterpret_cast<const float*>(tBase + sizeof(float));
            vertices.push_back(u);
            vertices.push_back(v);
        } else {
            vertices.push_back(0.0f); vertices.push_back(0.0f);
        }
    }

    center = glm::vec3((minP.x+maxP.x)*0.5f, (minP.y+maxP.y)*0.5f, (minP.z+maxP.z)*0.5f);

    // load baseColorTexture if available
    if (prim.material >= 0) {
        const tinygltf::Material &mat = gltfModel.materials[prim.material];
        if (mat.pbrMetallicRoughness.baseColorTexture.index >= 0) {
            int texIndex = mat.pbrMetallicRoughness.baseColorTexture.index;
            if (texIndex >= 0 && texIndex < (int)gltfModel.textures.size()) {
                const tinygltf::Texture &tex = gltfModel.textures[texIndex];
                int imgIndex = tex.source;
                if (imgIndex >= 0 && imgIndex < (int)gltfModel.images.size()) {
                    const tinygltf::Image &image = gltfModel.images[imgIndex];
                    if (!image.image.empty()) {
                        glGenTextures(1, &textureID);
                        glBindTexture(GL_TEXTURE_2D, textureID);
                        GLenum format = GL_RGBA;
                        GLenum internalFormat = GL_RGBA;
                        if (image.component == 3) { format = GL_RGB; internalFormat = GL_SRGB8; }
                        else if (image.component == 4) { format = GL_RGBA; internalFormat = GL_SRGB8_ALPHA8; }
                        else { format = GL_RGB; internalFormat = GL_SRGB8; }
                        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, image.width, image.height, 0, format, GL_UNSIGNED_BYTE, &image.image[0]);
                        glGenerateMipmap(GL_TEXTURE_2D);
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
                        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                        glBindTexture(GL_TEXTURE_2D, 0);
                        hasTexture = true;
                    }
                }
            }
        }
    }

    unsigned int VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    // if indices are provided, construct EBO for indexed drawing
    std::vector<unsigned int> indices;
    if (prim.indices >= 0) {
        const tinygltf::Accessor &iAcc = gltfModel.accessors[prim.indices];
        const tinygltf::BufferView &iView = gltfModel.bufferViews[iAcc.bufferView];
        const tinygltf::Buffer &iBuffer = gltfModel.buffers[iView.buffer];
        const unsigned char* idxData = reinterpret_cast<const unsigned char*>(&iBuffer.data[iView.byteOffset + iAcc.byteOffset]);
        indices.reserve(iAcc.count);
        for (size_t k = 0; k < iAcc.count; ++k) {
            unsigned int v = 0;
            if (iAcc.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT) {
                const unsigned short* src = reinterpret_cast<const unsigned short*>(idxData);
                v = (unsigned int)src[k];
            } else if (iAcc.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT) {
                const unsigned int* src = reinterpret_cast<const unsigned int*>(idxData);
                v = src[k];
            } else if (iAcc.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE) {
                const unsigned char* src = reinterpret_cast<const unsigned char*>(idxData);
                v = (unsigned int)src[k];
            }
            indices.push_back(v);
        }
    }

    // pos
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    // normal
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    // uv
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));

    // create EBO if we have indices
    if (!indices.empty()) {
        glGenBuffers(1, &EBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
        indexCount = indices.size();
        hasIndices = true;
    }

    glBindVertexArray(0);
    vertexCount = vertCount;
    loaded = true;
    return true;
}

void Model::draw() {
    if (VAO == 0 || vertexCount == 0) return;
    glBindVertexArray(VAO);
    if (hasIndices && indexCount > 0) {
        glDrawElements(GL_TRIANGLES, (GLsizei)indexCount, GL_UNSIGNED_INT, 0);
    } else {
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vertexCount);
    }
    glBindVertexArray(0);
}
