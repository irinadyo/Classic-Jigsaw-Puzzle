////////////////////////////////////////////////////////////////////////////////
//
// main.cpp: main program cycle
//

#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <iostream>

#include "AssemblePictureScreen.h"
#include "GameElements.h"

using namespace std;

int main(int argc, char* argv[])
{
	const int WIN_W = 1280;
	const int WIN_H = 800;
	const int ROWS = 4;
	const int COLS = 4;

	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		cerr << "SDL_Init Error: " << SDL_GetError() << "\n";
		return 1;
	}

	SDL_Window* window = SDL_CreateWindow("Classic Jigsaw Puzzle", 
		WIN_W, WIN_H, 0);
	SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
	SDL_SetRenderVSync(renderer, 1);

	// Loading an image and converting it to a single RGBA32 format:
	SDL_Surface* loaded = IMG_Load("img/image.jpg");
	if (!loaded)
	{
		loaded = CreateFallbackSurface(640, 480);
	}
	SDL_Surface* sourceSurf = SDL_ConvertSurface(loaded, 
		SDL_PIXELFORMAT_RGBA32);
	SDL_DestroySurface(loaded);

	CAssemblePictureScreen assemblePicturePage(renderer, sourceSurf, WIN_W, 
		WIN_H);
	assemblePicturePage.CreatePieces(ROWS, COLS);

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

			// Left mouse button press (in SDL3, event.button.x/y coordinates 
			//   are float):
			if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN 
				&& event.button.button == SDL_BUTTON_LEFT)
			{
				assemblePicturePage.OnMouseLBtnDown(
					event.button.x, event.button.y);
			}

			// Dragging:
			if (event.type == SDL_EVENT_MOUSE_MOTION)
			{
				assemblePicturePage.OnMouseMove(event.motion.x, event.motion.y);
			}

			// Releasing the mouse button: magnetizing to the board and gluing  
			//   with adjacent neighbors:
			if (event.type == SDL_EVENT_MOUSE_BUTTON_UP 
				&& event.button.button == SDL_BUTTON_LEFT)
			{
				assemblePicturePage.OnMouseLBtnUp();
			}
		}

		// Rendering:
		assemblePicturePage.DrawScreen(window);
	}

	// Resource cleanup:
	SDL_DestroySurface(sourceSurf);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();

	return 0;
}
