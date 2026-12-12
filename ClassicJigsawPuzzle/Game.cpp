////////////////////////////////////////////////////////////////////////////////
//
// Game.cpp: implementation of CGame class 
//

#include "Game.h"

using namespace std;

CGame& CGame::GetInstance()
{
	static CGame inst;
	return inst;
}

CGame::CGame()
	:
	m_MainWindow(nullptr),
	m_Renderer(nullptr),
	m_SelectPictureScreen(nullptr),
	m_AssemblePictureScreen(nullptr),
	m_CurrScreen(nullptr)
{
	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		ShowMessageAndLog("SDL_Init Error", SDL_GetError());
		return;
	}

	const int WIN_W = 1280;
	const int WIN_H = 800;

	m_PuzzleRows = 4;
	m_PuzzleCols = 4;

	m_MainWindow = SDL_CreateWindow("Classic Jigsaw Puzzle", 
		WIN_W, WIN_H, 0);
	m_Renderer = SDL_CreateRenderer(m_MainWindow, nullptr);
	SDL_SetRenderVSync(m_Renderer, 1);

	m_SelectPictureScreen = new CSelectPictureScreen(m_Renderer, WIN_W, WIN_H);
	m_SelectPictureScreen->CreatePics("img");

	// Creating a screen for assembling picture with a fallback surface 
	//   instead of an image. The image will be replaced later. 
	m_AssemblePictureScreen = new CAssemblePictureScreen(m_Renderer, WIN_W, 
		WIN_H);

	m_CurrScreen = m_SelectPictureScreen;
	m_IsSelectionNotAssemblimg = true;
}

CGame::~CGame()
{
	if (m_SelectPictureScreen != nullptr)
		delete m_SelectPictureScreen;
	if (m_AssemblePictureScreen != nullptr)
		delete m_AssemblePictureScreen;

	// Resource cleanup:
	SDL_DestroyRenderer(m_Renderer);
	SDL_DestroyWindow(m_MainWindow);
	SDL_Quit();
}

void CGame::SwitchToSelectPictureScreen()
{
	m_AssemblePictureScreen->OnSwitchingToSelectPictureScreen();
	m_CurrScreen = m_SelectPictureScreen;
	m_SelectPictureScreen->UndoSelection();
	m_IsSelectionNotAssemblimg = true;
}

void CGame::SwitchToAssemblePictureScreen()
{
	m_AssemblePictureScreen->SetPicture(
		m_SelectPictureScreen->GetFilePathOfPicSelected());
	m_AssemblePictureScreen->CreatePieces(
		m_PuzzleRows, m_PuzzleCols);
	m_CurrScreen = m_AssemblePictureScreen;
	m_IsSelectionNotAssemblimg = false;
}

int CGame::Run()
{
	// Checking if the video subsystem has been initialized:
	if ((SDL_WasInit(SDL_INIT_VIDEO) & SDL_INIT_VIDEO) == 0)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"Video subsystem initialization failed!");
		return 1;
	}

	if (m_MainWindow == nullptr || m_Renderer == nullptr 
		|| m_SelectPictureScreen == nullptr 
		|| m_AssemblePictureScreen == nullptr)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"Some pointer is null! SDL last error: %s", SDL_GetError());
		return 1;
	}

	bool running = true;
	SDL_Event event;

	while (running)
	{
		while (SDL_PollEvent(&event))
		{
			if (event.type == SDL_EVENT_QUIT)
			{
				running = false;
			}
			else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN 
				&& event.button.button == SDL_BUTTON_LEFT)
			{
				m_CurrScreen->OnMouseLBtnDown(
					event.button.x, event.button.y);
			}
			else if (event.type == SDL_EVENT_MOUSE_MOTION)
			{
				m_CurrScreen->OnMouseMove(event.motion.x, event.motion.y);
			}
			else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP 
				&& event.button.button == SDL_BUTTON_LEFT)
			{
				m_CurrScreen->OnMouseLBtnUp();
				if (m_IsSelectionNotAssemblimg)
				{
					if (!m_SelectPictureScreen->
						GetFilePathOfPicSelected().empty())
					{
						SwitchToAssemblePictureScreen();
					}
				}
			}
			else if (event.type == SDL_EVENT_KEY_DOWN)
			{
				// Ignore auto-repeat if the key is simply held down:
				if (event.key.repeat)
				{
					continue;
				}

				// Now the N key turns on the picture selection screen:
				if (event.key.key == SDLK_N && !m_IsSelectionNotAssemblimg)
				{
					SwitchToSelectPictureScreen();
				}
			}
		}

		// Rendering:
		m_CurrScreen->DrawScreen();

		if (!m_IsSelectionNotAssemblimg)
		{
			if (m_AssemblePictureScreen->IsTimeForSelectPictureScreen())
			{
				SwitchToSelectPictureScreen();
			}
		}
	}
	return 0;
}

void CGame::ShowMessage(const string &title, const string &message,
	SDL_MessageBoxFlags flags)
{
	SDL_ShowSimpleMessageBox(flags, title.c_str(), message.c_str(), 
		m_MainWindow);
}

void CGame::ShowMessageAndLog(const std::string &title, 
	const std::string &message, SDL_MessageBoxFlags flags)
{
	ShowMessage(title, message, flags);
	if (flags & SDL_MESSAGEBOX_ERROR)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, message.c_str());
	}
	else if (flags & SDL_MESSAGEBOX_WARNING)
	{
		SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, message.c_str());
	}
	else
	{
		SDL_LogInfo(SDL_LOG_CATEGORY_APPLICATION, message.c_str());
	}
}