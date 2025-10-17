#pragma once

#include "glad/glad.h"

#include <memory>
#include <vector>

#include "camera.hpp"
#include "info.hpp"
#include "model.hpp"

namespace renderer {
    namespace scene {

        // Model management
        extern bool enableModel;
        extern int currentModelIndex;
        extern std::vector<std::string> modelNames;
        extern bool debugShowVertexColor;  // 调试：直接显示顶点颜色

        class Scene {
            public:
                Scene(Camera& camera, unsigned int width, unsigned int height);
                ~Scene();
                
                int render();
                
                // Model management
                bool loadModel(const std::string& filepath);
                void removeModel(int index);
                void clearAllModels();
                int getModelCount() const { return m_models.size(); }

                std::shared_ptr<renderer::info::SceneInfo> m_info;
            
            private:
                GLuint FBO;

                GLuint skyboxFBO;
                GLuint skyboxVAO;
                GLuint skyboxVBO;

                GLuint floorFBO;
                GLuint floorVAO;
                GLuint floorVBO;
                GLuint floorTextureRealistic;
                GLuint floorTextureCartoon;

                GLuint skyboxTextureRealistic;
                GLuint skyboxTextureCartoon;

                // 3D Models
                GLuint modelFBO;
                std::vector<std::shared_ptr<model::Model>> m_models;

                int clear();

                int initSkybox();
                int renderSkybox();
                int terminateSkybox();

                int initFloor();
                int renderFloor();
                int terminateFloor();

                int initModels();
                int renderModels();
                int terminateModels();

                int init();
                int terminate();
        };
    }
}
