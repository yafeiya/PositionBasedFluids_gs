#include "model.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <map>
#include <algorithm>

namespace renderer {
    namespace model {
        
        Model::Model() 
            : m_VAO(0), m_VBO(0), m_EBO(0), m_loaded(false),
              modelMatrix(glm::mat4(1.0f)),
              diffuseColor(glm::vec3(0.8f, 0.8f, 0.8f)),
              specularColor(glm::vec3(1.0f, 1.0f, 1.0f)),
              shininess(32.0f),
              hasVertexColors(false) {
        }
        
        Model::~Model() {
            clear();
        }
        
        void Model::clear() {
            if (m_VAO != 0) {
                glDeleteVertexArrays(1, &m_VAO);
                m_VAO = 0;
            }
            if (m_VBO != 0) {
                glDeleteBuffers(1, &m_VBO);
                m_VBO = 0;
            }
            if (m_EBO != 0) {
                glDeleteBuffers(1, &m_EBO);
                m_EBO = 0;
            }
            
            m_vertices.clear();
            m_indices.clear();
            vertexColors.clear();
            m_loaded = false;
            hasVertexColors = false;
        }
        
        bool Model::loadFromOBJ(const std::string& filepath) {
            clear();
            
            if (!parseOBJ(filepath)) {
                std::cerr << "Failed to parse OBJ file: " << filepath << std::endl;
                return false;
            }
            
            setupMesh();
            m_loaded = true;
            
            std::cout << "Successfully loaded OBJ model: " << filepath << std::endl;
            std::cout << "  Vertices: " << m_vertices.size() << std::endl;
            std::cout << "  Triangles: " << m_indices.size() / 3 << std::endl;
            
            return true;
        }
        
        bool Model::parseOBJ(const std::string& filepath) {
            std::ifstream file(filepath);
            if (!file.is_open()) {
                std::cerr << "Cannot open OBJ file: " << filepath << std::endl;
                return false;
            }
            
            std::vector<glm::vec3> positions;
            std::vector<glm::vec3> normals;
            std::vector<glm::vec2> texCoords;
            
            // Map to handle vertex deduplication
            std::map<std::string, unsigned int> vertexMap;
            
            std::string line;
            while (std::getline(file, line)) {
                std::istringstream iss(line);
                std::string prefix;
                iss >> prefix;
                
                if (prefix == "v") {
                    // Vertex position
                    glm::vec3 position;
                    iss >> position.x >> position.y >> position.z;
                    positions.push_back(position);
                }
                else if (prefix == "vn") {
                    // Vertex normal
                    glm::vec3 normal;
                    iss >> normal.x >> normal.y >> normal.z;
                    normals.push_back(normal);
                }
                else if (prefix == "vt") {
                    // Texture coordinate
                    glm::vec2 texCoord;
                    iss >> texCoord.x >> texCoord.y;
                    texCoords.push_back(texCoord);
                }
                else if (prefix == "f") {
                    // Face (triangle or quad)
                    std::vector<std::string> faceVertices;
                    std::string vertexStr;
                    
                    while (iss >> vertexStr) {
                        faceVertices.push_back(vertexStr);
                    }
                    
                    // Triangulate if needed (assuming convex faces)
                    for (size_t i = 1; i + 1 < faceVertices.size(); i++) {
                        std::string vertices[3] = {
                            faceVertices[0],
                            faceVertices[i],
                            faceVertices[i + 1]
                        };
                        
                        for (int j = 0; j < 3; j++) {
                            // Check if we've already processed this vertex
                            auto it = vertexMap.find(vertices[j]);
                            if (it != vertexMap.end()) {
                                m_indices.push_back(it->second);
                            }
                            else {
                                // Parse vertex string: v/vt/vn or v//vn or v/vt or v
                                std::istringstream viss(vertices[j]);
                                std::string indexStr;
                                int posIdx = -1, texIdx = -1, normIdx = -1;
                                
                                // Position index
                                if (std::getline(viss, indexStr, '/')) {
                                    posIdx = std::stoi(indexStr) - 1;
                                }
                                
                                // Texture coordinate index
                                if (std::getline(viss, indexStr, '/')) {
                                    if (!indexStr.empty()) {
                                        texIdx = std::stoi(indexStr) - 1;
                                    }
                                }
                                
                                // Normal index
                                if (std::getline(viss, indexStr, '/')) {
                                    if (!indexStr.empty()) {
                                        normIdx = std::stoi(indexStr) - 1;
                                    }
                                }
                                
                                // Create vertex
                                Vertex vertex;
                                
                                if (posIdx >= 0 && posIdx < positions.size()) {
                                    vertex.position = positions[posIdx];
                                }
                                else {
                                    vertex.position = glm::vec3(0.0f);
                                }
                                
                                if (normIdx >= 0 && normIdx < normals.size()) {
                                    vertex.normal = normals[normIdx];
                                }
                                else {
                                    vertex.normal = glm::vec3(0.0f, 1.0f, 0.0f);
                                }
                                
                                if (texIdx >= 0 && texIdx < texCoords.size()) {
                                    vertex.texCoords = texCoords[texIdx];
                                }
                                else {
                                    vertex.texCoords = glm::vec2(0.0f);
                                }
                                
                                // OBJ文件没有颜色，设置默认白色
                                vertex.color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
                                
                                unsigned int vertexIndex = m_vertices.size();
                                m_vertices.push_back(vertex);
                                m_indices.push_back(vertexIndex);
                                vertexMap[vertices[j]] = vertexIndex;
                            }
                        }
                    }
                }
            }
            
            file.close();
            
            // If no normals were provided, calculate them
            if (normals.empty() && !m_vertices.empty()) {
                std::cout << "No normals found in OBJ, calculating face normals..." << std::endl;
                
                // Reset normals
                for (auto& vertex : m_vertices) {
                    vertex.normal = glm::vec3(0.0f);
                }
                
                // Calculate face normals and accumulate
                for (size_t i = 0; i < m_indices.size(); i += 3) {
                    glm::vec3 v0 = m_vertices[m_indices[i]].position;
                    glm::vec3 v1 = m_vertices[m_indices[i + 1]].position;
                    glm::vec3 v2 = m_vertices[m_indices[i + 2]].position;
                    
                    glm::vec3 normal = glm::normalize(glm::cross(v1 - v0, v2 - v0));
                    
                    m_vertices[m_indices[i]].normal += normal;
                    m_vertices[m_indices[i + 1]].normal += normal;
                    m_vertices[m_indices[i + 2]].normal += normal;
                }
                
                // Normalize
                for (auto& vertex : m_vertices) {
                    if (glm::length(vertex.normal) > 0.001f) {
                        vertex.normal = glm::normalize(vertex.normal);
                    }
                }
            }
            
            return !m_vertices.empty();
        }
        
        void Model::setupMesh() {
            glGenVertexArrays(1, &m_VAO);
            glGenBuffers(1, &m_VBO);
            glGenBuffers(1, &m_EBO);
            
            glBindVertexArray(m_VAO);
            
            glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
            glBufferData(GL_ARRAY_BUFFER, m_vertices.size() * sizeof(Vertex), 
                         &m_vertices[0], GL_STATIC_DRAW);
            
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBO);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, m_indices.size() * sizeof(unsigned int),
                         &m_indices[0], GL_STATIC_DRAW);
            
            // Position attribute
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
            glEnableVertexAttribArray(0);
            
            // Normal attribute
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 
                                  (void*)offsetof(Vertex, normal));
            glEnableVertexAttribArray(1);
            
            // Texture coordinate attribute
            glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), 
                                  (void*)offsetof(Vertex, texCoords));
            glEnableVertexAttribArray(2);
            
            // Color attribute
            glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), 
                                  (void*)offsetof(Vertex, color));
            glEnableVertexAttribArray(3);
            
            glBindVertexArray(0);
        }
        
        void Model::render() {
            if (!m_loaded || m_VAO == 0) {
                return;
            }
            
            glBindVertexArray(m_VAO);
            glDrawElements(GL_TRIANGLES, m_indices.size(), GL_UNSIGNED_INT, 0);
            glBindVertexArray(0);
        }
        
        bool Model::load(const std::string& filepath) {
            // Auto-detect file format by extension
            std::string ext = filepath.substr(filepath.find_last_of(".") + 1);
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            
            if (ext == "obj") {
                return loadFromOBJ(filepath);
            }
            else if (ext == "ply") {
                return loadFromPLY(filepath);
            }
            else {
                std::cerr << "Unsupported file format: " << ext << std::endl;
                return false;
            }
        }
        
        bool Model::loadFromPLY(const std::string& filepath) {
            clear();
            
            if (!parsePLY(filepath)) {
                std::cerr << "Failed to parse PLY file: " << filepath << std::endl;
                return false;
            }
            
            setupMesh();
            m_loaded = true;
            
            std::cout << "Successfully loaded PLY model: " << filepath << std::endl;
            std::cout << "  Vertices: " << m_vertices.size() << std::endl;
            std::cout << "  Triangles: " << m_indices.size() / 3 << std::endl;
            if (hasVertexColors) {
                std::cout << "  Vertex colors: Yes" << std::endl;
                // 打印前10个顶点的颜色用于调试
                std::cout << "  Sample colors (first 10 vertices):" << std::endl;
                for (size_t i = 0; i < std::min(size_t(10), m_vertices.size()); i++) {
                    std::cout << "    Vertex " << i << ": R=" 
                              << m_vertices[i].color.r << " G=" 
                              << m_vertices[i].color.g << " B=" 
                              << m_vertices[i].color.b << " A=" 
                              << m_vertices[i].color.a << std::endl;
                }
            }
            
            return true;
        }
        
        bool Model::parsePLY(const std::string& filepath) {
            std::ifstream file(filepath, std::ios::binary);
            if (!file.is_open()) {
                std::cerr << "Cannot open PLY file: " << filepath << std::endl;
                return false;
            }
            
            // Parse header
            std::string line;
            bool isBinary = false;
            int vertexCount = 0;
            int faceCount = 0;
            bool hasNormals = false;
            bool hasColors = false;
            
            // Read magic number
            std::getline(file, line);
            if (line != "ply" && line != "ply\r") {
                std::cerr << "Not a valid PLY file (missing 'ply' header)" << std::endl;
                return false;
            }
            
            // Parse header
            while (std::getline(file, line)) {
                // Remove carriage return if present
                if (!line.empty() && line.back() == '\r') {
                    line.pop_back();
                }
                
                std::istringstream iss(line);
                std::string keyword;
                iss >> keyword;
                
                if (keyword == "format") {
                    std::string format;
                    iss >> format;
                    isBinary = (format == "binary_little_endian" || format == "binary_big_endian");
                    if (format == "binary_big_endian") {
                        std::cerr << "Warning: Big-endian binary PLY not fully supported" << std::endl;
                    }
                }
                else if (keyword == "element") {
                    std::string elementType;
                    int count;
                    iss >> elementType >> count;
                    if (elementType == "vertex") {
                        vertexCount = count;
                    }
                    else if (elementType == "face") {
                        faceCount = count;
                    }
                }
                else if (keyword == "property") {
                    std::string type, name;
                    iss >> type;
                    if (type == "list") {
                        // Face property
                        continue;
                    }
                    iss >> name;
                    if (name == "nx" || name == "ny" || name == "nz") {
                        hasNormals = true;
                    }
                    if (name == "red" || name == "green" || name == "blue") {
                        hasColors = true;
                    }
                }
                else if (keyword == "end_header") {
                    break;
                }
            }
            
            std::cout << "PLY Header Info:" << std::endl;
            std::cout << "  Format: " << (isBinary ? "Binary" : "ASCII") << std::endl;
            std::cout << "  Vertices: " << vertexCount << std::endl;
            std::cout << "  Faces: " << faceCount << std::endl;
            std::cout << "  Normals: " << (hasNormals ? "Yes" : "No") << std::endl;
            std::cout << "  Colors: " << (hasColors ? "Yes" : "No") << std::endl;
            
            // Parse data
            bool success;
            if (isBinary) {
                success = parsePLYBinary(file, vertexCount, faceCount, hasNormals, hasColors);
            }
            else {
                success = parsePLYAscii(file, vertexCount, faceCount, hasNormals, hasColors);
            }
            
            file.close();
            
            // If no normals, calculate them
            if (!hasNormals && !m_vertices.empty()) {
                std::cout << "Calculating normals..." << std::endl;
                
                for (auto& vertex : m_vertices) {
                    vertex.normal = glm::vec3(0.0f);
                }
                
                for (size_t i = 0; i < m_indices.size(); i += 3) {
                    glm::vec3 v0 = m_vertices[m_indices[i]].position;
                    glm::vec3 v1 = m_vertices[m_indices[i + 1]].position;
                    glm::vec3 v2 = m_vertices[m_indices[i + 2]].position;
                    
                    glm::vec3 normal = glm::normalize(glm::cross(v1 - v0, v2 - v0));
                    
                    m_vertices[m_indices[i]].normal += normal;
                    m_vertices[m_indices[i + 1]].normal += normal;
                    m_vertices[m_indices[i + 2]].normal += normal;
                }
                
                for (auto& vertex : m_vertices) {
                    if (glm::length(vertex.normal) > 0.001f) {
                        vertex.normal = glm::normalize(vertex.normal);
                    }
                }
            }
            
            return success;
        }
        
        bool Model::parsePLYAscii(std::ifstream& file, int vertexCount, int faceCount,
                                 bool hasNormals, bool hasColors) {
            m_vertices.reserve(vertexCount);
            if (hasColors) {
                vertexColors.reserve(vertexCount);
                hasVertexColors = true;
            }
            
            // Read vertices
            for (int i = 0; i < vertexCount; i++) {
                Vertex vertex;
                file >> vertex.position.x >> vertex.position.y >> vertex.position.z;
                
                if (hasNormals) {
                    file >> vertex.normal.x >> vertex.normal.y >> vertex.normal.z;
                }
                else {
                    vertex.normal = glm::vec3(0.0f, 1.0f, 0.0f);
                }
                
                if (hasColors) {
                    int r, g, b, a = 255;
                    file >> r >> g >> b;
                    if (file.peek() != '\n') {
                        file >> a;
                    }
                    vertex.color = glm::vec4(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
                    vertexColors.push_back(vertex.color);
                }
                else {
                    vertex.color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f); // 默认白色
                }
                
                vertex.texCoords = glm::vec2(0.0f);
                m_vertices.push_back(vertex);
            }
            
            // Read faces
            for (int i = 0; i < faceCount; i++) {
                int vertexCountPerFace;
                file >> vertexCountPerFace;
                
                std::vector<unsigned int> faceIndices(vertexCountPerFace);
                for (int j = 0; j < vertexCountPerFace; j++) {
                    file >> faceIndices[j];
                }
                
                // Triangulate (fan triangulation)
                for (int j = 1; j + 1 < vertexCountPerFace; j++) {
                    m_indices.push_back(faceIndices[0]);
                    m_indices.push_back(faceIndices[j]);
                    m_indices.push_back(faceIndices[j + 1]);
                }
            }
            
            return true;
        }
        
        bool Model::parsePLYBinary(std::ifstream& file, int vertexCount, int faceCount,
                                  bool hasNormals, bool hasColors) {
            m_vertices.reserve(vertexCount);
            if (hasColors) {
                vertexColors.reserve(vertexCount);
                hasVertexColors = true;
            }
            
            // Read vertices
            for (int i = 0; i < vertexCount; i++) {
                Vertex vertex;
                
                // Read position (3 floats)
                file.read(reinterpret_cast<char*>(&vertex.position.x), sizeof(float));
                file.read(reinterpret_cast<char*>(&vertex.position.y), sizeof(float));
                file.read(reinterpret_cast<char*>(&vertex.position.z), sizeof(float));
                
                if (hasColors) {
                    // Read colors (4 unsigned chars: r, g, b, a)
                    unsigned char r, g, b, a;
                    file.read(reinterpret_cast<char*>(&r), sizeof(unsigned char));
                    file.read(reinterpret_cast<char*>(&g), sizeof(unsigned char));
                    file.read(reinterpret_cast<char*>(&b), sizeof(unsigned char));
                    file.read(reinterpret_cast<char*>(&a), sizeof(unsigned char));
                    
                    vertex.color = glm::vec4(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
                    vertexColors.push_back(vertex.color);
                }
                else {
                    vertex.color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f); // 默认白色
                }
                
                if (hasNormals) {
                    file.read(reinterpret_cast<char*>(&vertex.normal.x), sizeof(float));
                    file.read(reinterpret_cast<char*>(&vertex.normal.y), sizeof(float));
                    file.read(reinterpret_cast<char*>(&vertex.normal.z), sizeof(float));
                }
                else {
                    vertex.normal = glm::vec3(0.0f, 1.0f, 0.0f);
                }
                
                vertex.texCoords = glm::vec2(0.0f);
                m_vertices.push_back(vertex);
            }
            
            // Read faces
            for (int i = 0; i < faceCount; i++) {
                unsigned char vertexCountPerFace;
                file.read(reinterpret_cast<char*>(&vertexCountPerFace), sizeof(unsigned char));
                
                std::vector<int> faceIndices(vertexCountPerFace);
                file.read(reinterpret_cast<char*>(faceIndices.data()), 
                         vertexCountPerFace * sizeof(int));
                
                // Triangulate (fan triangulation)
                for (int j = 1; j + 1 < vertexCountPerFace; j++) {
                    m_indices.push_back(faceIndices[0]);
                    m_indices.push_back(faceIndices[j]);
                    m_indices.push_back(faceIndices[j + 1]);
                }
            }
            
            return true;
        }
        
    } // namespace model
} // namespace renderer

