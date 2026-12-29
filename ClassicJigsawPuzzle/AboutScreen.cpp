////////////////////////////////////////////////////////////////////////////////
//
// AboutScreen.cpp: implementation of CAboutScreen class 
//

#include "AboutScreen.h"
#include "Game.h"
#include "version.h"

#include <SDL3_image/SDL_image.h>

////////////////////////////////////////////////////////////////////////////////
// CAboutScreen

CAboutScreen::CAboutScreen(SDL_Renderer* renderer, int allPlayAreaW, 
	int allPlayAreaH)
	:
	CBasicScreen(renderer, allPlayAreaW, allPlayAreaH),
	m_IconTexture(nullptr),
	m_HeaderTexture(nullptr),
	m_PlainTextTexture(nullptr),
	m_LinkTexture(nullptr)
{
	// This order of calls should not be changed: 
	CreateIcon();
	CreateText();
	CalcLayout();
	CreateButtons();
}

CAboutScreen::~CAboutScreen()
{
	if (m_IconTexture != nullptr)
		SDL_DestroyTexture(m_IconTexture);
	if (m_HeaderTexture != nullptr)
		SDL_DestroyTexture(m_HeaderTexture);
	if (m_PlainTextTexture != nullptr)
		SDL_DestroyTexture(m_PlainTextTexture);
	if (m_LinkTexture != nullptr)
		SDL_DestroyTexture(m_LinkTexture);
}

void CAboutScreen::CreateText()
{
	TTF_Font *headerFont = CGame::GetInstance().GetHeaderFont();
	TTF_Font *textFont = CGame::GetInstance().GetPlainTextFont();
	TTF_Font *linkFont = CGame::GetInstance().GetLinkFont();

	const SDL_Color headerColor = { 255, 255, 255, 255 };
	const SDL_Color textColor = { 255, 255, 255, 255 };
	const SDL_Color linkColor = { 200, 200, 255, 255 };

	TTF_SetFontWrapAlignment(textFont, TTF_HORIZONTAL_ALIGN_CENTER);
	TTF_SetFontWrapAlignment(headerFont, TTF_HORIZONTAL_ALIGN_CENTER);

	// Link texture, the widest one:
	SDL_Surface* surf = TTF_RenderText_Blended(linkFont, c_LinkText, 0, 
		linkColor);
	if (surf)
	{
		m_LinkTexture = SDL_CreateTextureFromSurface(m_Renderer, surf);
		// At low screen resolution, we reduce the texture area so that it fits:
		const bool isLowResol = (surf->w > m_AllPlayAreaW - 20)? true : false;
		m_LinkRect.w = (isLowResol)? 
			static_cast<float>(m_AllPlayAreaW - 20) 
				: static_cast<float>(surf->w);
		m_LinkRect.h = static_cast<float>(surf->h) * (m_LinkRect.w / surf->w);
		SDL_DestroySurface(surf);
	}
	else
	{
		SDL_Log("TTF_RenderText_Blended failed with the error: %s",
			SDL_GetError());
	}

	// Header texture:
	surf = TTF_RenderText_Blended_Wrapped(headerFont, c_Header, 0, 
		headerColor, static_cast<int>(m_LinkRect.w - c_IconSide));
	if (surf)
	{
		m_HeaderTexture = SDL_CreateTextureFromSurface(m_Renderer, surf);
		m_HeaderRect.w = static_cast<float>(surf->w);
		m_HeaderRect.h = static_cast<float>(surf->h);
		SDL_DestroySurface(surf);
	}
	else
	{
		SDL_Log("TTF_RenderText_Blended failed with the error: %s", 
			SDL_GetError());
	}

	// Plain text texture:
	const std::string textWithVersion = stringf(c_PlainText, APP_VERSION_STR);
	surf = TTF_RenderText_Blended_Wrapped(textFont, textWithVersion.c_str(), 
		0, textColor, static_cast<int>(m_HeaderRect.w));
	if (surf)
	{
		m_PlainTextTexture = SDL_CreateTextureFromSurface(m_Renderer, surf);
		m_PlainTextRect.w = static_cast<float>(surf->w);
		m_PlainTextRect.h = static_cast<float>(surf->h);
		SDL_DestroySurface(surf);
	}
	else
	{
		SDL_Log("TTF_RenderText_Blended failed with the error: %s", 
			SDL_GetError());
	}
}

void CAboutScreen::CreateIcon()
{
	SDL_Surface* iconSurface = IMG_Load("res/icon.ico");
	if (iconSurface)
	{
		m_IconTexture = SDL_CreateTextureFromSurface(m_Renderer, iconSurface);
		m_IconRect.w = m_IconRect.h = c_IconSide;
		if (!m_IconTexture)
		{
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
				"SDL_CreateTextureFromSurface in %s failed with error: %s",
				__func__, SDL_GetError());
		}
		SDL_DestroySurface(iconSurface);
	}
	else
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
			"IMG_Load in %s failed with error: %s", __func__, SDL_GetError());
	}
}

void CAboutScreen::CreateButtons()
{
	TTF_Font *buttonFont = CGame::GetInstance().GetButtonFont();

	float startX = 20;
	float startY = 20;

	SDL_FRect backRect{ startX, startY, c_ButtonW, c_ButtonH };
	m_Buttons.push_back({ m_Renderer, backRect, buttonFont, 
		"Back to pictures", [&]() 
			{ CGame::GetInstance().ShowAboutScreen(false); }, 
		"res/left-arrow.png" });

	startX = m_HeaderRect.x + (m_HeaderRect.w - c_ButtonW) / 2;
	startY = m_LinkRect.y + m_LinkRect.h + 20;
	SDL_FRect webRect{ startX, startY, c_ButtonW, c_ButtonH };
	m_Buttons.push_back({ m_Renderer, webRect, buttonFont, 
		"Go to the website", [&]()
			{ SDL_OpenURL(c_LinkText); } });
}

void CAboutScreen::CalcLayout()
{
	// Widths and heights of the rects are already filled in CreateText().
	const float layoutWidth = m_LinkRect.w;
	const float layoutHeight = m_HeaderRect.h + m_PlainTextRect.h 
		+ m_LinkRect.h + c_ButtonH + c_ButtonMargin;
	m_IconRect.x = (m_AllPlayAreaW - layoutWidth) / 2.f;
	m_IconRect.y = (m_AllPlayAreaH - layoutHeight) / 2.f;
	m_HeaderRect.x = m_IconRect.x + c_IconSide;
	m_HeaderRect.y = m_IconRect.y;
	m_PlainTextRect.x = m_HeaderRect.x;
	m_PlainTextRect.y = m_HeaderRect.y + m_HeaderRect.h;
	m_LinkRect.x = m_IconRect.x;
	m_LinkRect.y = m_PlainTextRect.y + m_PlainTextRect.h;
}

void CAboutScreen::HandleEventForButtons(const SDL_Event& event)
{
	for (auto& button : m_Buttons)
		button.HandleEvent(event);
}

void CAboutScreen::DrawScreen() const
{
	SDL_SetRenderDrawColor(m_Renderer, c_BackgroundColor.r, 
		c_BackgroundColor.g, c_BackgroundColor.b, c_BackgroundColor.a);
	SDL_RenderClear(m_Renderer);

	if (m_IconTexture)
	{
		SDL_FRect bkgRect = { 
			m_IconRect.x - 1,
			m_IconRect.y - 1,
			c_IconSide + 2,
			c_IconSide + 2
		};
		SDL_SetRenderDrawColor(m_Renderer, 48, 0, 175, 255);
		SDL_RenderFillRect(m_Renderer, &bkgRect);
		SDL_SetRenderDrawColor(m_Renderer, 200, 200, 255, 255);
		SDL_RenderRect(m_Renderer, &bkgRect);
		SDL_RenderTexture(m_Renderer, m_IconTexture, nullptr, &m_IconRect);
	}

	if (m_HeaderTexture)
	{	// With a beautiful gradient:
		SDL_FColor topLeftColor = { 1.0f, 1.0f, 1.0f, 1.0f };
		SDL_FColor topRightColor = { 1.0f, 0.5f, 0.5f, 1.0f };
		SDL_FColor bottomLeftColor = { 1.0f, 0.5f, 0.5f, 1.0f };
		SDL_FColor bottomRightColor = { 1.0f, 0.0f, 0.0f, 1.0f };
		SDL_Vertex verts[4] = {
			{ { m_HeaderRect.x, m_HeaderRect.y }, topLeftColor, 
				{ 0.0f, 0.0f } },
			{ { m_HeaderRect.x + m_HeaderRect.w, m_HeaderRect.y }, 
				topRightColor, { 1.0f, 0.0f } },
			{ { m_HeaderRect.x + m_HeaderRect.w, 
				m_HeaderRect.y + m_HeaderRect.h }, 
				bottomRightColor, { 1.0f, 1.0f } },
			{ { m_HeaderRect.x, m_HeaderRect.y + m_HeaderRect.h }, 
				bottomLeftColor, { 0.0f, 1.0f } },
		};
		int indices[6] = { 0, 1, 2, 0, 2, 3 };

		SDL_RenderGeometry(m_Renderer, m_HeaderTexture, verts, 4, indices, 6);
	}
	if (m_PlainTextTexture)
	{
		SDL_RenderTexture(m_Renderer, m_PlainTextTexture, nullptr, 
			&m_PlainTextRect);
	}

	if (m_LinkTexture)
		SDL_RenderTexture(m_Renderer, m_LinkTexture, nullptr, &m_LinkRect);

	for (const auto& button : m_Buttons)
		button.DrawButton();

	SDL_RenderPresent(m_Renderer);
}

// CAboutScreen
////////////////////////////////////////////////////////////////////////////////