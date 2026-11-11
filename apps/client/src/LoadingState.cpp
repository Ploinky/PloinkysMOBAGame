#include <LoadingState.h>

CLoadingState::CLoadingState(IClientStateHandler* pStateHandler, int iWidth, int iHeight, std::string strServerAddress
) : IClientState(pStateHandler, iWidth, iHeight) {
	this->m_strServerAddress = strServerAddress;
	this->m_pAssetManager = pStateHandler->GetAssetManager();
	this->m_pRenderer = pStateHandler->GetRenderer();

	m_bLoadingDone = false;
	m_iLoadStep = 0;
	m_loadingThread = std::thread([this]() {

		Logger::FormatMsg("Loading assets");
#ifndef _DEBUG
		m_pAssetManager->LoadPakFile("Persons/ChessPerson.pak");
		m_pAssetManager->LoadPakFile("Buildings/Tower.pak");
		m_pAssetManager->LoadPakFile("Persons/Minion.pak");
		m_pAssetManager->LoadPakFile("Persons/_Generic.pak");
		m_pAssetManager->LoadPakFile("UI/Buttons/MenuButton.pak");
		m_pAssetManager->LoadPakFile("UI/MoveTo.pak");
		m_pAssetManager->LoadPakFile("Maps/Map1.pak");
		m_pAssetManager->LoadPakFile("Shaders.pak");
		m_pAssetManager->LoadPakFile("Generic.pak");
		m_pAssetManager->LoadPakFile("characters/stormcaller.pak");
		m_pAssetManager->LoadPakFile("data.pak");
		m_pAssetManager->LoadPakFile("items.pak");
		m_pAssetManager->LoadPakFile("shared.pak");
#else
		m_pAssetManager->LoadGLBModel("map1", "assets/maps/map1/map1.glb");
		m_pAssetManager->LoadGLBModel("football_person", "assets/Persons/chess_person/chess_person.glb");
		m_pAssetManager->LoadGLBModel("tower", "assets/Buildings/Tower/tower.glb");
		m_pAssetManager->LoadGLBModel("missile", "assets/Persons/chess_person/missile.glb");
		m_pAssetManager->LoadGLBModel("minion", "assets/Persons/Minion/minion.glb");
		// m_pAssetManager->LoadGLBModel("stormcaller", "assets/characters/stormcaller/stormcaller.glb");
#endif

		Logger::FormatMsg("Loading manifest");
		m_pAssetManager->LoadManifest();
		Logger::FormatMsg("Done loading manifest");

	
		m_iLoadStep++;

		m_pRenderer->LoadResources(m_pAssetManager);

		m_bLoadingDone = true;
	});
}

CLoadingState::~CLoadingState() {
}

void CLoadingState::Update(float dt) {
	if(m_bLoadingDone) {
		m_loadingThread.join();

		if(m_strServerAddress != "") {
			ClientNetworkManager* pServerNetworkManger = new ClientNetworkManager(handler_->GetNetworkEngine());
			NewState(new Lobby(m_strServerAddress, 23119, handler_, windowWidth_, windowHeight_));
		} else {
			handler_->OpenMainMenu();
		}
	}
}

void CLoadingState::Render(CRenderer* pRenderer) {
	pRenderer->RenderText(windowWidth_ / 2 - 50, windowHeight_ / 2 - 50, 100, 100, vecLoadText.at(m_iLoadStep));
}
