#pragma once

#include <vector>
#include <string>
#include <map>

#include <common/pmg_physics.h>
#include <common/PMG_Common.h>
#include <common/navigation.h>
#include <common/PloinkysJSONLibrary.h>

#include "Model.h"
#include "GLBFileLoader.h"
#include "Camera.h"
#include "Mesh.h"
#include "Armature.h"
#include "core/graphics/graphics-engine.h"
#include "Animation.h"
#include "client-asset-manager.h"
#include "core/rendering/render-command.h"
#include "game/client-game-state.h"

#define NAV_DEBUG
class ParticleEffect;
class ParticleEmitter;

typedef struct FlatUnlitShaderVertex_t {
	float position[3];
	float color[4];
} FlatUnlitShaderVertex_t;

typedef struct SkinnnedMeshShaderVertex_t {
	float position[3];
	float normal[3];
	float texCoord[2];
	uint8_t joints[4];
	float weights[4];
} SkinnnedMeshShaderVertex_t;

typedef struct ParticleShaderVertex_t {
	float position[3];
	float tex_coord[2];
} ParticleShaderVertex_t;

typedef struct ParticleShaderVertexInstance_t {
	float instance_position[3];
} ParticleShaderVertexInstance_t;

typedef struct PostProcess_s {
    float saturation;
    float padding[3];
} PostProcess_t;

class CRenderer {
public:
    CRenderer(IGraphicsEngine* pGraphicsEngine);
    ~CRenderer();
    void Initialize(bool bFullScreen, CClientAssetManager* assetManager, int width_, int height_);
    void LoadResources(CClientAssetManager* pAssetManager);
    void SetDimensions(int width_, int height_);
    void UpdateCameraMatrix();

    Camera m_camera;
    mat_t m_projMatrix;
    mat_t cameraMatrix;

    void SetPostProcess(PostProcess_t post);
    void RenderText(int x, int y, int w, int h, float color[3], std::string text);
    void RenderText(int x, int y, int w, int h, std::string text);
    void DrawRect(int x, int y, int w, int h, float color[3]);
    void DrawShape(std::vector<Vector2> points, float color[3]);
    void FillShape(std::vector<Vector2> points, float color[3]);
    void FillRect(int x, int y, int w, int h, float color[3]);
    void DrawImage(float x, float y, float w, float h, HBitmap hBitmap);

    void DrawMap();

    void Render(CClientGameState* pGameState, float frac);

    void Present();
    void SetFullscreen(bool bFullscreen);

    // Renders a semi-transparent gray cover over the specified area, for example for cooldowns.
    void RenderPartialCover(float fX, float fY, float fWidth, float fHeight, float fCoverage);


    void RenderChat(std::vector<std::string> vecMsgs);

    void QueueParticle(ParticleEmitter* pParticleEmitter);
    void Submit(RenderCommand_t command);
    void Submit(UIRenderCommand_t command);

private:
    PostProcess_t m_postSettings;

    IGraphicsEngine* m_pGraphicsEngine;
    int m_width;
    int m_height;

    std::map<std::string, Model*> models_;

    bool InitParticleEmitter(ParticleEmitter* pEmitter);
    bool InitParticleEffect(ParticleEffect* pSystem);

    HShaderProgram m_hGlbShaderProgram;
    HShaderProgram m_hParticleShaderProgram;
    HShaderProgram m_hFlatUnlitShaderProgram;
    HShaderProgram m_hPostShaderProgram = INVALID_HANDLE;

    HBuffer m_hFrameConstBuffer;
    HBuffer m_hModelConstBuffer;
    HBuffer m_hSkinnedModelConstBuffer;
    HBuffer m_hBillboardFrameConstBuffer;
    HBuffer m_hPostFrameConstBuffer;
    HBuffer m_hParticleVertexBuffer;
        
    #ifdef NAV_DEBUG
    // --- navigation grid rendering ---
    HBuffer m_pNavGridVertexBuffer;
    HBuffer m_pNavGridIndexBuffer;
    #endif
    
    CClientAssetManager* m_pAssetManager;

    std::vector<RenderCommand_t> m_vecCommands;
    std::vector<UIRenderCommand_t> m_vecUICommands;

    HTexture m_hNoTexture;

    void UploadModelToGPU(ModelAsset_t& modelAsset);
    Mesh* LoadMesh(GLBModelMesh glbMesh);
    ModelNode* LoadNode(GLBNode glbNode);

    void Draw(UIRenderCommand_t cmd);
    void Draw(RenderCommand_t cmd);
    void RenderParticle(ParticleEmitter* emitter);
};
