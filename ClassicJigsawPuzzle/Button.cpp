////////////////////////////////////////////////////////////////////////////////
//
// Button.cpp: implementation of CButton class
//

#include "Button.h"

#include <SDL3_image/SDL_image.h>

////////////////////////////////////////////////////////////////////////////////
// Helpers:

SDL_Texture* CopyTexture(SDL_Renderer* renderer, SDL_Texture* src)
{
	if (!renderer || !src)
		return nullptr;

	float w = 0.0f, h = 0.0f;
	if (!SDL_GetTextureSize(src, &w, &h))
		return nullptr;

	SDL_PropertiesID props = SDL_GetTextureProperties(src);
	SDL_PixelFormat format = static_cast<SDL_PixelFormat>(
		SDL_GetNumberProperty(props, SDL_PROP_TEXTURE_FORMAT_NUMBER, 
			SDL_PIXELFORMAT_RGBA8888));

	SDL_Texture* dst = SDL_CreateTexture(renderer, format, 
		SDL_TEXTUREACCESS_TARGET, 
		static_cast<int>(w), static_cast<int>(h));
	if (!dst)
		return nullptr;

	SDL_Texture* prevTarget = SDL_GetRenderTarget(renderer);
	SDL_BlendMode prevBlend = SDL_BLENDMODE_NONE;
	SDL_GetTextureBlendMode(src, &prevBlend);

	SDL_SetTextureBlendMode(src, SDL_BLENDMODE_NONE);
	SDL_SetRenderTarget(renderer, dst);
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
	SDL_RenderClear(renderer);
	SDL_RenderTexture(renderer, src, nullptr, nullptr);

	SDL_SetRenderTarget(renderer, prevTarget);
	SDL_SetTextureBlendMode(src, prevBlend);
	SDL_SetTextureBlendMode(dst, prevBlend);

	return dst;
}

SDL_Texture* LoadIconAsWhite(SDL_Renderer* renderer, const char* path)
{
	SDL_Surface* rawSurface = IMG_Load(path);
	if (!rawSurface)
		return nullptr;

	// Converting to a single, predictable format (RGBA8888):
	SDL_Surface* surface = SDL_ConvertSurface(rawSurface, 
		SDL_PIXELFORMAT_RGBA8888);
	SDL_DestroySurface(rawSurface);

	if (!surface)
		return nullptr;

	if (SDL_LockSurface(surface))
	{
		Uint32* pixels = static_cast<Uint32*>(surface->pixels);
		// pitch is the length of a row in bytes; we divide it by 4 (the size 
		//   of a Uint32) to account for alignment:
		int pitchInPixels = surface->pitch / 4;

		for (int y = 0; y < surface->h; ++y)
		{
			for (int x = 0; x < surface->w; ++x)
			{
				Uint32 pixel = pixels[y * pitchInPixels + x];
				Uint8 r, g, b, a;

				// Extracting color components:
				SDL_GetRGBA(pixel, SDL_GetPixelFormatDetails(surface->format), 
					nullptr, &r, &g, &b, &a);

				// We turn visible pixels white, while preserving the original 
				//   transparency (edge smoothing):
				if (a > 0)
				{
					pixels[y * pitchInPixels + x] = SDL_MapRGBA(
						SDL_GetPixelFormatDetails(surface->format), nullptr, 
						255, 255, 255, a);
				}
			}
		}
		SDL_UnlockSurface(surface);
	}

	// Creating a texture from a modified surface:
	SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
	SDL_DestroySurface(surface);

	return texture;
}

// Helpers
////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////
// CButton

CButton::CButton(SDL_Renderer *renderer, SDL_FRect &rect, TTF_Font *font, 
	const char *label, std::function<void()> onClick, const char* iconPath)
	:
	m_Renderer(renderer),
	m_Rect(rect),
	m_OnClick(onClick),
	m_TextTexture(nullptr),
	m_IconTexture(nullptr),
	m_TextW(0),
	m_TextH(0),
	m_IsHovered(false),
	m_IsPressed(false)
{
	if (m_Renderer == nullptr)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"Error in %s: renderer == nullptr", __func__);
	}
	if (label && font)
	{
		const SDL_Color textColor = { 255, 255, 255, 255 };
		// The text length 0 means up to the null terminator
		SDL_Surface* surface = TTF_RenderText_Blended(font, label, 0, 
			textColor);
		if (surface)
		{
			m_TextTexture = SDL_CreateTextureFromSurface(m_Renderer, surface);
			m_TextW = static_cast<float>(surface->w);
			m_TextH = static_cast<float>(surface->h);
			SDL_DestroySurface(surface);
		}
	}

	if (iconPath)
	{
		m_IconTexture = LoadIconAsWhite(renderer, iconPath);
	}

}

CButton::CButton(const CButton& other)
{
	m_Renderer = other.m_Renderer;
	m_Rect = other.m_Rect;
	m_OnClick = other.m_OnClick;
	m_TextW = other.m_TextW;
	m_TextH = other.m_TextH;
	m_IsHovered = other.m_IsHovered;
	m_IsPressed = other.m_IsPressed;

	m_TextTexture = CopyTexture(m_Renderer, other.m_TextTexture);
	m_IconTexture = CopyTexture(m_Renderer, other.m_IconTexture);
}

CButton& CButton::operator = (const CButton& other)
{
	if (this == &other)
		return *this;

	m_Renderer = other.m_Renderer;
	m_Rect = other.m_Rect;
	m_OnClick = other.m_OnClick;
	m_TextW = other.m_TextW;
	m_TextH = other.m_TextH;
	m_IsHovered = other.m_IsHovered;
	m_IsPressed = other.m_IsPressed;

	m_TextTexture = CopyTexture(m_Renderer, other.m_TextTexture);
	m_IconTexture = CopyTexture(m_Renderer, other.m_IconTexture);

	return *this;
}

CButton::CButton(CButton&& other)
{
	m_Renderer = other.m_Renderer;
	m_Rect = other.m_Rect;
	m_OnClick = other.m_OnClick;
	m_TextW = other.m_TextW;
	m_TextH = other.m_TextH;
	m_IsHovered = other.m_IsHovered;
	m_IsPressed = other.m_IsPressed;

	m_TextTexture = other.m_TextTexture;
	other.m_TextTexture = nullptr;
	m_IconTexture = other.m_IconTexture;
	other.m_IconTexture = nullptr;
}

CButton& CButton::operator = (CButton&& other)
{
	m_Renderer = other.m_Renderer;
	m_Rect = other.m_Rect;
	m_OnClick = other.m_OnClick;
	m_TextW = other.m_TextW;
	m_TextH = other.m_TextH;
	m_IsHovered = other.m_IsHovered;
	m_IsPressed = other.m_IsPressed;

	m_TextTexture = other.m_TextTexture;
	other.m_TextTexture = nullptr;
	m_IconTexture = other.m_IconTexture;
	other.m_IconTexture = nullptr;

	return *this;
}

CButton::~CButton()
{
	if (m_TextTexture != nullptr)
		SDL_DestroyTexture(m_TextTexture);
	if (m_IconTexture != nullptr)
		SDL_DestroyTexture(m_IconTexture);
}

void CButton::HandleEvent(const SDL_Event& event)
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
		if (m_IsPressed && m_IsHovered && m_OnClick)
		{
			m_OnClick();
		}
		m_IsPressed = false;
	}
}

SDL_Color CButton::GetCurrBkgColor() const
{
	return (m_IsPressed)? m_PressColor : (m_IsHovered)? 
		m_HoverColor : m_NormalColor;
}

void CButton::DrawButton() const
{
	const SDL_Color currColor = GetCurrBkgColor();

	SDL_SetRenderDrawColor(m_Renderer, currColor.r, currColor.g, currColor.b, 
		currColor.a);
	SDL_RenderFillRect(m_Renderer, &m_Rect);

	// Drawing the border:
	SDL_SetRenderDrawColor(m_Renderer, 180, 180, 180, 255);
	SDL_RenderRect(m_Renderer, &m_Rect);

	// Placing icon and text at the center:
	const float padding = (m_IconTexture && m_TextTexture)? 10.0f : 0.0f;
	const float totalContentWidth = ((m_IconTexture)? m_IconTexture->w : 0.0f) 
		+ padding + ((m_TextTexture)? m_TextW : 0.0f);
	float startX = m_Rect.x + (m_Rect.w - totalContentWidth) / 2.0f;

	if (m_IconTexture)
	{
		const SDL_FRect iconRect = {
			startX, 
			m_Rect.y + (m_Rect.h - m_IconTexture->h) / 2.0f, 
			static_cast<float>(m_IconTexture->w), 
			static_cast<float>(m_IconTexture->h)
		};
		SDL_RenderTexture(m_Renderer, m_IconTexture, nullptr, &iconRect);
		startX += m_IconTexture->w + padding;
	}

	if (m_TextTexture)
	{
		const SDL_FRect textRect = {
			startX, 
			m_Rect.y + (m_Rect.h - m_TextH) / 2.0f, 
			m_TextW, 
			m_TextH
		};
		SDL_RenderTexture(m_Renderer, m_TextTexture, nullptr, &textRect);
	}
}

// CButton
////////////////////////////////////////////////////////////////////////////////