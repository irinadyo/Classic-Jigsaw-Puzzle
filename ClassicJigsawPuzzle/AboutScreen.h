////////////////////////////////////////////////////////////////////////////////
//
// AboutScreen.h: contains CAboutScreen class with information about the 
//   program.
//

#pragma once

#include <SDL3/SDL.h>
#include <vector>

#include "BasicScreen.h"
#include "Button.h"

////////////////////////////////////////////////////////////////////////////////
// CAboutScreen class displays information about the program.

class CAboutScreen : public CBasicScreen
{
public:
	CAboutScreen(SDL_Renderer* renderer, int allPlayAreaW, 
		int allPlayAreaH);
	~CAboutScreen();

	void OnMouseLBtnDown(float x, float y) override {}
	void OnMouseMove(float x, float y) override {}
	void OnMouseLBtnUp() override {}

	void HandleEventForButtons(const SDL_Event& event) override;

	void CheckAndUpdateGameState() override {}

	void DrawScreen() const override;

private:
	// Helpers for constructor:
	void CreateText();
	void CreateIcon();
	// Calculates start points for all textures' rects (the texts and the icon).
	// Widths and heights of the rects must be already filled in CreateText() 
	//   method.
	void CalcLayout();
	// Must be called after CalcLayout() to set buttons in right positions
	void CreateButtons();

	const float c_IconSide = 80;	// the icon's size is fixed
	const float c_ButtonW = 200;
	const float c_ButtonH = 40;
	const float c_ButtonMargin = 20;

	SDL_Texture* m_IconTexture;
	SDL_Texture* m_HeaderTexture;
	SDL_Texture* m_PlainTextTexture;	// contains version information
	SDL_Texture* m_LinkTexture;

	SDL_FRect m_IconRect {};
	SDL_FRect m_HeaderRect {};
	SDL_FRect m_PlainTextRect {};
	SDL_FRect m_LinkRect {};

	const char *c_Header = "Classic Jigsaw Puzzle";
	// Version information should be inserted here:
	const char *c_PlainText = "version %s\n""by Irina Domkina\n""web:";
	const char *c_LinkText = 
		"https://github.com/irinadyo/Classic-Jigsaw-Puzzle";

	std::vector<CButton> m_Buttons;
};

// CAboutScreen
////////////////////////////////////////////////////////////////////////////////