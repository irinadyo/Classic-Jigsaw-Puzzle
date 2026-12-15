////////////////////////////////////////////////////////////////////////////////
//
// Button.h: contains CButton class for simple buttons with an icon and/or text.
//

#pragma once

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <functional>
#include <string>

// CButton class provides a button with an icon and/or text. Both icon and 
//   text can be absent.
class CButton
{
public:
	CButton(SDL_Renderer *renderer, SDL_FRect &rect, TTF_Font *font, 
		const char *label, std::function<void()> onClick = nullptr, 
		const char *iconPath = nullptr);

	// Copy constructor and copy assignment operator:
	CButton(const CButton&);
	CButton& operator = (const CButton&);

	// Move constructor and move assignment operator:
	CButton(CButton&&);
	CButton& operator = (CButton&&);

	~CButton();

	void HandleEvent(const SDL_Event& event);
	void DrawButton() const;

protected:
	SDL_Renderer *m_Renderer;

	SDL_FRect m_Rect;
	// Background colors:
	SDL_Color m_NormalColor = { 98, 0, 225, 255 };
	SDL_Color m_HoverColor = { 118, 0, 245, 255 };
	SDL_Color m_PressColor = { 128, 128, 255, 255 };
	// The text color is white, it is used only in the constructor to create 
	//   a texture.

	std::function<void()> m_OnClick;

	SDL_Texture* m_TextTexture;
	float m_TextW;
	float m_TextH;

	// The icon texture uses the original size of an image
	SDL_Texture* m_IconTexture;

	bool m_IsHovered;
	bool m_IsPressed;
};