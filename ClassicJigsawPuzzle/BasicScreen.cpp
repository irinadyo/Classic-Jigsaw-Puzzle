////////////////////////////////////////////////////////////////////////////////
//
// BasicScreen.cpp: implementation of the class CBasicScreen
//

#include "BasicScreen.h"

#include <iostream>

using namespace std;

CBasicScreen::CBasicScreen(SDL_Renderer* renderer, int allPlayAreaW, 
	int allPlayAreaH)
	:
	m_Renderer(renderer),
	m_AllPlayAreaW(allPlayAreaW),
	m_AllPlayAreaH(allPlayAreaH)
{
	if (m_Renderer == nullptr || m_AllPlayAreaW <= 0 || m_AllPlayAreaH <= 0)
	{
		cerr << "Error in " << __func__ << endl;
		if (m_Renderer == nullptr)
			cerr << "m_Renderer = " << m_Renderer << endl;
		if (m_AllPlayAreaW <= 0)
			cerr << "m_AllPlayAreaW = " << m_AllPlayAreaW << endl;
		if (m_AllPlayAreaH <= 0)
			cerr << "m_AllPlayAreaH = " << m_AllPlayAreaH << endl;
	}
}