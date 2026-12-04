////////////////////////////////////////////////////////////////////////////////
//
// AssemblePictureScreen.h: contains class CAssemblePictureScreen for the 
//   screen where a picture from puzzles is assembled.
//

#pragma once

#include <SDL3/SDL.h>
#include <set>
#include <vector>

#include "GameElements.h"

// Class CAssemblePictureScreen prepares puzzles (pieces) from a picture, 
//   draws them and processes mouse events related to moving puzzles.
class CAssemblePictureScreen
{
public:
	CAssemblePictureScreen(SDL_Renderer* renderer, SDL_Surface* surf, 
		int allPlayAreaW, int allPlayAreaH);
	~CAssemblePictureScreen();

	void CreatePieces(int rows, int cols);

	void OnMouseLBtnDown(float x, float y);
	void OnMouseMove(float x, float y);
	void OnMouseLBtnUp();

	void DrawScreen(SDL_Window *window);

private:
	SDL_Renderer* m_Renderer;
	SDL_Surface* m_WholePictureSurf;
	int m_AllPlayAreaW, m_AllPlayAreaH;
	float m_WholePictureW, m_WholePictureH;
	std::vector<Piece> m_Pieces;
	float m_PieceW, m_PieceH;
	// The origin of the board where puzzles are magnetized to form a picture
	PointF m_BoardOrigin;

	std::set<int> m_MagnetizedGroupIds;
	int m_DraggedGroup;
	bool m_IsVictory;
};