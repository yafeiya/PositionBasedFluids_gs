#include "scene.hpp"


#include "../../include/stb_image.h"
#include "glad/glad.h"
#include "GLFW/glfw3.h"
#include "glm/glm.hpp"

#include <vector>
#include <string>

#include "../common/shader.hpp"
#include "../common/compute_shader.hpp"
#include "utils.hpp"
#include "parameter.hpp"

namespace renderer {
    namespace scene {
        ComputeShader clearCS;
        Shader skyboxShader;
        Shader floorShader;
        Shader shader;
        Shader modelShader;
        
        // Model management
        bool enableModel = false;
        int currentModelIndex = -1;
        std::vector<std::string> modelNames;
        bool debugShowVertexColor = true;  // 调试：直接显示顶点颜色

        // skybox
        std::vector<float> skyboxVertices = {
            // positions          
            -1.0f,  1.0f, -1.0f,
            -1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,

            -1.0f, -1.0f,  1.0f,
            -1.0f, -1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,

            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f,  1.0f,
            1.0f,  1.0f,  1.0f,
            1.0f,  1.0f,  1.0f,
            1.0f,  1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,

            -1.0f, -1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
            1.0f,  1.0f,  1.0f,
            1.0f,  1.0f,  1.0f,
            1.0f, -1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,

            -1.0f,  1.0f, -1.0f,
            1.0f,  1.0f, -1.0f,
            1.0f,  1.0f,  1.0f,
            1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f, -1.0f,

            -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
            1.0f, -1.0f,  1.0f
        };

        std::vector<std::string> skyboxFacesRealistic = {
            "resource/skybox/realistic/right.jpg",
            "resource/skybox/realistic/left.jpg",
            "resource/skybox/realistic/top.jpg",
            "resource/skybox/realistic/bottom.jpg",
            "resource/skybox/realistic/front.jpg",
            "resource/skybox/realistic/back.jpg"
        };

        std::vector<std::string> skyboxFacesCartoon = {
            "resource/skybox/cartoon/px.png",
            "resource/skybox/cartoon/nx.png",
            "resource/skybox/cartoon/py.png",
            "resource/skybox/cartoon/ny.png",
            "resource/skybox/cartoon/pz.png",
            "resource/skybox/cartoon/nz.png"
        };

        // floor
        std::vector<float> floorVertices = {
            // positions          // normals         // texCoords
            -1.0f,  0.0f, -1.0f,  0.0f, 1.0f, 0.0f,  0.0f, 0.0f,
            1.0f,  0.0f, -1.0f,  0.0f, 1.0f, 0.0f,  1.0f, 0.0f,
            -1.0f,  0.0f,  1.0f,  0.0f, 1.0f, 0.0f,  0.0f, 1.0f,

            1.0f,  0.0f,  1.0f,  0.0f, 1.0f, 0.0f,  1.0f, 1.0f,
            -1.0f,  0.0f,  1.0f,  0.0f, 1.0f, 0.0f,  0.0f, 1.0f,
            1.0f,  0.0f, -1.0f,  0.0f, 1.0f, 0.0f,  1.0f, 0.0f,
        };
        const float FLOOR_SIZE = 8.0;

        // scene
        int Scene::initSkybox() {
            skyboxShader = Shader("src/renderer/shader/scene/skybox/skybox.vert", "src/renderer/shader/scene/skybox/skybox.frag");

            stbi_set_flip_vertically_on_load(false);
            skyboxTextureRealistic = utils::loadCubemap(skyboxFacesRealistic);
            skyboxTextureCartoon = utils::loadCubemap(skyboxFacesCartoon);

            // framebuffer
            {
            glGenFramebuffers(1, &skyboxFBO);
            glBindFramebuffer(GL_FRAMEBUFFER, skyboxFBO);

            utils::bindDepthAttachment(m_info->depthTexture);
            utils::bindColorAttachment(m_info->skyboxColorTexture, 0);

            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                std::cerr << "ERROR::FRAMEBUFFER:: Skybox framebuffer is not complete!" << std::endl;
            }
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            }

            // vertex array and buffer
            {
            glGenVertexArrays(1, &skyboxVAO);
            glGenBuffers(1, &skyboxVBO);
        
            glBindVertexArray(skyboxVAO);
            glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
            glBufferData(GL_ARRAY_BUFFER, skyboxVertices.size() * sizeof(float), &skyboxVertices[0], GL_STATIC_DRAW);

            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
            glEnableVertexAttribArray(0);

            glBindVertexArray(0);
            }

            return 0;
        }

        int Scene::renderSkybox() {
            glBindFramebuffer(GL_FRAMEBUFFER, skyboxFBO);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(GL_LEQUAL);
            glDepthMask(GL_TRUE);

            skyboxShader.use();

            glm::mat4 uView = glm::mat4(glm::mat3(m_info->view()));
            skyboxShader.setMat4("uView", uView);

            glm::mat4 uProjection = m_info->projection();
            skyboxShader.setMat4("uProjection", uProjection);

            if (renderer::fluid::displayMode == renderer::fluid::DisplayMode::CARTOON || renderer::fluid::displayMode == renderer::fluid::DisplayMode::FOAM) {
                m_info->skyboxTexture = skyboxTextureCartoon;
            }
            else {
                m_info->skyboxTexture = skyboxTextureRealistic;
            }
            utils::bindTextureCubeMap(skyboxShader, "uSkyboxTexture", m_info->skyboxTexture, 0);

            glBindVertexArray(skyboxVAO);
            glDrawArrays(GL_TRIANGLES, 0, 36);
            glBindVertexArray(0);

            glDepthFunc(GL_LESS);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);

            return 0;
        }

        int Scene::terminateSkybox() {
            glDeleteVertexArrays(1, &skyboxVAO);
            glDeleteBuffers(1, &skyboxVBO);
            glDeleteProgram(skyboxShader.ID);

            glDeleteTextures(1, &skyboxTextureRealistic);
            glDeleteTextures(1, &skyboxTextureCartoon);

            skyboxVertices.clear();
            skyboxFacesRealistic.clear();
            skyboxFacesCartoon.clear();

            return 0;
        }
    
        int Scene::initFloor() {
            floorShader = Shader("src/renderer/shader/scene/floor/floor.vert", "src/renderer/shader/scene/floor/floor.frag");

            stbi_set_flip_vertically_on_load(false);
            floorTextureRealistic = utils::loadTexture("resource/floor/realistic.jpg");
            floorTextureCartoon = utils::loadTexture("resource/floor/cartoon.png");

            // framebuffer
            {
            glGenFramebuffers(1, &floorFBO);
            glBindFramebuffer(GL_FRAMEBUFFER, floorFBO);

            utils::bindDepthAttachment(m_info->depthTexture);
            utils::bindColorAttachment(m_info->otherSceneColorTexture, 0);
            utils::bindColorAttachment(m_info->validTexture, 1);
            utils::bindColorAttachment(m_info->positionTexture, 2);
            utils::bindColorAttachment(m_info->normalTexture, 3);
            utils::setDrawbuffersLayout(3);

            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                std::cerr << "ERROR::FRAMEBUFFER:: Floor framebuffer is not complete!" << std::endl;
            }
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            }

            // vertex array and buffer
            {
            glGenVertexArrays(1, &floorVAO);
            glGenBuffers(1, &floorVBO);

            glBindVertexArray(floorVAO);
            glBindBuffer(GL_ARRAY_BUFFER, floorVBO);
            glBufferData(GL_ARRAY_BUFFER, floorVertices.size() * sizeof(float), &floorVertices[0], GL_STATIC_DRAW);

            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
            glEnableVertexAttribArray(2);

            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glBindVertexArray(0);
            }

            return 0;
        }

        int Scene::renderFloor() {
            glBindFramebuffer(GL_FRAMEBUFFER, floorFBO);
            glClear(GL_COLOR_BUFFER_BIT);
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(GL_LEQUAL);
            glDepthMask(GL_TRUE);

            floorShader.use();
            // MVP transform
            glm::mat4 uModel = glm::mat4(1.0f);
            uModel = glm::scale(uModel, glm::vec3(FLOOR_SIZE, 1.0f, FLOOR_SIZE));
            #ifdef eGPU
            uModel = glm::translate(uModel, glm::vec3(0.0f, -1.5f, 0.0f));
            #else
            uModel = glm::translate(uModel, glm::vec3(0.0f, -0.25f, 0.0f));
            #endif
            // uModel = glm::translate(uModel, glm::vec3(0.0f, -1.0f, 0.0f));
            floorShader.setMat4("uModel", uModel);
            glm::mat4 uView = m_info->view();
            floorShader.setMat4("uView", uView);
            glm::mat4 uProjection = m_info->projection();
            floorShader.setMat4("uProjection", uProjection);
            glm::mat4 uModelTranspose = glm::transpose(uModel);
            floorShader.setMat4("uModelTranspose", uModelTranspose);
            // textures
            if (renderer::fluid::displayMode == renderer::fluid::DisplayMode::CARTOON || renderer::fluid::displayMode == renderer::fluid::DisplayMode::FOAM) {
                utils::bindTexture2D(floorShader, "uFloorTexture", floorTextureCartoon, 0);
            }
            else {
                utils::bindTexture2D(floorShader, "uFloorTexture", floorTextureRealistic, 0);
            }
            // light
            floorShader.setVec3("uLight.position", glm::vec3(3.0f, 3.0f, 3.0f));
            floorShader.setVec3("uLight.intensity", glm::vec3(1.0f, 1.0f, 1.0f));

            glBindVertexArray(floorVAO);
            glDrawArrays(GL_TRIANGLES, 0, 6);
            glBindVertexArray(0);

            glBindFramebuffer(GL_FRAMEBUFFER, 0);   

            return 0;
        }

        int Scene::terminateFloor() {
            glDeleteVertexArrays(1, &floorVAO);
            glDeleteBuffers(1, &floorVBO);
            glDeleteTextures(1, &floorTextureRealistic);
            glDeleteTextures(1, &floorTextureCartoon);
            glDeleteProgram(floorShader.ID);

            floorVertices.clear();

            return 0;
        }

        int Scene::init() {
            clearCS = ComputeShader("src/renderer/shader/scene/clear.comp");
            shader = Shader("src/renderer/shader/scene/scene.vert", "src/renderer/shader/scene/scene.frag");

            // framebuffer
            {
            glGenFramebuffers(1, &FBO);
            glBindFramebuffer(GL_FRAMEBUFFER, FBO);

            utils::bindDepthAttachment(m_info->depthTexture);
            utils::bindColorAttachment(m_info->colorTexture, 0);

            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                std::cerr << "ERROR::FRAMEBUFFER:: Scene off screen framebuffer is not complete!" << std::endl;
            }
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            }

            // vertex array and buffer
            {
            }

            initSkybox();
            initFloor();
            initModels();

            return 0;
        }

        int Scene::clear() {
            clearCS.use();
            clearCS.setIvec2("uScreenSize", glm::ivec2(m_info->width, m_info->height));
            clearCS.dispatchCompute(m_info->width * m_info->height);

            glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
            return 0;
        }

        int Scene::render() {
            m_info->setViewport();

            // prepare
            clear();
            renderSkybox();
            renderFloor();
            
            // Render 3D models
            if (enableModel) {
                renderModels();
            }

            // off screen render
            glBindFramebuffer(GL_FRAMEBUFFER, FBO);
            glClear(GL_COLOR_BUFFER_BIT);
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(GL_LESS);
            glDepthMask(GL_FALSE);

            shader.use();
            utils::bindTexture2D(shader, "uOtherSceneColorTexture", m_info->otherSceneColorTexture, 0);
            utils::bindTexture2D(shader, "uSkyboxColorTexture", m_info->skyboxColorTexture, 1);
            utils::bindTexture2D(shader, "uValidTexture", m_info->validTexture, 2);

            utils::drawScreenQuad();

            glDepthMask(GL_TRUE);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            
            return 0;
        }

        int Scene::terminate() {
            terminateSkybox();
            terminateFloor();
            terminateModels();

            glDeleteFramebuffers(1, &skyboxFBO);
            glDeleteFramebuffers(1, &floorFBO);
            

            return 0;
        }

        Scene::Scene(Camera& camera, unsigned int width, unsigned int height) 
                    : m_info(std::make_shared<renderer::info::SceneInfo>(camera, width, height)) {
            init();
        }

        Scene::~Scene() {
            terminate();
        }

        // Model management functions
        int Scene::initModels() {
            modelShader = Shader("src/renderer/shader/scene/model/model.vert", 
                                "src/renderer/shader/scene/model/model.frag");
            
            // framebuffer for models
            glGenFramebuffers(1, &modelFBO);
            glBindFramebuffer(GL_FRAMEBUFFER, modelFBO);
            
            utils::bindDepthAttachment(m_info->depthTexture);
            utils::bindColorAttachment(m_info->otherSceneColorTexture, 0);
            utils::bindColorAttachment(m_info->validTexture, 1);
            utils::bindColorAttachment(m_info->positionTexture, 2);
            utils::bindColorAttachment(m_info->normalTexture, 3);
            utils::setDrawbuffersLayout(3);
            
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                std::cerr << "ERROR::FRAMEBUFFER:: Model framebuffer is not complete!" << std::endl;
            }
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            
            return 0;
        }

        int Scene::renderModels() {
            if (m_models.empty()) {
                return 0;
            }
            
            glBindFramebuffer(GL_FRAMEBUFFER, modelFBO);
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(GL_LEQUAL);
            glDepthMask(GL_TRUE);
            
            modelShader.use();
            
            // Set common uniforms
            glm::mat4 uView = m_info->view();
            modelShader.setMat4("uView", uView);
            glm::mat4 uProjection = m_info->projection();
            modelShader.setMat4("uProjection", uProjection);
            
            // Light settings
            modelShader.setVec3("uLight.position", glm::vec3(3.0f, 3.0f, 3.0f));
            modelShader.setVec3("uLight.intensity", glm::vec3(1.0f, 1.0f, 1.0f));
            modelShader.setVec3("uCameraPos", m_info->camera.Position);
            
            // Render each model
            for (auto& model : m_models) {
                if (!model->isLoaded()) {
                    continue;
                }
                
                glm::mat4 uModel = model->modelMatrix;
                modelShader.setMat4("uModel", uModel);
                glm::mat4 uModelTranspose = glm::transpose(uModel);
                modelShader.setMat4("uModelTranspose", uModelTranspose);
                
                // Material properties
                modelShader.setVec3("uDiffuseColor", model->diffuseColor);
                modelShader.setVec3("uSpecularColor", model->specularColor);
                modelShader.setFloat("uShininess", model->shininess);
                
                // 如果模型有顶点颜色，则使用顶点颜色
                modelShader.setBool("uUseVertexColor", model->hasVertexColors);
                
                // 调试模式：直接显示颜色
                modelShader.setBool("uDebugColor", debugShowVertexColor);
                
                model->render();
            }
            
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            
            return 0;
        }

        int Scene::terminateModels() {
            clearAllModels();
            
            if (modelFBO != 0) {
                glDeleteFramebuffers(1, &modelFBO);
                modelFBO = 0;
            }
            
            glDeleteProgram(modelShader.ID);
            
            return 0;
        }

        bool Scene::loadModel(const std::string& filepath) {
            auto model = std::make_shared<model::Model>();
            
            // Auto-detect format (OBJ or PLY)
            if (!model->load(filepath)) {
                std::cerr << "Failed to load model: " << filepath << std::endl;
                return false;
            }
            
            // Set default transformation (can be adjusted via GUI)
            model->modelMatrix = glm::mat4(1.0f);
            model->modelMatrix = glm::scale(model->modelMatrix, glm::vec3(0.5f));
            #ifdef eGPU
            model->modelMatrix = glm::translate(model->modelMatrix, glm::vec3(0.0f, 0.6f, 0.0f));
            model->modelMatrix = glm::rotate(model->modelMatrix, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
            #else
            model->modelMatrix = glm::translate(model->modelMatrix, glm::vec3(0.0f, 0.0f, 0.0f));
            #endif
            
            m_models.push_back(model);
            
            // Extract filename from path
            size_t lastSlash = filepath.find_last_of("/\\");
            std::string filename = (lastSlash != std::string::npos) ? 
                                   filepath.substr(lastSlash + 1) : filepath;
            modelNames.push_back(filename);
            
            currentModelIndex = m_models.size() - 1;
            enableModel = true;
            
            std::cout << "Model loaded successfully. Total models: " << m_models.size() << std::endl;
            
            return true;
        }

        void Scene::removeModel(int index) {
            if (index < 0 || index >= m_models.size()) {
                return;
            }
            
            m_models.erase(m_models.begin() + index);
            modelNames.erase(modelNames.begin() + index);
            
            if (m_models.empty()) {
                currentModelIndex = -1;
                enableModel = false;
            }
            else if (currentModelIndex >= m_models.size()) {
                currentModelIndex = m_models.size() - 1;
            }
        }

        void Scene::clearAllModels() {
            m_models.clear();
            modelNames.clear();
            currentModelIndex = -1;
            enableModel = false;
        }

    }
}
