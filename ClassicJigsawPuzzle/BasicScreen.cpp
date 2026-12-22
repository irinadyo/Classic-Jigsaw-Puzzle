////////////////////////////////////////////////////////////////////////////////
//
// BasicScreen.cpp: implementation of CBasicScreen class 
//

#include "BasicScreen.h"

using namespace std;

////////////////////////////////////////////////////////////////////////////////
// CBasicScreen

CBasicScreen::CBasicScreen(SDL_Renderer* renderer, int allPlayAreaW, 
	int allPlayAreaH)
	:
	m_Renderer(renderer),
	m_AllPlayAreaW(allPlayAreaW),
	m_AllPlayAreaH(allPlayAreaH)
{
	if (m_Renderer == nullptr)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"Error in %s: renderer == nullptr", __func__);
	}
	if (m_AllPlayAreaW <= 0)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"Error in %s: allPlayAreaW == %d", __func__, m_AllPlayAreaW);
	}
	if (m_AllPlayAreaH <= 0)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"Error in %s: allPlayAreaH == %d", __func__, m_AllPlayAreaH);
	}
}

// CBasicScreen
////////////////////////////////////////////////////////////////////////////////