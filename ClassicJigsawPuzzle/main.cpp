////////////////////////////////////////////////////////////////////////////////
//
// main.cpp: the entry point to the program
//

#include <SDL3/SDL_main.h>

#include "Game.h"

int main(int argc, char* argv[])
{
	return CGame::GetInstance().Run();
}