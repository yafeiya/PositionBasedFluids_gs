#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace renderer {
    namespace model {
        
        struct Vertex {
            glm::vec3 position;
            glm::vec3 normal;
            glm::vec2 texCoords;
            glm::vec4 color;  // 添加顶点颜色
        };

        class Model {
        public:
            Model();
            ~Model();

            // Load OBJ file
            bool loadFromOBJ(const std::string& filepath);
            
            // Load PLY file (supports both ASCII and binary formats)
            bool loadFromPLY(const std::string& filepath);
            
            // Auto-detect format and load
            bool load(const std::string& filepath);
            
            // Render the model
            void render();
            
            // Clear model data
            void clear();
            
            // Model transformation
            glm::mat4 modelMatrix;
            
            // Model properties
            bool isLoaded() const { return m_loaded; }
            size_t getVertexCount() const { return m_vertices.size(); }
            size_t getTriangleCount() const { return m_indices.size() / 3; }
            
            // Material properties
            glm::vec3 diffuseColor;
            glm::vec3 specularColor;
            float shininess;
            
            // Vertex color support (from PLY)
            bool hasVertexColors;
            std::vector<glm::vec4> vertexColors;
            
        private:
            std::vector<Vertex> m_vertices;
            std::vector<unsigned int> m_indices;
            
            GLuint m_VAO;
            GLuint m_VBO;
            GLuint m_EBO;
            
            bool m_loaded;
            
            void setupMesh();
            bool parseOBJ(const std::string& filepath);
            bool parsePLY(const std::string& filepath);
            bool parsePLYAscii(std::ifstream& file, int vertexCount, int faceCount, 
                              bool hasNormals, bool hasColors);
            bool parsePLYBinary(std::ifstream& file, int vertexCount, int faceCount,
                               bool hasNormals, bool hasColors);
        };
        
    } // namespace model
} // namespace renderer

