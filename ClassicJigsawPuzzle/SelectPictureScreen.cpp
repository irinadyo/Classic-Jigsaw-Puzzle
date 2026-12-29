////////////////////////////////////////////////////////////////////////////////
//
// SelectPictureScreen.cpp: implementation of CSelectPictureScreen class
//

#include "SelectPictureScreen.h"
#include "Game.h"

#include <experimental/filesystem>
#include <SDL3_image/SDL_image.h>

using namespace std;
namespace fs = experimental::filesystem;

////////////////////////////////////////////////////////////////////////////////
// Helpers:

// Checks if an extension is an image
bool IsImageExtension(const fs::path& ext)
{
	string extStr = ext.string();
	// Convert to lowercase for correct comparison (.JPG -> .jpg)
	transform(extStr.begin(), extStr.end(), extStr.begin(), ::tolower);

	return (extStr == ".jpg" || extStr == ".jpeg" || 
		extStr == ".png" || extStr == ".bmp" || 
		extStr == ".gif" || extStr == ".tiff");
}

// Creates a thumbnail without white dots from overly rapid downscaling
SDL_Texture* CreateSmoothDownscaledTexture(SDL_Renderer* renderer, 
	SDL_Surface* source, int targetW, int targetH)
{
	if (!source || targetW <= 0 || targetH <= 0)
	{
		return nullptr;
	}

	// Working with a copy in 32-bit RGBA format:
	SDL_Surface* current = SDL_ConvertSurface(source, SDL_PIXELFORMAT_RGBA32);
	if (!current)
	{
		return nullptr;
	}

	// Removing hidden white color in transparent pixels (in sRGB space)
	SDL_PremultiplySurfaceAlpha(current, false);

	// Reducing in steps, by no more than a factor of 2 per iteration:
	while (current->w / 2 >= targetW && current->h / 2 >= targetH)
	{
		int nextW = current->w / 2;
		int nextH = current->h / 2;
		SDL_Surface* step = SDL_ScaleSurface(current, nextW, nextH, 
			SDL_SCALEMODE_LINEAR);
		SDL_DestroySurface(current);
		if (!step)
		{
			return nullptr;
		}
		current = step;
	}

	// Final finishing to exact size:
	if (current->w != targetW || current->h != targetH)
	{
		SDL_Surface* finalSurf = SDL_ScaleSurface(current, targetW, targetH, 
			SDL_SCALEMODE_LINEAR);
		SDL_DestroySurface(current);
		if (!finalSurf)
		{
			return nullptr;
		}
		current = finalSurf;
	}

	SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, current);
	SDL_DestroySurface(current);
	if (!tex)
	{
		return nullptr;
	}

	SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_LINEAR);
	SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
	return tex;
}

// Helpers
////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////
// CSelectPictureScreen

CSelectPictureScreen::CSelectPictureScreen(
	SDL_Renderer* renderer, int allPlayAreaW, int allPlayAreaH)
	:
	CBasicScreen(renderer, allPlayAreaW, allPlayAreaH),
	m_IndexOfSelectedPic(-1)
{
	TTF_Font *buttonFont = CGame::GetInstance().GetButtonFont();

	const float margin = 20;
	const float buttonW = 60;
	const float buttonH = 45;
	const float startX = m_AllPlayAreaW - buttonW - margin - 1;
	const float startY = margin;

	SDL_FRect switchRect{ startX, startY, buttonW, buttonH };
	m_Buttons.push_back({ m_Renderer, switchRect, buttonFont,
		nullptr, [&]()
	{ CGame::GetInstance().ShowAboutScreen(true); }, "res/info.png" });
}

CSelectPictureScreen::~CSelectPictureScreen()
{
	ClearPics();
}

void CSelectPictureScreen::HandleEventForButtons(const SDL_Event& event)
{
	for (auto& button : m_Buttons)
		button.HandleEvent(event);
}

void CSelectPictureScreen::CreatePics(const std::string &folderPath)
{
	// We destroy previous pictures if they exist
	ClearPics();
	m_AllPicsFilePath.clear();

	if (fs::exists(folderPath) && fs::is_directory(folderPath))
	{
		for (const auto& entry : fs::directory_iterator(folderPath))
		{
			if (fs::is_regular_file(entry.status()))
			{
				if (IsImageExtension(entry.path().extension()))
				{
					SDL_Surface* surf = IMG_Load(entry.path().string().c_str());
					if (surf)
					{
						const float proportion = 
							static_cast<float>(c_ThumbWidth) / surf->w;
						const int thumbHeight = static_cast<int>(
							surf->h * proportion);
						SDL_Texture *tex = CreateSmoothDownscaledTexture(
							m_Renderer, surf, c_ThumbWidth, thumbHeight);
						if (tex)
						{
							m_AllPicsTextures.push_back(tex);
							m_AllPicsFilePath.push_back(entry.path().string());
						}
						else
						{
							SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
								"CreateSmoothDownscaledTexture failed with error: %s", 
								SDL_GetError());
						}
						SDL_DestroySurface(surf);
					}
					else
					{
						CGame::GetInstance().ShowMessageAndLog("Error", 
							stringf("Failed to load image from %s", 
								entry.path().c_str()));
					}
				}
			}
		}
	}
	else
	{
		CGame::GetInstance().ShowMessageAndLog("Error", 
			stringf("Directory %s not found!", 
				folderPath.c_str()));
	}

	if (m_AllPicsTextures.size() == 0)
	{
		CGame::GetInstance().ShowMessageAndLog("Error", 
			stringf("No image files in %s!", 
				folderPath.c_str()));
	}
	CalcPicsRects();
}

void CSelectPictureScreen::ClearPics()
{
	if (m_AllPicsTextures.size() == 0)
		return;

	for (auto& p : m_AllPicsTextures)
	{
		SDL_DestroyTexture(p);
	}
	m_AllPicsTextures.clear();
}

void CSelectPictureScreen::CalcPicsRects()
{
	m_AllPicsRects.clear();

	// Grid (tile) parameters:
	const float tileSize = (m_AllPlayAreaH < 700)? 
		120.0f : 180.0f;	// same for width and height
	const float padding = 16.0f;   // margin between tiles

	// The number of columns:
	const int cols = (c_FixedNumOfCols > 0)? c_FixedNumOfCols 
		: std::max(1, static_cast<int>((m_AllPlayAreaW - padding) 
			/ (tileSize + padding)));

	// gridWidth, gridHeight, fixedRows are only used if c_FixedNumOfCols > 0:
	const int fixedRows = m_AllPicsTextures.size() / c_FixedNumOfCols 
		+ ((m_AllPicsTextures.size() % c_FixedNumOfCols)? 1 : 0);
	const int gridWidth = (c_FixedNumOfCols > 0)? 
		static_cast<int>(tileSize) * c_FixedNumOfCols 
			+ static_cast<int>(padding) * (c_FixedNumOfCols + 1) : 0;
	const int gridHeight = (c_FixedNumOfCols > 0)? 
		fixedRows * static_cast<int>(tileSize) + (fixedRows + 1) 
		* static_cast<int>(padding) : 0;

	const int startX = (c_FixedNumOfCols > 0)? 
		(m_AllPlayAreaW - gridWidth) / 2 : 0;
	const int startY = (c_FixedNumOfCols > 0)? 
		(m_AllPlayAreaH - gridHeight) / 2 : 0;

	// Calculating rects for cells backgrounds to show textures as a grid:
	for (size_t i = 0; i < m_AllPicsTextures.size(); ++i)
	{
		int row = static_cast<int>(i) / cols;
		int col = static_cast<int>(i) % cols;

		float cellX = startX + padding + col * (tileSize + padding);
		float cellY = startY + padding + row * (tileSize + padding);

		// Rects for cells backgrounds:
		SDL_FRect cellRect = { cellX, cellY, tileSize, tileSize };
		m_AllPicsRects.push_back(cellRect);
	}

}

void CSelectPictureScreen::OnMouseLBtnDown(float x, float y)
{
	const SDL_FPoint p{ x, y };
	for (size_t i = 0; i < m_AllPicsRects.size(); i++)
	{
		if (SDL_PointInRectFloat(&p, &m_AllPicsRects[i]))
		{
			m_IndexOfSelectedPic = i;
			break;
		}
	}
}

string CSelectPictureScreen::GetFilePathOfPicSelected()
{
	if (m_IndexOfSelectedPic >= 0 
		&& static_cast<size_t>(m_IndexOfSelectedPic) < m_AllPicsFilePath.size())
	{
		return m_AllPicsFilePath[m_IndexOfSelectedPic];
	}
	return {};
}

void CSelectPictureScreen::CheckAndUpdateGameState()
{
	if (!GetFilePathOfPicSelected().empty())
	{
		CGame::GetInstance().SwitchToAssemblePictureScreen();
	}
}

void CSelectPictureScreen::DrawScreen() const
{
	SDL_SetRenderDrawColor(m_Renderer, c_BackgroundColor.r, 
		c_BackgroundColor.g, c_BackgroundColor.b, c_BackgroundColor.a);
	SDL_RenderClear(m_Renderer);

	// Rendering textures as a grid while maintaining aspect ratio:
	for (size_t i = 0; i < m_AllPicsTextures.size(); ++i) 
	{
		// Draw a cell's background:
		if (m_IndexOfSelectedPic == i)
			SDL_SetRenderDrawColor(m_Renderer, 50, 80, 155, 255);
		else
			SDL_SetRenderDrawColor(m_Renderer, 45, 45, 52, 255);

		SDL_RenderFillRect(m_Renderer, &m_AllPicsRects[i]);

		// Getting the original dimensions of the texture in SDL3:
		float texW = 0.0f, texH = 0.0f;
		SDL_GetTextureSize(m_AllPicsTextures[i], &texW, &texH);

		// Fitting the image into the square without distorting the proportions:
		float scale = min(m_AllPicsRects[i].w / texW, 
			m_AllPicsRects[i].h / texH);
		float dstW = texW * scale;
		float dstH = texH * scale;

		SDL_FRect dstRect = {
			m_AllPicsRects[i].x + (m_AllPicsRects[i].w - dstW) * 0.5f, 
			m_AllPicsRects[i].y + (m_AllPicsRects[i].h - dstH) * 0.5f, 
			dstW, 
			dstH
		};

		// The selected picture becomes slightly blue:
		if (m_IndexOfSelectedPic == i)
			SDL_SetTextureColorMod(m_AllPicsTextures[i], 150, 180, 255);

		SDL_RenderTexture(m_Renderer, m_AllPicsTextures[i], nullptr, &dstRect);

		// Setting back the original colors of the picture:
		if (m_IndexOfSelectedPic == i)
			SDL_SetTextureColorMod(m_AllPicsTextures[i], 255, 255, 255);
	}

	for (const auto& button : m_Buttons)
		button.DrawButton();

	SDL_RenderPresent(m_Renderer);
}

// CSelectPictureScreen
////////////////////////////////////////////////////////////////////////////////