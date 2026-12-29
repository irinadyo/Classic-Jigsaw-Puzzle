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
#include "Button.h"

////////////////////////////////////////////////////////////////////////////////
// CSelectPictureScreen class provides a screen where the user selects a 
//   picture that will be assembled during the game.

class CSelectPictureScreen : public CBasicScreen
{
public:
	CSelectPictureScreen(SDL_Renderer* renderer, int allPlayAreaW, 
		int allPlayAreaH);
	~CSelectPictureScreen();

	// Creates pictures from all image files that are in the folder
	void CreatePics(const std::string &folderPath);

	void OnMouseLBtnDown(float x, float y) override;
	void OnMouseMove(float x, float y) override {}
	void OnMouseLBtnUp() override {}

	void HandleEventForButtons(const SDL_Event& event) override;

	// Gets the file path of the picture selected by the user.
	// If the user has not selected anything, it returns an empty string.
	std::string GetFilePathOfPicSelected();

	void UndoSelection() { m_IndexOfSelectedPic = -1; }

	void CheckAndUpdateGameState() override;

	void DrawScreen() const override;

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

	// If this parameter > 0, it is used as a fixed number of columns when 
	//   pictures are drawn as a grid at the center of the window. 
	// Otherwise pictures are drawn row by row from the top left corner 
	//   without a strict grid structure.
	const int c_FixedNumOfCols = 4;
	// SDL textures for pictures are created with this width to avoid 
	//   white dots from overly rapid downscaling. This width is not necessary 
	//   equal to their width during rendering, but is quite close to it.
	const int c_ThumbWidth = 200;

	std::vector<CButton> m_Buttons;
};

// CSelectPictureScreen
////////////////////////////////////////////////////////////////////////////////