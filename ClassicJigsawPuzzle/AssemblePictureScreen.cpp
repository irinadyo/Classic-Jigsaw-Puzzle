////////////////////////////////////////////////////////////////////////////////
//
// AssemblePictureScreen.cpp: implementation of CAssemblePictureScreen class 
//

# include "AssemblePictureScreen.h"

#include <SDL3_image/SDL_image.h>
#include <algorithm>
#include <iostream>
#include <random>
#include <set>

using namespace std;

CAssemblePictureScreen::CAssemblePictureScreen(SDL_Renderer* renderer, 
	int allPlayAreaW, int allPlayAreaH, bool createFallbackSurf)
	:
	CBasicScreen(renderer, allPlayAreaW, allPlayAreaH),
	m_IsVictory(false),
	m_DraggedGroup(-1)
{
	if (createFallbackSurf)
	{
		m_WholePictureSurf = CreateFallbackSurface(640, 480);
	}
	m_FireworkForVictory.SetRenderingParameters(renderer, allPlayAreaW, 
		allPlayAreaH);
}

CAssemblePictureScreen::CAssemblePictureScreen(SDL_Renderer* renderer, 
	SDL_Surface* surf, int allPlayAreaW, int allPlayAreaH) 
	:
	CAssemblePictureScreen(renderer, allPlayAreaW, allPlayAreaH, false)
{
	if (surf == nullptr)
	{
		cerr << "Error in " << __func__ << endl;
		cerr << "surf = " << surf << endl;
		m_WholePictureSurf = CreateFallbackSurface(640, 480);
	}
	else
		m_WholePictureSurf = surf;
}

CAssemblePictureScreen::CAssemblePictureScreen(SDL_Renderer* renderer, 
	std::string &imgFilePath, int  allPlayAreaW, int  allPlayAreaH)
	: 
	CAssemblePictureScreen(renderer, allPlayAreaW, allPlayAreaH, false)
{
	LoadPictureFromFile(imgFilePath);
}

void CAssemblePictureScreen::ClearAndResetAll()
{
	for (auto& p : m_Pieces)
	{
		if (p.texture)
			SDL_DestroyTexture(p.texture);
	}
	m_Pieces.clear();
	SDL_DestroySurface(m_WholePictureSurf);
	m_WholePictureSurf = nullptr;

	m_IsVictory = false;
	m_DraggedGroup = -1;
	m_MagnetizedGroupIds.clear();
}

CAssemblePictureScreen::~CAssemblePictureScreen()
{
	ClearAndResetAll();
}

void CAssemblePictureScreen::SetPicture(std::string &imgFilePath)
{
	ClearAndResetAll();
	LoadPictureFromFile(imgFilePath);
}

void CAssemblePictureScreen::LoadPictureFromFile(string &imgFilePath)
{
	if (imgFilePath.empty())
	{
		cerr << "Error in " << __func__ << endl;
		cerr << "imgFilePath is empty!" << endl;
		m_WholePictureSurf = CreateFallbackSurface(640, 480);
		return;
	}
	// Loading an image and converting it to a single RGBA32 format:
	SDL_Surface* loaded = IMG_Load(imgFilePath.c_str());
	if (!loaded)
	{
		cerr << "Image loading failed for " << imgFilePath.c_str() << endl;
		loaded = CreateFallbackSurface(640, 480);
	}
	m_WholePictureSurf = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32);
	SDL_DestroySurface(loaded);
}

void CAssemblePictureScreen::CreatePieces(int rows, int cols)
{
	m_WholePictureW = static_cast<float>(m_WholePictureSurf->w);
	m_WholePictureH = static_cast<float>(m_WholePictureSurf->h);
	m_PieceW = m_WholePictureW / cols;
	m_PieceH = m_WholePictureH / rows;
	float padX = m_PieceW * 0.3f;
	float padY = m_PieceH * 0.3f;

	m_BoardOrigin = { (m_AllPlayAreaW - m_WholePictureW) / 2.0f, 
		(m_AllPlayAreaH - m_WholePictureH) / 2.0f };

	mt19937 rng(random_device{}());
	uniform_int_distribution<int> sideDist(0, 1);
	uniform_real_distribution<float> randX(
		20.0f, m_AllPlayAreaW - m_PieceW - padX * 2 - 20.0f);
	uniform_real_distribution<float> randY(
		20.0f, m_AllPlayAreaH - m_PieceH - padY * 2 - 20.0f);

	m_Pieces.resize(rows * cols);
	const SDL_PixelFormatDetails* fmt = SDL_GetPixelFormatDetails(
		SDL_PIXELFORMAT_RGBA32);
	uint32_t* srcPixels = static_cast<uint32_t*>(m_WholePictureSurf->pixels);
	int srcPitch = m_WholePictureSurf->pitch / 4;

	// Cutting an image into shaped SDL_Textures:
	for (int row = 0; row < rows; ++row)
	{
		for (int column = 0; column < cols; ++column)
		{
			int idx = row * cols + column;
			Piece& p = m_Pieces[idx];
			p.row = row;
			p.column = column;
			p.groupId = idx;

			p.top = (row == 0)? 
				0 : -m_Pieces[(row - 1) * cols + column].bottom;
			p.right = (column == cols - 1) ? 0 : (sideDist(rng) ? 1 : -1);
			p.bottom = (row == rows - 1) ? 0 : (sideDist(rng) ? 1 : -1);
			p.left = (column == 0)? 
				0 : -m_Pieces[row * cols + (column - 1)].right;

			p.correctPos = { m_BoardOrigin.x + column * m_PieceW - padX, 
				m_BoardOrigin.y + row * m_PieceH - padY };
			p.pos = { randX(rng), randY(rng) };

			p.w = static_cast<int>(m_PieceW + padX * 2);
			p.h = static_cast<int>(m_PieceH + padY * 2);
			p.alphaMask.resize(p.w * p.h, 0);

			auto contour = GeneratePieceContour(m_PieceW, m_PieceH, padX, 
				padY, p.top, p.right, p.bottom, p.left);

			SDL_Surface* pieceSurf = SDL_CreateSurface(p.w, p.h, 
				SDL_PIXELFORMAT_RGBA32);
			uint32_t* dstPixels = static_cast<uint32_t*>(pieceSurf->pixels);
			int dstPitch = pieceSurf->pitch / 4;

			for (int py = 0; py < p.h; ++py)
			{
				for (int px = 0; px < p.w; ++px)
				{
					if (IsPointInPolygon(static_cast<float>(px), 
						static_cast<float>(py), contour))
					{
						int srcX = static_cast<int>(
							column * m_PieceW - padX + px);
						int srcY = static_cast<int>(
							row * m_PieceH - padY + py);

						if (srcX >= 0 && srcX < m_WholePictureSurf->w 
							&& srcY >= 0 && srcY < m_WholePictureSurf->h)
						{
							dstPixels[py * dstPitch + px] = 
								srcPixels[srcY * srcPitch + srcX];
							p.alphaMask[py * p.w + px] = 255;
						}
					}
					else
					{
						dstPixels[py * dstPitch + px] = SDL_MapRGBA(
							fmt, nullptr, 0, 0, 0, 0);
					}
				}
			}

			p.texture = SDL_CreateTextureFromSurface(m_Renderer, pieceSurf);
			SDL_SetTextureBlendMode(p.texture, SDL_BLENDMODE_BLEND);
			SDL_DestroySurface(pieceSurf);
		}
	}
}

void CAssemblePictureScreen::OnMouseLBtnDown(float x, float y)
{
	// We search for the puzzle from top to bottom (from the end 
	//   of the vector):
	for (int i = static_cast<int>(m_Pieces.size()) - 1; i >= 0; --i)
	{
		int localX = static_cast<int>(x - m_Pieces[i].pos.x);
		int localY = static_cast<int>(y - m_Pieces[i].pos.y);

		if (localX >= 0 && localY >= 0 && localX < m_Pieces[i].w
			&& localY < m_Pieces[i].h)
		{
			if (m_Pieces[i].alphaMask[localY * m_Pieces[i].w + localX]
			> 0)
			{
				if (m_MagnetizedGroupIds.count(m_Pieces[i].groupId) > 0)
					break;
				m_DraggedGroup = m_Pieces[i].groupId;

				// Bringing the selected group to the foreground:
				stable_partition(m_Pieces.begin(), m_Pieces.end(), 
					[&](const Piece& p)
				{
					return p.groupId != m_DraggedGroup;
				});

				for (auto& p : m_Pieces)
				{
					if (p.groupId == m_DraggedGroup)
					{
						p.dragOffset = { x - p.pos.x, y - p.pos.y };
					}
				}
				break;
			}
		}
	}
}

void CAssemblePictureScreen::OnMouseMove(float x, float y)
{
	if (m_DraggedGroup == -1)
		return;

	for (auto& p : m_Pieces)
	{
		if (p.groupId == m_DraggedGroup)
		{
			p.pos = { x - p.dragOffset.x, y - p.dragOffset.y };
		}
	}
}

void CAssemblePictureScreen::OnMouseLBtnUp()
{
	if (m_DraggedGroup == -1)
		return;

	float snapDist = min(m_PieceW, m_PieceH) * 0.25f;

	for (auto& p : m_Pieces)
	{
		if (p.groupId != m_DraggedGroup)
			continue;

		// Magnetizing to the field frame:
		if (hypot(p.pos.x - p.correctPos.x, 
			p.pos.y - p.correctPos.y) < snapDist)
		{
			PointF shift = { p.correctPos.x - p.pos.x, 
				p.correctPos.y - p.pos.y };
			for (auto& gp : m_Pieces)
			{
				if (gp.groupId == m_DraggedGroup)
				{
					gp.pos.x += shift.x;
					gp.pos.y += shift.y;
				}
			}
			m_MagnetizedGroupIds.insert(m_DraggedGroup);
		}

		// Gluing with adjacent pieces:
		int dirRow[] = { -1, 1, 0, 0 };
		int dirCol[] = { 0, 0, -1, 1 };
		float dx[] = { 0.0f, 0.0f, -m_PieceW, m_PieceW };
		float dy[] = { -m_PieceH, m_PieceH, 0.0f, 0.0f };

		for (int dir = 0; dir < 4; ++dir)
		{
			int neighborRow = p.row + dirRow[dir];
			int neighborCol = p.column + dirCol[dir];

			for (auto& other : m_Pieces)
			{
				if (other.row == neighborRow 
					&& other.column == neighborCol 
					&& other.groupId != m_DraggedGroup)
				{
					PointF expected = { other.pos.x - dx[dir], 
						other.pos.y - dy[dir] };
					if (hypot(p.pos.x - expected.x, 
						p.pos.y - expected.y) < snapDist)
					{
						PointF shift = { expected.x - p.pos.x, 
							expected.y - p.pos.y };
						int targetGroup = other.groupId;

						for (auto& gp : m_Pieces)
						{
							if (gp.groupId == m_DraggedGroup)
							{
								gp.pos.x += shift.x;
								gp.pos.y += shift.y;
								gp.groupId = targetGroup;
							}
						}
						m_DraggedGroup = targetGroup;
					}
				}
			}
		}
	}
	m_DraggedGroup = -1;
}

void CAssemblePictureScreen::DrawScreen()
{
	SDL_SetRenderDrawColor(m_Renderer, c_BackgroundColor.r, 
		c_BackgroundColor.g, c_BackgroundColor.b, c_BackgroundColor.a);
	SDL_RenderClear(m_Renderer);

	// Assembly board:
	SDL_FRect boardRect = { m_BoardOrigin.x, m_BoardOrigin.y, m_WholePictureW, 
		m_WholePictureH };
	SDL_SetRenderDrawColor(m_Renderer, 36, 39, 58, 255);
	SDL_RenderFillRect(m_Renderer, &boardRect);
	SDL_SetRenderDrawColor(m_Renderer, 110, 115, 141, 255);
	SDL_RenderRect(m_Renderer, &boardRect);

	// Drawing all the puzzles and checking if the picture is complited:
	int countOfMagnetizedPuzzles = 0;
	for (const auto& p : m_Pieces)
	{
		SDL_FRect dstRect = { p.pos.x, p.pos.y, static_cast<float>(p.w), 
			static_cast<float>(p.h) };
		SDL_RenderTexture(m_Renderer, p.texture, nullptr, &dstRect);
		if (!m_IsVictory)
		{
			if (m_MagnetizedGroupIds.count(p.groupId) > 0)
				countOfMagnetizedPuzzles++;
		}
	}

	if (m_IsVictory && m_FireworkForVictory.IsFireworkActive())
		m_FireworkForVictory.CalcAndDrawFirework();

	SDL_RenderPresent(m_Renderer);

	if (countOfMagnetizedPuzzles == m_Pieces.size() && !m_IsVictory)
	{
		m_FireworkForVictory.StartFireworkForVictory();
		m_IsVictory = true;
	}
}

void CAssemblePictureScreen::OnSwitchingToSelectPictureScreen()
{
	m_FireworkForVictory.DisableFirework();
	ClearAndResetAll();
}