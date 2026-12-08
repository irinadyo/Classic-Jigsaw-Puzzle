////////////////////////////////////////////////////////////////////////////////
//
// AssemblePictureScreen.h: contains CAssemblePictureScreen class for the 
//   screen where a picture from puzzles is assembled.
//

#pragma once

#include <SDL3/SDL.h>
#include <set>
#include <vector>

#include "BasicScreen.h"
#include "Firework.h"
#include "GameElements.h"

//   CAssemblePictureScreen class prepares puzzles (pieces) from a picture, 
//   draws them and processes mouse events related to moving puzzles.
class CAssemblePictureScreen : public CBasicScreen
{
public:
	// A basic constructor used by other constructors. If createFallbackSurf 
	//   == true, creates a backfall surface for the picture. 
	CAssemblePictureScreen(SDL_Renderer* renderer, int allPlayAreaW, 
		int allPlayAreaH, bool createFallbackSurf = true);
	// If surf == nullptr, creates a backfall surface for the picture
	CAssemblePictureScreen(SDL_Renderer* renderer, SDL_Surface* surf, 
		int allPlayAreaW, int allPlayAreaH);
	// If file loading from imgFilePath failed, creates a backfall surface for 
	//   the picture
	CAssemblePictureScreen(SDL_Renderer* renderer, std::string &imgFilePath, 
		int allPlayAreaW, int allPlayAreaH);
	~CAssemblePictureScreen();

	// Clears the previous picture and its tiles, then loads a new picture 
	//   from imgFilePath. If loading failed, creates a backfall surface for 
	//   the picture.
	void SetPicture(std::string &imgFilePath);

	// Creates puzzles from the whole picture
	void CreatePieces(int rows, int cols);

	void OnMouseLBtnDown(float x, float y) override;
	// Processes dragging
	void OnMouseMove(float x, float y) override;
	// Processes releasing the mouse button: magnetizing to the board and 
	//   gluing with adjacent neighbors
	void OnMouseLBtnUp() override;

	void DrawScreen() override;

	void OnSwitchingToSelectPictureScreen();

private:
	// Clears SDL surfaces and textures, resets initial parameters of the game
	void ClearAndResetAll();

	// Helper for other methods. Loads a new picture from imgFilePath. If 
	//   loading failed, creates a backfall surface for the picture.
	void LoadPictureFromFile(std::string &imgFilePath);

	SDL_Surface* m_WholePictureSurf;
	float m_WholePictureW, m_WholePictureH;
	std::vector<Piece> m_Pieces;
	float m_PieceW, m_PieceH;
	// The origin of the board where puzzles are magnetized to form a picture
	PointF m_BoardOrigin;

	std::set<int> m_MagnetizedGroupIds;
	int m_DraggedGroup;
	bool m_IsVictory;

	CFirework m_FireworkForVictory;
};