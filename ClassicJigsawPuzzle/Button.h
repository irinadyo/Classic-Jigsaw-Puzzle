////////////////////////////////////////////////////////////////////////////////
//
// Button.h: contains classes for simple buttons with an icon and/or text and 
//   for a radio button template.
//

#pragma once

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <functional>
#include <string>
#include <vector>

////////////////////////////////////////////////////////////////////////////////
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

	virtual ~CButton();

	virtual void HandleEvent(const SDL_Event& event);
	void DrawButton() const;

protected:
	// Gets background color for the button depending on its state
	virtual SDL_Color GetCurrBkgColor() const;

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

// CButton
////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////
// CRadioButton class template provides a radio button connected to an external 
//   variable of T type. CRadioButton looks like a CButton object, but with 
//   different background colors.
// A radio button is highlighted if its internal value matches an external 
//   variable. When the radio button is pressed, the external variable is 
//   updated to the button's internal value; additionally, a function specified 
//   by the m_OnClick parameter may be invoked (if not nullptr).

template <typename T>
class CRadioButton : public CButton
{
public:
	CRadioButton(SDL_Renderer *renderer, SDL_FRect &rect, TTF_Font *font, 
		const char *label, T *targetVar, T value, 
		std::function<void()> onClick = nullptr, 
		const char *iconPath = nullptr)
		:
		CButton(renderer, rect, font, label, onClick, iconPath),
		m_TargetVar(targetVar),
		m_Value(value)
	{}

	virtual ~CRadioButton() = default;

	void HandleEvent(const SDL_Event& event) override;

private:
	// Gets background color for the button depending on its state
	SDL_Color GetCurrBkgColor() const override;

	T *m_TargetVar;	// a pointer to an external variable
	T m_Value;	// a value permanently linked to this button

	// Background colors for radio button:
	SDL_Color m_NormalColor = { 68, 0, 0, 255 };
	SDL_Color m_HoverColor = { 118, 0, 0, 255 };
	SDL_Color m_PressColor = { 148, 0, 0, 255 };
};

template <typename T>
void CRadioButton<T>::HandleEvent(const SDL_Event& event)
{
	if (event.type == SDL_EVENT_MOUSE_MOTION)
	{
		SDL_FPoint mousePos = { event.motion.x, event.motion.y };
		m_IsHovered = SDL_PointInRectFloat(&mousePos, &m_Rect);
	}
	else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN 
		&& event.button.button == SDL_BUTTON_LEFT)
	{
		if (m_IsHovered)
			m_IsPressed = true;
	}
	else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP 
		&& event.button.button == SDL_BUTTON_LEFT)
	{
		if (m_IsPressed && m_IsHovered)
		{
			if (m_TargetVar)
				*m_TargetVar = m_Value;
			if (m_OnClick)
				m_OnClick();
		}
		m_IsPressed = false;
	}
}

template <typename T>
SDL_Color CRadioButton<T>::GetCurrBkgColor() const
{
	const bool isSelected = m_TargetVar != nullptr && *m_TargetVar == m_Value;
	return (isSelected)? m_PressColor : (m_IsHovered)? 
		m_HoverColor : m_NormalColor;
}

// CRadioButton
////////////////////////////////////////////////////////////////////////////////