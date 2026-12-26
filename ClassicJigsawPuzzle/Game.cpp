////////////////////////////////////////////////////////////////////////////////
//
// Game.cpp: implementation of CGame class 
//

#include "Game.h"

using namespace std;

////////////////////////////////////////////////////////////////////////////////
// CGame

CGame& CGame::GetInstance()
{
	static CGame inst;
	return inst;
}

CGame::CGame()
	:
	m_MainWindow(nullptr),
	m_Renderer(nullptr),
	m_AboutScreen(nullptr),
	m_SelectPictureScreen(nullptr),
	m_AssemblePictureScreen(nullptr),
	m_CurrScreen(nullptr),
	m_ButtonFont(nullptr),
	m_HeaderFont(nullptr),
	m_PlainTextFont(nullptr),
	m_LinkFont(nullptr)
{
	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		ShowMessageAndLog("SDL_Init Error", SDL_GetError());
		return;
	}
	TTF_Init();

	LoadFonts();

	// The window's width and height will be recalculated according to the 
	//   current display resolution:
	int windowW = 700;
	int windowH = 500;

	// Getting the primary display width and height:
	SDL_DisplayID display_id = SDL_GetPrimaryDisplay();
	if (display_id != 0)
	{
		const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(display_id);
		if (mode)
		{
			windowW = mode->w - mode->w / 5;
			windowH = mode->h - mode->h / 5;
		}
		else
		{
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
				"SDL_GetCurrentDisplayMode error: %s", SDL_GetError());
		}
	}
	else
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"SDL_GetPrimaryDisplay error: %s", SDL_GetError());
	}

	m_MainWindow = SDL_CreateWindow("Classic Jigsaw Puzzle", 
		windowW, windowH, 0);
	m_Renderer = SDL_CreateRenderer(m_MainWindow, nullptr);
	SDL_SetRenderVSync(m_Renderer, 1);
}

void CGame::LoadFonts()
{
	m_ButtonFont = TTF_OpenFont("res/ArialNova-Bold.ttf", 20.0f);
	if (!m_ButtonFont)
	{
		SDL_Log("TTF_OpenFont error: %s", SDL_GetError());
	}
	m_HeaderFont = TTF_OpenFont("res/OpenSans-ExtraBold.ttf", 40.0f);
	if (!m_HeaderFont)
	{
		SDL_Log("TTF_OpenFont error: %s", SDL_GetError());
	}
	m_PlainTextFont = TTF_OpenFont("res/OpenSans-Regular.ttf", 20.0f);
	if (!m_PlainTextFont)
	{
		SDL_Log("TTF_OpenFont error: %s", SDL_GetError());
	}
	m_LinkFont = TTF_OpenFont("res/OpenSans-Italic.ttf", 30.0f);
	if (!m_LinkFont)
	{
		SDL_Log("TTF_OpenFont error: %s", SDL_GetError());
	}
}

void CGame::InitScreens()
{
	int windowW, windowH;
	if (!SDL_GetWindowSize(m_MainWindow, &windowW, &windowH))
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"SDL_GetWindowSize failed: %s", SDL_GetError());
	}
	m_SelectPictureScreen = new CSelectPictureScreen(m_Renderer, windowW, 
		windowH);
	m_SelectPictureScreen->CreatePics("img");

	// Creating a screen for assembling picture with a fallback surface 
	//   instead of an image. The image will be replaced later. 
	m_AssemblePictureScreen = new CAssemblePictureScreen(m_Renderer, windowW, 
		windowH);

	m_CurrScreen = m_SelectPictureScreen;
	m_IsSelectionNotAssemblimg = true;

	m_AboutScreen = new CAboutScreen(m_Renderer, windowW, windowH);
}

CGame::~CGame()
{
	if (m_SelectPictureScreen != nullptr)
		delete m_SelectPictureScreen;
	if (m_AssemblePictureScreen != nullptr)
		delete m_AssemblePictureScreen;
	if (m_AboutScreen != nullptr)
		delete m_AboutScreen;

	// Resource cleanup:
	if (m_ButtonFont != nullptr)
		TTF_CloseFont(m_ButtonFont);
	if (m_HeaderFont != nullptr)
		TTF_CloseFont(m_HeaderFont);
	if (m_PlainTextFont != nullptr)
		TTF_CloseFont(m_PlainTextFont);
	if (m_LinkFont != nullptr)
		TTF_CloseFont(m_LinkFont);

	TTF_Quit();
	SDL_DestroyRenderer(m_Renderer);
	SDL_DestroyWindow(m_MainWindow);
	SDL_Quit();
}

void CGame::SwitchToSelectPictureScreen(bool askUserConfirm)
{
	bool doSwitch = true;
	if (askUserConfirm)
	{
		const string title = "Warning";
		const string question = 
			"Are you sure you want to stop working on the puzzle?";
		doSwitch = ShowYesNoDialog(title, question);
	}
	if (doSwitch)
	{
		m_AssemblePictureScreen->OnSwitchingToSelectPictureScreen();
		m_CurrScreen = m_SelectPictureScreen;
		m_SelectPictureScreen->UndoSelection();
		m_IsSelectionNotAssemblimg = true;
	}
}

void CGame::SwitchToAssemblePictureScreen()
{
	m_AssemblePictureScreen->SetPicture(
		m_SelectPictureScreen->GetFilePathOfPicSelected());
	m_CurrScreen = m_AssemblePictureScreen;
	m_IsSelectionNotAssemblimg = false;
}

void CGame::ShowAboutScreen(bool show)
{
	if (show)
		m_CurrScreen = m_AboutScreen;
	else 
		m_CurrScreen = m_SelectPictureScreen;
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

	if (m_MainWindow == nullptr || m_Renderer == nullptr) 
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"The window or renderer is null! SDL last error: %s", 
			SDL_GetError());
		return 1;
	}

	// Initializing the game's screens:
	InitScreens();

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
			else
			{
				// Handle button event if necessary
				m_CurrScreen->HandleEventForButtons(event);
			}

			if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN 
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
					SwitchToSelectPictureScreen(false);
				}
				else if (event.key.key == SDLK_I && !m_IsSelectionNotAssemblimg)
				{
					m_AssemblePictureScreen->ShowWholePicture(
						!m_AssemblePictureScreen->IsWholePictureShown());
				}
			}
		}

		m_CurrScreen->CheckAndUpdateGameState();
		// Rendering:
		m_CurrScreen->DrawScreen();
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

bool CGame::ShowYesNoDialog(const string &title, const string &message)
{
	const SDL_MessageBoxButtonData buttons[] = {
		// Flags, button ID (returned in buttonid), button text:
		{ SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Yes" },
		{ SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "No" }
	};

	const SDL_MessageBoxData messageboxdata = {
		SDL_MESSAGEBOX_WARNING,
		m_MainWindow,
		title.c_str(),
		message.c_str(),
		SDL_arraysize(buttons),
		buttons,
		nullptr // color scheme (nullptr = system default)
	};

	int buttonid = -1;

	// Displaying a modal dialog:
	if (!SDL_ShowMessageBox(&messageboxdata, &buttonid))
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"ShowMessageBox error: %s", SDL_GetError());
		return false;
	}

	// Return true if the user pressed "Yes" (ID == 1)
	return (buttonid == 1);
}

// CGame
////////////////////////////////////////////////////////////////////////////////