////////////////////////////////////////////////////////////////////////////////
//
// SelectPictureScreen.h: contains CSelectPictureScreen class for the screen 
//   where the user selects a picture that will be assembled during the 
//   game.
//

#pragma once

#include <SDL3/SDL.h>
#include <vector>

#include "BasicScreen.h"

class CSelectPictureScreen : public CBasicScreen
{
public:
	CSelectPictureScreen(SDL_Renderer* renderer, int allPlayAreaW, 
		int allPlayAreaH);
	~CSelectPictureScreen();

	void CreatePics(const std::string &folderPath);

	void OnMouseLBtnDown(float x, float y) override;
	void OnMouseMove(float x, float y) override {}
	void OnMouseLBtnUp() override {}

	std::string GetFilePathOfPicSelected();
	void UndoSelection() { m_IndexOfSelectedPic = -1; }

	void DrawScreen(SDL_Window *window) override;

private:
	// Clears SDL textures related to pictures and the vector where they are 
	//   stored
	void ClearPics();
	// Calculates rectangles for pictures on the screen
	void CalcPicsRects();

	std::vector<SDL_Texture*> m_AllPicsTextures;
	std::vector<std::string> m_AllPicsFilePath;
	std::vector<SDL_FRect> m_AllPicsRects;
	int m_IndexOfSelectedPic;
};