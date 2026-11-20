#include "Renderer.h"

#include "common/PloinkysJSONLibrary.h"
#include "client-asset-manager.h"
#include "ParticleEmitter.h"
#include "ParticleEffect.h"
#include "game/components/components.h"

CRenderer::~CRenderer() {
	for (auto model_it : models_) {
		delete model_it.second;
	}
}

CRenderer::CRenderer(IGraphicsEngine* pGraphicsEngine) {
	m_pGraphicsEngine = pGraphicsEngine;
}

void CRenderer::Initialize(bool bFullScreen, CClientAssetManager* assetManager, int width_, int height_) {
    m_width = width_;
    m_height = height_;

    float hp = static_cast<float>(M_PI / 180.0);

    m_projMatrix = PMathMatPerspectiveRH(ToRadians(m_camera.fov), (float)m_width / (float)m_height, m_camera.nearClip, m_camera.farClip);
    // Set initial constant matrix values
    cameraMatrix = PMathMatTranspose(PMathMatTranslation(m_camera.position.x, m_camera.position.y, m_camera.position.z));

	m_pAssetManager = assetManager;

	m_hFrameConstBuffer = m_pGraphicsEngine->CreateConstantBuffer(sizeof(FrameConstants_t), nullptr);
	m_hModelConstBuffer = m_pGraphicsEngine->CreateConstantBuffer(sizeof(ModelConstants_t), nullptr);
	m_hSkinnedModelConstBuffer = m_pGraphicsEngine->CreateConstantBuffer(sizeof(SkinnedModelConstants_t), nullptr);
	m_hBillboardFrameConstBuffer = m_pGraphicsEngine->CreateConstantBuffer(sizeof(BillboardFrameConstants_t), nullptr);
	m_hPostFrameConstBuffer = m_pGraphicsEngine->CreateConstantBuffer(sizeof(PostProcess_t), nullptr);

	ParticleShaderVertex_t vertices[6]{
		{ {-1, 1, 0}, {0, 0} },
		{ {1, -1, 0}, {1, 1} },
		{ {1, 1, 0}, {1, 0} },
		{ {-1, 1, 0}, {0, 0} },
		{ {-1, -1, 0}, {0, 1} },
		{ {1, -1, 0}, {1, 1} },
	};
	m_hParticleVertexBuffer = m_pGraphicsEngine->CreateVertexBuffer(vertices, sizeof(ParticleShaderVertex_t) * 6, 6);

}

void CRenderer::LoadResources(CClientAssetManager* pAssetManager) {
    // ------------ NEW ------------
    std::vector<uint8_t> vecVsBytecode = pAssetManager->LoadFile("Shaders/glb.vert.cso");
    std::vector<uint8_t> vecPsBytecode = pAssetManager->LoadFile("Shaders/glb.pixel.cso");
	m_hGlbShaderProgram = m_pGraphicsEngine->LoadShaderProgram("glb", EVertexFormat::SKINNED_MESH, vecVsBytecode, vecPsBytecode);

    vecVsBytecode = pAssetManager->LoadFile("Shaders/particle.vert.cso");
    vecPsBytecode = pAssetManager->LoadFile("Shaders/particle.pixel.cso");
	m_hParticleShaderProgram = m_pGraphicsEngine->LoadShaderProgram("particle", EVertexFormat::PARTICLE, vecVsBytecode, vecPsBytecode);

    vecVsBytecode = pAssetManager->LoadFile("Shaders/flat_unlit.vert.cso");
    vecPsBytecode = pAssetManager->LoadFile("Shaders/flat_unlit.pixel.cso");
	m_hFlatUnlitShaderProgram = m_pGraphicsEngine->LoadShaderProgram("flat_unlit", EVertexFormat::STATIC_MESH, vecVsBytecode, vecPsBytecode);

    vecVsBytecode = pAssetManager->LoadFile("Shaders/post.vert.cso");
    vecPsBytecode = pAssetManager->LoadFile("Shaders/post.pixel.cso");
	m_hPostShaderProgram = m_pGraphicsEngine->LoadShaderProgram("post", EVertexFormat::NONE, vecVsBytecode, vecPsBytecode);

    // ------------ TEXTURES ------------
	// TODO do we need this somewhere lelse
	// bitmaps_.emplace("MissingTexture", CreateBitmapFromData(pAssetManager->LoadFile("Generic/missing_texture.bmp")));

	// ------------ IMAGES ------------
	m_pAssetManager->LoadTexture("assets/UI/move-to/move_to.png");
	m_pAssetManager->LoadTexture("assets/Persons/chess_person/blast_area.png");
	m_pAssetManager->LoadTexture("assets/Persons/chess_person/particle.png");
	m_pAssetManager->LoadTexture("assets/characters/stormcaller/abilities/stormbolt.png");

	m_hNoTexture = m_pAssetManager->LoadTexture("assets/shared/missing_texture.bmp");

#ifdef NAV_DEBUG
	FlatUnlitShaderVertex_t vertices[4] = {
		{{0, 10, 0}, {1, 0, 0, 1}},
		{{50, 10, 0}, {1, 0, 0, 1}},
		{{50, 10, -50}, {1, 0, 0, 1}},
		{{0, 10, -50}, {1, 0, 0, 1}},
	};

	unsigned int indices[6] = { 0, 1, 2, 0, 2, 3 };

	m_pNavGridVertexBuffer = m_pGraphicsEngine->CreateVertexBuffer(vertices, sizeof(FlatUnlitShaderVertex_t) * 4, 4);
	m_pNavGridIndexBuffer = m_pGraphicsEngine->CreateIndexBuffer(indices, 6);
#endif
}

void CRenderer::SetDimensions(int width_, int height_) {
	m_pGraphicsEngine->SetWindowDimensions(width_, height_);

    m_width = width_;
    m_height = height_;

    float hp = static_cast<float>(M_PI / 180.0);
    m_projMatrix = PMathMatPerspectiveRH(ToRadians(m_camera.fov), (float)m_width / (float)m_height, m_camera.nearClip, m_camera.farClip);
}

void CRenderer::UpdateCameraMatrix() {
	mat_t rotMat = PMathMatTranspose(PMathMatRollPitchYaw(ToRadians(m_camera.rotation.z),
		ToRadians(m_camera.rotation.x),
		ToRadians(m_camera.rotation.y)));

	mat_t transMat = PMathMatTranslation(-m_camera.position.x, -m_camera.position.y, -m_camera.position.z);

	cameraMatrix = rotMat * transMat;
}

void CRenderer::RenderText(int x, int y, int w, int h, std::string text) {
	float color[3] = {1.0, 1.0, 1.0};
	RenderText(x, y, w, h, color, text);
}

void CRenderer::RenderText(int x, int y, int w, int h, float color[3], std::string text) {
	UIRenderCommand_t cmd;
	cmd.eType = EUIRenderCommandType::TEXT;
	cmd.x = x;
	cmd.y = y;
	cmd.w = w;
	cmd.h = h;
	cmd.color[0] = color[0];
	cmd.color[1] = color[1];
	cmd.color[2] = color[2];
	cmd.strText = text;
	Submit(cmd);
}

void CRenderer::DrawRect(int x, int y, int w, int h, float color[3]) {
	UIRenderCommand_t cmd;
	cmd.eType = EUIRenderCommandType::OUTLINE_RECT;
	cmd.x = x;
	cmd.y = y;
	cmd.w = w;
	cmd.h = h;
	cmd.color[0] = color[0];
	cmd.color[1] = color[1];
	cmd.color[2] = color[2];
	Submit(cmd);
}

void CRenderer::DrawShape(std::vector<Vector2> points, float color[3]) {
	UIRenderCommand_t cmd;
	cmd.eType = EUIRenderCommandType::OUTLINE_SHAPE;
	cmd.vecPoints = points;
	cmd.nPoints = points.size();
	cmd.color[0] = color[0];
	cmd.color[1] = color[1];
	cmd.color[2] = color[2];
	Submit(cmd);
};

void CRenderer::FillShape(std::vector<Vector2> points, float color[3]) {
	UIRenderCommand_t cmd;
	cmd.eType = EUIRenderCommandType::FILL_SHAPE;
	cmd.vecPoints = points;
	cmd.nPoints = points.size();
	cmd.color[0] = color[0];
	cmd.color[1] = color[1];
	cmd.color[2] = color[2];
	Submit(cmd);
};

void CRenderer::FillRect(int x, int y, int w, int h, float color[3]) {
	UIRenderCommand_t cmd;
	cmd.eType = EUIRenderCommandType::FILL_RECT;
	cmd.x = x;
	cmd.y = y;
	cmd.w = w;
	cmd.h = h;
	cmd.color[0] = color[0];
	cmd.color[1] = color[1];
	cmd.color[2] = color[2];
	Submit(cmd);
}

void CRenderer::DrawImage(float x, float y, float w, float h, HBitmap hBitmap) {
	UIRenderCommand_t cmd;
	cmd.eType = EUIRenderCommandType::IMAGE;
	cmd.x = x;
	cmd.y = y;
	cmd.w = w;
	cmd.h = h;
	cmd.hBmp = hBitmap;
	Submit(cmd);
}

void CRenderer::Draw(RenderCommand_t cmd) {
	switch(cmd.eType) {
		case ERenderCommandType::SKINNED_MESH:
			m_pGraphicsEngine->BindShaderProgram(m_hGlbShaderProgram);
			break;
		case ERenderCommandType::PARTICLE_SYSTEM:
			m_pGraphicsEngine->BindShaderProgram(m_hParticleShaderProgram);
			break;
		default:
			Logger::Err("Failed to render: invalid render command type");
			return;
	}

	FrameConstants_t frameConstants {};
	frameConstants.cameraMatrix = cameraMatrix;
	frameConstants.projMatrix = m_projMatrix;
	m_pGraphicsEngine->UpdateBuffer(m_hFrameConstBuffer, &frameConstants, sizeof(FrameConstants_t));
	m_pGraphicsEngine->BindVertexShaderConstantBuffer(0, m_hFrameConstBuffer);

	ModelConstants_t modelConstants {};
	mat_t rotMat = PMathMatRollPitchYaw(
		ToRadians(cmd.vec3Rotation.z),
		ToRadians(cmd.vec3Rotation.x),
		ToRadians(cmd.vec3Rotation.y));
		
	float a = CalculateAngle({cmd.vec3Position.x, cmd.vec3Position.z}, {m_camera.position.x, m_camera.position.z});
 	float x = ToRadians(a);
	if(cmd.eType == ERenderCommandType::PARTICLE_SYSTEM) {
		rotMat = PMathMatRollPitchYaw(ToRadians(0), ToRadians(0), x);
	}
	mat_t transMat = PMathMatTranslation(cmd.vec3Position.x, cmd.vec3Position.y, cmd.vec3Position.z);
	mat_t scaleMat = PMathMatScaling(cmd.vec3Scale.x, cmd.vec3Scale.y, cmd.vec3Scale.z);
	modelConstants.modelMatrix = (transMat * rotMat * scaleMat);
	m_pGraphicsEngine->UpdateBuffer(m_hModelConstBuffer, &modelConstants, sizeof(ModelConstants_t));
	m_pGraphicsEngine->BindVertexShaderConstantBuffer(1, m_hModelConstBuffer);

	if(cmd.eType == ERenderCommandType::SKINNED_MESH) {
		SkinnedModelConstants_t skinnedModelConstants {};
		for(int i = 0; i < 256; i++) {
			skinnedModelConstants.boneTransforms[i] = cmd.vecBones[i];
		}
		
		m_pGraphicsEngine->UpdateBuffer(m_hSkinnedModelConstBuffer, &skinnedModelConstants, sizeof(SkinnedModelConstants_t));
		m_pGraphicsEngine->BindVertexShaderConstantBuffer(2, m_hSkinnedModelConstBuffer);
	} else if(cmd.eType == ERenderCommandType::PARTICLE_SYSTEM) {
		BillboardFrameConstants_t bbData {};
		bbData.billboardMatrix = PMathMatTranspose(PMathMatIdentity());
		m_pGraphicsEngine->UpdateBuffer(m_hBillboardFrameConstBuffer, &bbData, sizeof(BillboardFrameConstants_t));
		m_pGraphicsEngine->BindVertexShaderConstantBuffer(2, m_hBillboardFrameConstBuffer);
	}

	if (cmd.hTexture != INVALID_HANDLE) {
		m_pGraphicsEngine->BindTexture(0, cmd.hTexture);
	} else {
		m_pGraphicsEngine->BindTexture(0, m_hNoTexture);
	}

	if(cmd.eType == ERenderCommandType::SKINNED_MESH) {
		m_pGraphicsEngine->SetVertexBuffer(0, cmd.hVertexBuffer, sizeof(SkinnnedMeshShaderVertex_t), 0); // TODO glb_shader_vertex_t ??
	}

	if(cmd.eType == ERenderCommandType::PARTICLE_SYSTEM) {
		m_pGraphicsEngine->SetVertexBuffer(0, cmd.hVertexBuffer, sizeof(ParticleShaderVertex_t), 0);
		m_pGraphicsEngine->SetVertexBuffer(1, cmd.hInstanceBuffer, sizeof(ParticleShaderVertexInstance_t), 0);
	}

	
	if(cmd.eType == ERenderCommandType::SKINNED_MESH) {
		m_pGraphicsEngine->SetIndexBuffer(cmd.hIndexBuffer);
		m_pGraphicsEngine->DrawIndexed(cmd.uIndexCount);
	} else if (cmd.eType == ERenderCommandType::PARTICLE_SYSTEM) {
		m_pGraphicsEngine->EnableAlphaBlending();
		m_pGraphicsEngine->EnableDepthStencilState();
		m_pGraphicsEngine->DrawInstanced(6, cmd.uInstanceCount);
		m_pGraphicsEngine->DisableAlphaBlending();
		m_pGraphicsEngine->DisableDepthStencilState();
	}
}

void CRenderer::Draw(UIRenderCommand_t cmd) {
	ICanvas2D* pCanvas = m_pGraphicsEngine->GetCanvas2D();
	switch (cmd.eType) {
		case EUIRenderCommandType::TEXT:
			pCanvas->RenderText(cmd.x, cmd.y, cmd.w, cmd.h, cmd.color, cmd.strText);
			break;
		case EUIRenderCommandType::OUTLINE_SHAPE:
			pCanvas->DrawShape(cmd.vecPoints, cmd.nPoints, cmd.color);
			break;
		case EUIRenderCommandType::FILL_SHAPE:
			pCanvas->FillShape(cmd.vecPoints, cmd.nPoints, cmd.color);
			break;
		case EUIRenderCommandType::OUTLINE_RECT:
			pCanvas->DrawRect(cmd.x, cmd.y, cmd.w, cmd.h, cmd.color);
			break;
		case EUIRenderCommandType::FILL_RECT:
			pCanvas->FillRect(cmd.x, cmd.y, cmd.w, cmd.h, cmd.color);
			break;
		case EUIRenderCommandType::IMAGE:
			if(cmd.hBmp != INVALID_HANDLE) {
				pCanvas->DrawImage(cmd.x, cmd.y, cmd.w, cmd.h, cmd.hBmp);
			} else {
				Logger::Err("Attempting to draw invalid image");
			}
			break;
		case EUIRenderCommandType::NONE:
		default:
			break;
	}
}

void CRenderer::RenderParticle(ParticleEmitter* emitter) {
	m_pGraphicsEngine->BindShaderProgram(m_hParticleShaderProgram);

	float rotY = atan2(emitter->position.x - m_camera.position.x, emitter->position.z - m_camera.position.z);
	float rotX = -atan2(emitter->position.y -m_camera.position.y, m_camera.position.z- emitter->position.z);
	float rotZ = 0; // no camera roll

	if (emitter->static_angle) {
		rotX = ToRadians(emitter->particle_angle.x);
		rotY = ToRadians(emitter->particle_angle.y);
		rotZ = ToRadians(emitter->particle_angle.z);
	}

	FrameConstants_t data{};
	data.cameraMatrix = cameraMatrix;
	data.projMatrix = m_projMatrix;
	BillboardFrameConstants_t bbData {};
	bbData.billboardMatrix = PMathMatTranspose(PMathMatRollPitchYaw(rotZ, rotX, rotY));

	m_pGraphicsEngine->UpdateBuffer(m_hFrameConstBuffer, &data, sizeof(FrameConstants_t));
	m_pGraphicsEngine->UpdateBuffer(m_hBillboardFrameConstBuffer, &bbData, sizeof(BillboardFrameConstants_t));

	ModelConstants_t modelData {};
	mat_t rotMat = PMathMatRollPitchYaw(ToRadians(emitter->rotation.z), ToRadians(emitter->rotation.x), ToRadians(emitter->rotation.y));
	mat_t transMat = PMathMatTranslation(emitter->position.x, emitter->position.y, emitter->position.z);
	mat_t scaleMat = PMathMatScaling(emitter->particle_scale.x, emitter->particle_scale.y, emitter->particle_scale.z);
	modelData.modelMatrix = (scaleMat * rotMat * transMat);

	m_pGraphicsEngine->UpdateBuffer(m_hModelConstBuffer, &modelData, sizeof(ModelConstants_t));

	std::vector<ParticleShaderVertexInstance_t> instances;

	std::sort(emitter->particles.begin(), emitter->particles.end(), [this, emitter](Particle& a, Particle& b) {
		Vector3 aVec = a.position + emitter->position;
		aVec.y = 0;
		Vector3 bVec = b.position + emitter->position;
		bVec.y = 0;
		return (m_camera.position - a.position).Length() > (m_camera.position - b.position).Length();
	});

	for (const Particle& particle : emitter->particles) {
		ParticleShaderVertexInstance_t p;
		p.instance_position[0] = particle.position.x;
		p.instance_position[1] = particle.position.y;
		p.instance_position[2] = particle.position.z;
		instances.push_back(p);
	}

	if(!emitter->instance_buffer_) {
		emitter->instance_buffer_ = m_pGraphicsEngine->CreateInstanceBuffer(instances.data(), instances.size(), sizeof(ParticleShaderVertexInstance_t) * instances.size());
	} else {
		m_pGraphicsEngine->UpdateBuffer(emitter->instance_buffer_, (void*) instances.data(), sizeof(ParticleShaderVertexInstance_t) * instances.size());
	}

	if(!emitter->vertex_buffer_) {
		ParticleShaderVertex_t vertices[6]{
			{ {-1, 1, 0}, {0, 0} },
			{ {1, -1, 0}, {1, 1} },
			{ {1, 1, 0}, {1, 0} },
			{ {-1, 1, 0}, {0, 0} },
			{ {-1, -1, 0}, {0, 1} },
			{ {1, -1, 0}, {1, 1} },
		};
		emitter->vertex_buffer_ = m_pGraphicsEngine->CreateVertexBuffer(vertices, sizeof(ParticleShaderVertex_t) * 6, 6);
	}


 	m_pGraphicsEngine->SetVertexBuffer(0, emitter->vertex_buffer_, sizeof(ParticleShaderVertex_t), 0);
	m_pGraphicsEngine->SetVertexBuffer(1, emitter->instance_buffer_, sizeof(ParticleShaderVertexInstance_t), 0);

	HTexture hTexture = m_pAssetManager->LoadTexture(emitter->texture_name_);
	m_pGraphicsEngine->BindTexture(0, hTexture);

	m_pGraphicsEngine->BindVertexShaderConstantBuffer(0, m_hFrameConstBuffer);
	m_pGraphicsEngine->BindVertexShaderConstantBuffer(1, m_hModelConstBuffer);
	m_pGraphicsEngine->BindVertexShaderConstantBuffer(2, m_hBillboardFrameConstBuffer);
	
	m_pGraphicsEngine->EnableAlphaBlending();
    m_pGraphicsEngine->EnableDepthStencilState();
	m_pGraphicsEngine->DrawInstanced(6, instances.size());
	m_pGraphicsEngine->DisableAlphaBlending();
    m_pGraphicsEngine->DisableDepthStencilState();
}

void CRenderer::DrawMap() {

	HModel hModel = m_pAssetManager->LoadModel("map1");
	ModelAsset_t& modelAsset = m_pAssetManager->GetModel(hModel);
	
	if(modelAsset.pModel == nullptr) {
		UploadModelToGPU(modelAsset);
	}

	for(const auto& meshPair : modelAsset.pModel->Meshes) {
		Mesh* mesh = meshPair.second;

		if(mesh == nullptr) {
			continue;
		}

		RenderCommand_t cmd {
			.eType = ERenderCommandType::SKINNED_MESH,
			.worldMatrix = {},
			.hModel = hModel,
			.vecBones = {},
		};

		if(mesh->MaterialIndex != -1 && modelAsset.pModel->Materials.size() > mesh->MaterialIndex) {
			cmd.hTexture = modelAsset.pModel->Materials.at(mesh->MaterialIndex)->hTexture;
		}

		cmd.hVertexBuffer = mesh->VertexBuffer;
		cmd.hIndexBuffer = mesh->IndexBuffer;
		cmd.uIndexCount = mesh->IndexCount;
		cmd.vec3Position = Vector3(0, 0, 0);
		cmd.vec3Rotation = Vector3(0, 0, 0);
		cmd.vec3Scale = Vector3(1, 1, 1);

		Submit(cmd);
	}
}

void CRenderer::Present() {
	m_pGraphicsEngine->ClearScreen();

	for(RenderCommand_t command : m_vecCommands) {
		switch(command.eType) {
			case ERenderCommandType::STATIC_MESH:
				Draw(command);
				break;
			case ERenderCommandType::SKINNED_MESH:
				Draw(command);
				break;
			case ERenderCommandType::PARTICLE_SYSTEM:
				Draw(command);
				break;
			default:
			case ERenderCommandType::NONE:
				break;
		}
	}

	if (m_hPostShaderProgram != INVALID_HANDLE) {
		m_pGraphicsEngine->UpdateBuffer(m_hPostFrameConstBuffer, &m_postSettings, sizeof(PostProcess_t));
		m_pGraphicsEngine->BindPixelShaderConstantBuffer(0, m_hPostFrameConstBuffer);
		m_pGraphicsEngine->PostProcess(m_hPostShaderProgram);
	}

	m_pGraphicsEngine->BeginUI();
	for(UIRenderCommand_t command : m_vecUICommands) {
		Draw(command);
	}
	
	if (!m_pGraphicsEngine->EndUI()) {
		Logger::Err("Failed to draw UI");
	}
	
	if (!m_pGraphicsEngine->Present()) {
		Logger::Err("Failed to present frame");
	}

	m_vecCommands.clear();
	m_vecUICommands.clear();


	// resetting defaults, TODO move
	m_postSettings.saturation = 1.0f;
}

void CRenderer::SetPostProcess(PostProcess_t post) {
	m_postSettings = post;
}

void CRenderer::SetFullscreen(bool bFullscreen) {
	m_pGraphicsEngine->SetFullScreen(bFullscreen);
}
	
void CRenderer::RenderPartialCover(float fX, float fY, float fWidth, float fHeight, float fCoverage) {
	float afCoverColor[4] = {0.0f, 0.0f, 1, 0.5f};
	float fHalfWidth = fWidth / 2;
	float fHalfHeight = fHeight / 2;
	if (fCoverage > 0.875) {
		float dx = 0.125 - (fCoverage - 0.875);
		float fx = 24 * (dx / 0.125);

		std::vector<Vector2> points = {
			{ fX + fHalfWidth, fY + fHalfHeight },
			{ fX + fHalfWidth + fx, fY },
			{ fX + fWidth, fY },
			{ fX + fWidth, fY + fHeight },
			{ fX, fY + fHeight },
			{ fX, fY },
			{ fX + fHalfWidth, fY },
		};
		FillShape(points, afCoverColor);
	}
	else if (fCoverage > 0.625) {
		float dx = 0.25 - (fCoverage - 0.625);
		float fx = 49 * (dx / 0.25);

		std::vector<Vector2> points = {
			{ fX + fHalfWidth, fY + fHalfHeight },
			{ fX + fWidth, fY + fx },
			{ fX + fWidth, fY + fHeight },
			{ fX, fY + fHeight },
			{ fX, fY },
			{ fX + fHalfWidth, fY },
		};
		FillShape(points, afCoverColor);
	}
	else if (fCoverage > 0.375f) {
		float dx = 0.25 - (fCoverage - 0.375);
		float fx = 49 * (dx / 0.25);

		std::vector<Vector2> points = {
			{ fX + fHalfWidth, fY + fHalfHeight },
			{ fX + fWidth - fx, fY + fHeight },
			{ fX, fY + fHeight },
			{ fX, fY },
			{ fX + fHalfWidth, fY },
		};
		FillShape(points, afCoverColor);
	}
	else if (fCoverage > 0.125f) {
		float dx = 0.25f - (fCoverage - 0.125f);
		float fx = 49 * (dx / 0.25f);

		std::vector<Vector2> points = {
			{ fX + fHalfWidth, fY + fHalfHeight },
			{ fX, fY + fHeight - fx },
			{ fX, fY },
			{ fX + fHalfWidth, fY },
		};
		FillShape(points, afCoverColor);
	}
	else if (fCoverage > 0) {
		float dx = 0.125f - fCoverage;
		float fx = 24.0f * (dx / 0.125f);

		std::vector<Vector2> points = {
			{ fX + fHalfWidth, fY + fHalfHeight },
			{ fX + fx, fY },
			{ fX + fHalfWidth, fY },
		};
		FillShape(points, afCoverColor);
	}
}

void CRenderer::RenderChat(std::vector<std::string> vecMsgs) {
	if (vecMsgs.size() == 0) {
		return;
	}

	float afRed[3] = { 255, 0, 0 };
	std::string strMsg = vecMsgs.back();
	RenderText(100, m_height - 100, 300, 10, afRed, strMsg);
}


bool CRenderer::InitParticleEmitter(ParticleEmitter* pEmitter) {
	ParticleShaderVertex_t vertices[6] {
		{ {-1, 1, 0}, {0, 0} },
		{ {1, 1, 0}, {1, 0} },
		{ {1, -1, 0}, {1, 1} },
		{ {-1, 1, 0}, {0, 0} },
		{ {1, -1, 0}, {1, 1} },
		{ {-1, -1, 0}, {0, 1} },
	};
	int vertex_count = 6;
	pEmitter->vertex_buffer_ = m_pGraphicsEngine->CreateVertexBuffer(vertices, vertex_count, sizeof(ParticleShaderVertex_t) * vertex_count);

	if (!pEmitter->vertex_buffer_) {
		return false;
	}

	ParticleShaderVertexInstance_t* instances = new ParticleShaderVertexInstance_t[pEmitter->particle_count]{};
	pEmitter->instance_buffer_ = m_pGraphicsEngine->CreateInstanceBuffer(instances, pEmitter->particle_count, sizeof(ParticleShaderVertexInstance_t));

	if (!pEmitter->instance_buffer_) {
		return false;
	}

	return true;
}


bool CRenderer::InitParticleEffect(ParticleEffect* pSystem) {
	for (ParticleEmitter* emitter : pSystem->emitters_) {
		if (!InitParticleEmitter(emitter)) {
			return false;
		}
	}

	return true;
}

void CRenderer::Submit(RenderCommand_t command) {
	m_vecCommands.push_back(command);
}

void CRenderer::Submit(UIRenderCommand_t command) {
	m_vecUICommands.push_back(command);
}

Mesh* CRenderer::LoadMesh(GLBModelMesh glbMesh) {
	Mesh* mesh = new Mesh();
	mesh->VertexBuffer = m_pGraphicsEngine->CreateVertexBuffer(glbMesh.Vertices.data(), glbMesh.Vertices.size() * sizeof(SkinnnedMeshShaderVertex_t), glbMesh.Vertices.size());
	mesh->IndexBuffer = m_pGraphicsEngine->CreateIndexBuffer(glbMesh.Indices.data(), glbMesh.Indices.size());
	mesh->IndexCount = glbMesh.Indices.size();
	mesh->MaterialIndex = glbMesh.MaterialIndex;
	return mesh;
}

ModelNode* CRenderer::LoadNode(GLBNode glbNode) {
	ModelNode* modelNode = new ModelNode();
	modelNode->Mesh = glbNode.Mesh;
	modelNode->Skin = glbNode.Skin;

	for(const auto& glbChildNode : glbNode.Children) {
		modelNode->Children.push_back(glbChildNode);
	}
	return modelNode;
}

void CRenderer::UploadModelToGPU(ModelAsset_t& modelAsset) {
	modelAsset.pModel = new Model();
	for(const auto& glbNode : modelAsset.pGlbModel->Nodes) {
		ModelNode* modelNode = LoadNode(glbNode.second);
		modelAsset.pModel->Nodes.emplace(glbNode.first, modelNode);
	}

	for(const auto& glbMesh : modelAsset.pGlbModel->Meshes) {
		Mesh* mesh = LoadMesh(glbMesh.second);
		modelAsset.pModel->Meshes.emplace(glbMesh.first, mesh);
	}

	for(const auto& m : modelAsset.pGlbModel->Materials) {
		Material* material = new Material();
		material->hTexture = m_pAssetManager->LoadTextureFromData(m.second.TextureData);
		modelAsset.pModel->Materials.emplace(m.first, material);
	}
				
	for(const auto& skin : modelAsset.pGlbModel->Skins) {
		Armature* armature = new Armature();
		const auto& glbSkin = skin.second;

		for(int i = 0; i < glbSkin.Joints.size(); i++) {
			const auto& joint = glbSkin.Joints[i];
			Bone bone = Bone();
			bone.Index = joint;
			armature->bones.push_back(bone);
		}

		for(int i = 0; i < glbSkin.Joints.size(); i++) {
			for(auto childIndex : modelAsset.pGlbModel->Nodes[glbSkin.Joints[i]].Children) {
				for(int j = 0; j < armature->bones.size(); j++) {
					if(armature->bones[j].Index == childIndex) {
						armature->bones[j].parent_index = glbSkin.Joints[i];
					}
				}
			}
		}

		armature->global_inverse_bind_poses = glbSkin.InverseBindMatrices;

		modelAsset.pModel->Skins.emplace(skin.first, armature);
	}

	for(const auto& glbAnimationEntry : modelAsset.pGlbModel->Animations) {
		GLBAnimation glbAnimation = glbAnimationEntry.second;
		Animation* animation = new Animation();
		modelAsset.pModel->Animations.emplace(glbAnimation.Name, animation);

		animation->duration = glbAnimation.Duration;
			
		float fMaxTime = 0;
		for(const auto& channel : glbAnimation.Channels) {
			AnimationTrack track;
			track.Path = channel.Path;
			track.NodeIndex = channel.TargetNode;
			for(const auto& keyFrame : channel.KeyFrames) {
				AnimationKeyFrame kf = AnimationKeyFrame();
				BonePosition bn = BonePosition();
				bn.rotation = keyFrame.Rotation;
				bn.translation = keyFrame.Translation;
				kf.Position = bn;
				kf.Time = keyFrame.Time;
				track.Positions.push_back(kf);

				if(kf.Time > fMaxTime) {
					fMaxTime = kf.Time;
				}
			}
			animation->animation_tracks.push_back(track);
			animation->duration = fMaxTime;
		}
	}
}

void CRenderer::QueueParticle(ParticleEmitter* pParticleEmitter) {
	if(pParticleEmitter->particles.empty()) {
		// empty particle?
		Logger::FormatMsg("Attempting to render empty particle");
		return;
	}

	
	std::vector<ParticleShaderVertexInstance_t> instances;

	std::sort(pParticleEmitter->particles.begin(), pParticleEmitter->particles.end(), [this, pParticleEmitter](Particle& a, Particle& b) {
		Vector3 aVec = a.position + pParticleEmitter->position;
		aVec.y = 0;
		Vector3 bVec = b.position + pParticleEmitter->position;
		bVec.y = 0;
		return (m_camera.position - a.position).Length() > (m_camera.position - b.position).Length();
	});

	for (const Particle& particle : pParticleEmitter->particles) {
		ParticleShaderVertexInstance_t p;
		p.instance_position[0] = particle.position.x;
		p.instance_position[1] = particle.position.y;
		p.instance_position[2] = particle.position.z;
		instances.push_back(p);
	}

	if(pParticleEmitter->instance_buffer_ == INVALID_HANDLE) {
		pParticleEmitter->instance_buffer_ = m_pGraphicsEngine->CreateInstanceBuffer(instances.data(), instances.size(), sizeof(ParticleShaderVertexInstance_t) * instances.size());
	} else {
		m_pGraphicsEngine->UpdateBuffer(pParticleEmitter->instance_buffer_, (void*) instances.data(), sizeof(ParticleShaderVertexInstance_t) * instances.size());
	}

	// actually render the particle
	RenderCommand_t cmd{};
	cmd.eType = ERenderCommandType::PARTICLE_SYSTEM;
	cmd.uInstanceCount = pParticleEmitter->particle_count;
	cmd.hInstanceBuffer = pParticleEmitter->instance_buffer_;
	cmd.hVertexBuffer = m_hParticleVertexBuffer;
	cmd.hTexture = m_pAssetManager->LoadTexture(pParticleEmitter->texture_name_);
	cmd.vec3Scale = Vector3(pParticleEmitter->particle_scale.x, pParticleEmitter->particle_scale.y, pParticleEmitter->particle_scale.z);
	cmd.vec3Position = pParticleEmitter->position;

	Submit(cmd);
}

void CRenderer::Render(CClientGameState* pGameState, float frac) {
	for(auto& [idUnit, rend] : pGameState->GetAllRenderable()) {
			
		HModel hModel = m_pAssetManager->LoadModel(rend.strRenderable);
		ModelAsset_t& modelAsset = m_pAssetManager->GetModel(hModel);

		if(modelAsset.pModel == nullptr) {
			UploadModelToGPU(modelAsset);
		}
		
		for(const auto& meshPair : modelAsset.pModel->Meshes) {
			Mesh* mesh = meshPair.second;

			if(mesh == nullptr) {
				continue;
			}

			RenderCommand_t cmd {
				.eType = ERenderCommandType::SKINNED_MESH,
				.worldMatrix = {},
				.hModel = hModel,
				.vecBones = {},
			};
	
			if(mesh->MaterialIndex != -1 && modelAsset.pModel->Materials.size() > mesh->MaterialIndex) {
				cmd.hTexture = modelAsset.pModel->Materials.at(mesh->MaterialIndex)->hTexture;
			}

			cmd.hVertexBuffer = mesh->VertexBuffer;
			cmd.hIndexBuffer = mesh->IndexBuffer;
			cmd.uIndexCount = mesh->IndexCount;
			
			if(TransformComponent_t* pTransform = pGameState->GetTransform(idUnit)) {
				float l = (pTransform->vec3Position - pTransform->vec3PrevPosition).Length();
				float dl = l * frac;
				cmd.vec3Position = pTransform->vec3PrevPosition + (pTransform->vec3Position - pTransform->vec3PrevPosition).ScaleToLength(dl);
				cmd.vec3Rotation = pTransform->vec3Rotation;
			}
			cmd.vec3Scale = Vector3(1, 1, 1);

			if(AnimationComponent_t* pAnim = pGameState->GetAnimation(idUnit)) {
				for(int i = 0; i < 256; i++) {
					cmd.vecBones[i] = pAnim->vecBones[i];
				}
			}

			Submit(cmd);
		}
	}

	for(auto& [id, particle] : pGameState->GetAllParticle()) {
		for(const ParticleEffect* pParticleEffect : particle.vecEffects) {
			for(ParticleEmitter* pParticleEmitter : pParticleEffect->emitters_) {
				QueueParticle(pParticleEmitter);
			}
		}
	}
}