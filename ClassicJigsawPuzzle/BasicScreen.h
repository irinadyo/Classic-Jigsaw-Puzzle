////////////////////////////////////////////////////////////////////////////////
//
// BasicScreen.h: contains CBasicScreen class with a basic interface for both 
//   picture selection screen and puzzle assembling screen.
//

#pragma once

#include <SDL3/SDL.h>

////////////////////////////////////////////////////////////////////////////////
// CBasicScreen

class CBasicScreen
{
public:
	CBasicScreen(SDL_Renderer* renderer, int allPlayAreaW, int allPlayAreaH);

	// Deleting all default constructors and assignment operators, because 
	//   derived classes cannot logically be copied or moved:
	CBasicScreen(const CBasicScreen&) = delete;
	CBasicScreen& operator = (const CBasicScreen&) = delete;
	CBasicScreen(CBasicScreen&&) = delete;
	CBasicScreen& operator = (CBasicScreen&&) = delete;

	virtual ~CBasicScreen() = default;

	virtual void OnMouseLBtnDown(float x, float y) = 0;
	virtual void OnMouseMove(float x, float y) = 0;
	virtual void OnMouseLBtnUp() = 0;

	virtual void HandleEventForButtons(const SDL_Event& event) = 0;

	// Should be called during each iteration of the main loop: 
	virtual void CheckAndUpdateGameState() = 0;
	virtual void DrawScreen() const = 0;

protected:
	SDL_Renderer* m_Renderer;
	int m_AllPlayAreaW, m_AllPlayAreaH;

	const SDL_Color c_BackgroundColor{ 24, 24, 37, 255 };
};

// CBasicScreen
////////////////////////////////////////////////////////////////////////////////