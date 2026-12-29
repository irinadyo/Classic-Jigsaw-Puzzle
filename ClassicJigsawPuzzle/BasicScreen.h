////////////////////////////////////////////////////////////////////////////////
//
// BasicScreen.h: contains CBasicScreen class with a basic interface for 
//   different screens in the program (for example, Select Picture Screen or 
//   Assemble Picture Screen).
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

	// These methods should be called for the active screen during each 
	//   iteration of the main loop. They may be empty in derived classes:
	virtual void OnMouseLBtnDown(float x, float y) = 0;
	virtual void OnMouseMove(float x, float y) = 0;
	virtual void OnMouseLBtnUp() = 0;
	virtual void HandleEventForButtons(const SDL_Event& event) = 0;
	virtual void CheckAndUpdateGameState() = 0;
	virtual void DrawScreen() const = 0;

protected:
	// A pointer to a renderer that is created outside this class and its 
	//   derived classes
	SDL_Renderer* m_Renderer;
	int m_AllPlayAreaW, m_AllPlayAreaH;

	// Common background color for derived classes
	const SDL_Color c_BackgroundColor{ 24, 24, 37, 255 };
};

// CBasicScreen
////////////////////////////////////////////////////////////////////////////////