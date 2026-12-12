////////////////////////////////////////////////////////////////////////////////
//
// Game.cpp: implementation of CGame class 
//

#include "Game.h"

#include "AssemblePictureScreen.h"
#include "BasicScreen.h"
#include "SelectPictureScreen.h"

using namespace std;

CGame& CGame::GetInstance()
{
	static CGame inst;
	return inst;
}

CGame::CGame()
	:
	m_MainWindow(nullptr)
{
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

int CGame::Run()
{
	const int WIN_W = 1280;
	const int WIN_H = 800;
	const int ROWS = 4;
	const int COLS = 4;

	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_Init Error: %s", 
			SDL_GetError());
		return 1;
	}

	m_MainWindow = SDL_CreateWindow("Classic Jigsaw Puzzle", 
		WIN_W, WIN_H, 0);
	SDL_Renderer* renderer = SDL_CreateRenderer(m_MainWindow, nullptr);
	SDL_SetRenderVSync(renderer, 1);

	CSelectPictureScreen selectPictureScreen(renderer, WIN_W, WIN_H);
	selectPictureScreen.CreatePics("img");

	// Creating a screen for assembling picture with a fallback surface 
	//   instead of an image. The image will be replaced later. 
	CAssemblePictureScreen assemblePictureScreen(renderer, WIN_W, WIN_H);

	bool running = true;
	SDL_Event event;

	bool isSelectionNotAssemblimg = true;
	CBasicScreen *pCurrScreen = &selectPictureScreen;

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
				pCurrScreen->OnMouseLBtnDown(
					event.button.x, event.button.y);
			}
			else if (event.type == SDL_EVENT_MOUSE_MOTION)
			{
				pCurrScreen->OnMouseMove(event.motion.x, event.motion.y);
			}
			else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP 
				&& event.button.button == SDL_BUTTON_LEFT)
			{
				pCurrScreen->OnMouseLBtnUp();
				if (isSelectionNotAssemblimg)
				{
					if (!selectPictureScreen.GetFilePathOfPicSelected().empty())
					{
						assemblePictureScreen.SetPicture(
							selectPictureScreen.GetFilePathOfPicSelected());
						assemblePictureScreen.CreatePieces(ROWS, COLS);
						pCurrScreen = &assemblePictureScreen;
						isSelectionNotAssemblimg = false;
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
				if (event.key.key == SDLK_N && !isSelectionNotAssemblimg)
				{
					assemblePictureScreen.OnSwitchingToSelectPictureScreen();
					pCurrScreen = &selectPictureScreen;
					selectPictureScreen.UndoSelection();
					isSelectionNotAssemblimg = true;
				}
			}
		}

		// Rendering:
		pCurrScreen->DrawScreen();

		if (!isSelectionNotAssemblimg)
		{
			if (assemblePictureScreen.IsTimeForSelectPictureScreen())
			{
				assemblePictureScreen.OnSwitchingToSelectPictureScreen();
				pCurrScreen = &selectPictureScreen;
				selectPictureScreen.UndoSelection();
				isSelectionNotAssemblimg = true;
			}
		}
	}

	// Resource cleanup:
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(m_MainWindow);
	SDL_Quit();

	return 0;
}