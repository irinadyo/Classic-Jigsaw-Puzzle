////////////////////////////////////////////////////////////////////////////////
//
// AssemblePictureScreen.cpp: implementation of CAssemblePictureScreen class 
//

# include "AssemblePictureScreen.h"
#include "Game.h"

#include <SDL3_image/SDL_image.h>
#include <algorithm>
#include <random>
#include <set>

using namespace std;

////////////////////////////////////////////////////////////////////////////////
// Helpers:

// Renders a beautiful golden frame
void RenderGoldFrame(SDL_Renderer* renderer, const SDL_FRect& rect, 
	float thickness = 4.0f)
{
	// Enabling the blending mode for a translucent glow
	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

	// A soft, golden outer glow:
	for (int i = 1; i <= 4; ++i)
	{
		float offset = static_cast<float>(i) * 1.5f;
		SDL_FRect glowRect = {
			rect.x - offset,
			rect.y - offset,
			rect.w + offset * 2.0f,
			rect.h + offset * 2.0f
		};
		// Transparency decreases with distance from the edge:
		Uint8 alpha = static_cast<Uint8>(70 / i);
		SDL_SetRenderDrawColor(renderer, 255, 200, 40, alpha);
		SDL_RenderRect(renderer, &glowRect);
	}

	// Outer dark outline (creates contrast and sets the frame apart from the 
	//   background):
	SDL_FRect outerDark = { rect.x - 1.0f, rect.y - 1.0f, rect.w + 2.0f, 
		rect.h + 2.0f };
	SDL_SetRenderDrawColor(renderer, 110, 75, 10, 255);	// dark bronze
	SDL_RenderRect(renderer, &outerDark);

	// Main body of the frame with a volumetric gradient (increasing in 
	//   thickness from the edges toward the center):
	int steps = static_cast<int>(thickness);
	for (int i = 0; i < steps; ++i)
	{
		float inset = static_cast<float>(i);
		SDL_FRect layer = {
			rect.x + inset,
			rect.y + inset,
			rect.w - inset * 2.0f,
			rect.h - inset * 2.0f
		};

		// Choosing a shade of gold for each layer:
		if (i == 0)
		{
			// Light gold
			SDL_SetRenderDrawColor(renderer, 255, 235, 130, 255);
		}
		else if (i == steps - 1)
		{
			// Inner shadow (rich dark gold)
			SDL_SetRenderDrawColor(renderer, 180, 130, 20, 255);
		}
		else
		{
			// The main metallic gold color
			SDL_SetRenderDrawColor(renderer, 240, 185, 45, 255);
		}
		SDL_RenderRect(renderer, &layer);
	}

	// Bright inner highlight (beveled edge effect):
	SDL_FRect innerHighlight = {
		rect.x + thickness,
		rect.y + thickness,
		rect.w - thickness * 2.0f,
		rect.h - thickness * 2.0f
	};
	SDL_SetRenderDrawColor(renderer, 255, 250, 200, 220);
	SDL_RenderRect(renderer, &innerHighlight);
}

// Helpers
////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////
// CAssemblePictureScreen

CAssemblePictureScreen::CAssemblePictureScreen(SDL_Renderer* renderer, 
	int allPlayAreaW, int allPlayAreaH, bool createFallbackSurf)
	:
	CBasicScreen(renderer, allPlayAreaW, allPlayAreaH),
	m_IsStartScreen(true),
	m_IsVictory(false),
	m_DraggedGroup(-1),
	m_ShowWholePicture(false)
{
	if (createFallbackSurf)
	{
		m_WholePictureSurf = CreateFallbackSurface();
		m_WholePictureTexture = SDL_CreateTextureFromSurface(m_Renderer, 
			m_WholePictureSurf);
	}
	m_FireworkForVictory.SetRenderingParameters(renderer, allPlayAreaW, 
		allPlayAreaH);

	InitButtons();	
}

void CAssemblePictureScreen::InitButtons()
{
	TTF_Font *buttonFont = CGame::GetInstance().GetButtonFont();

	// Buttons for assembling:
	{
		float startX = 20;
		const float startY = 20;
		const float buttonW = 70;
		const float buttonH = 40;

		SDL_FRect switchRect{ startX, startY, buttonW, buttonH };
		m_ButtonsForAssembling.push_back({ m_Renderer, switchRect, buttonFont,
			nullptr, [&]()
				{ CGame::GetInstance().SwitchToSelectPictureScreen(!m_IsVictory); },
			"res/grid.png" });

		startX += buttonW + 20;
		SDL_FRect showRect{ startX, startY, buttonW, buttonH };
		m_ButtonsForAssembling.push_back({ m_Renderer, showRect, buttonFont,
			nullptr, [&]() { m_ShowWholePicture = !m_ShowWholePicture; },
			"res/eye.png" });
	}

	// Buttons for Start Screen:
	{
		// At low screen resolution, we reduce the buttons size so that they 
		//   fit:
		const bool isLowResol = (m_AllPlayAreaW / 4.f < 210)? true : false;
		const float frameMargin = 25;
		const float buttonW = (isLowResol)? 80.f : 150.f;
		const float buttonH = (isLowResol)? 40.f : 50.f;
		const float startX = (m_AllPlayAreaW / 4.f - buttonW) / 2.f;
		float startY = m_AllPlayAreaH / 2.f - (4 * buttonH + 80 
			+ frameMargin * 2) / 2.f;

		m_FrameForStartScreen.x = startX - frameMargin;
		m_FrameForStartScreen.y = startY - frameMargin;
		m_FrameForStartScreen.w = buttonW + frameMargin * 2;
		m_FrameForStartScreen.h = buttonH * 4 + 80 + frameMargin * 2;

		SDL_FRect rectLevel1{ startX, startY, buttonW, buttonH };
		CButton *level1 = new CRadioButton<int>(m_Renderer, rectLevel1, 
			buttonFont, "4 x 4", &m_DifficultyLevel, 0, [&]()
			{ CreatePieces(); });
		m_ButtonsForStart.push_back(level1);

		startY += buttonH + 20;
		SDL_FRect rectLevel2{ startX, startY, buttonW, buttonH };
		CButton *level2 = new CRadioButton<int>(m_Renderer, rectLevel2, 
			buttonFont, "8 x 8", &m_DifficultyLevel, 1, [&]()
			{ CreatePieces(); });
		m_ButtonsForStart.push_back(level2);

		startY += buttonH + 20;
		SDL_FRect rectLevel3{ startX, startY, buttonW, buttonH };
		CButton *level3 = new CRadioButton<int>(m_Renderer, rectLevel3, 
			buttonFont, "12 x 12", &m_DifficultyLevel, 2, [&]()
			{ CreatePieces(); });
		m_ButtonsForStart.push_back(level3);

		startY += buttonH + 40;
		SDL_FRect startGameRect{ startX, startY, buttonW, buttonH };
		CButton *startGame = new CButton(m_Renderer, startGameRect, buttonFont, 
			"Play", [&]() { StartDoingPuzzle(); });
		m_ButtonsForStart.push_back(startGame);
	}
}

CAssemblePictureScreen::CAssemblePictureScreen(SDL_Renderer* renderer, 
	SDL_Surface* surf, int allPlayAreaW, int allPlayAreaH) 
	:
	CAssemblePictureScreen(renderer, allPlayAreaW, allPlayAreaH, false)
{
	if (surf == nullptr)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"Error in %s: surf == nullptr.", __func__);
		m_WholePictureSurf = CreateFallbackSurface();
		m_WholePictureTexture = SDL_CreateTextureFromSurface(m_Renderer, 
			m_WholePictureSurf);
	}
	else
	{
		SDL_Surface* resized = ResizeSurfaceToFitScreen(surf);
		m_WholePictureSurf = SDL_ConvertSurface(resized, 
			SDL_PIXELFORMAT_RGBA32);
		m_WholePictureTexture = SDL_CreateTextureFromSurface(m_Renderer, 
			m_WholePictureSurf);
		SDL_DestroySurface(resized);
	}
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
	SDL_DestroyTexture(m_WholePictureTexture);

	m_IsStartScreen = true;
	m_ShowWholePicture = false;
	m_IsVictory = false;
	m_DraggedGroup = -1;
	m_MagnetizedGroupIds.clear();
}

CAssemblePictureScreen::~CAssemblePictureScreen()
{
	ClearAndResetAll();

	for (size_t i = 0; i < m_ButtonsForStart.size(); i++)
		delete m_ButtonsForStart[i];
}

void CAssemblePictureScreen::ShowWholePicture(bool show)
{
	m_ShowWholePicture = show;
}

void CAssemblePictureScreen::SetPicture(std::string &imgFilePath, 
	bool createPieces)
{
	ClearAndResetAll();
	LoadPictureFromFile(imgFilePath);
	if (createPieces)
		CreatePieces();
}

void CAssemblePictureScreen::LoadPictureFromFile(string &imgFilePath)
{
	if (imgFilePath.empty())
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"Error in %s: imgFilePath is empty!", __func__);
		m_WholePictureSurf = CreateFallbackSurface();
		m_WholePictureTexture = SDL_CreateTextureFromSurface(m_Renderer, 
			m_WholePictureSurf);
		return;
	}
	// Loading an image and converting it to a single RGBA32 format:
	SDL_Surface* loaded = IMG_Load(imgFilePath.c_str());
	if (!loaded)
	{
		CGame::GetInstance().ShowMessageAndLog("Error", 
			stringf("Image loading failed for %s!", imgFilePath.c_str()));
		loaded = CreateFallbackSurface();
	}
	SDL_Surface* resized = ResizeSurfaceToFitScreen(loaded);
	m_WholePictureSurf = SDL_ConvertSurface(resized, SDL_PIXELFORMAT_RGBA32);
	m_WholePictureTexture = SDL_CreateTextureFromSurface(m_Renderer, 
		m_WholePictureSurf);

	SDL_DestroySurface(loaded);
	SDL_DestroySurface(resized);
}

void CAssemblePictureScreen::CreatePieces()
{
	if (!m_IsStartScreen)
		return;

	// Deleting previous puzzles if there are any:
	for (auto& p : m_Pieces)
	{
		if (p.texture)
			SDL_DestroyTexture(p.texture);
	}
	m_Pieces.clear();

	int rows, cols;
	switch (m_DifficultyLevel)
	{
	case 0:
		rows = cols = 4;
		break;
	case 1:
		rows = cols = 8;
		break;
	case 2:
		rows = cols = 12;
		break;
	default:
		rows = cols = 8;
	}

	m_WholePictureW = static_cast<float>(m_WholePictureSurf->w);
	m_WholePictureH = static_cast<float>(m_WholePictureSurf->h);
	m_PieceW = m_WholePictureW / cols;
	m_PieceH = m_WholePictureH / rows;
	float padX = m_PieceW * 0.3f;
	float padY = m_PieceH * 0.3f;

	m_BoardOrigin = { (m_AllPlayAreaW - m_WholePictureW) / 2.0f, 
		(m_AllPlayAreaH - m_WholePictureH) / 2.0f };

	CNonCopyableRng& randomGen = CGame::GetInstance().GetRandomGen();
	uniform_int_distribution<int> sideDist(0, 1);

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
			p.right = (column == cols - 1) ? 0 : (sideDist(randomGen) ? 1 : -1);
			p.bottom = (row == rows - 1) ? 0 : (sideDist(randomGen) ? 1 : -1);
			p.left = (column == 0)? 
				0 : -m_Pieces[row * cols + (column - 1)].right;

			p.correctPos = { m_BoardOrigin.x + column * m_PieceW - padX, 
				m_BoardOrigin.y + row * m_PieceH - padY };
			p.pos = p.correctPos;	// pieces stay in their places 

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

void CAssemblePictureScreen::ScatterPieces()
{
	const float padX = m_PieceW * 0.3f;
	const float padY = m_PieceH * 0.3f;

	CNonCopyableRng& randomGen = CGame::GetInstance().GetRandomGen();
	uniform_real_distribution<float> randX(
		20.0f, m_AllPlayAreaW - m_PieceW - padX * 2 - 20.0f);
	uniform_real_distribution<float> randY(
		20.0f, m_AllPlayAreaH - m_PieceH - padY * 2 - 20.0f);

	for (size_t i = 0; i < m_Pieces.size(); i++)
	{
		m_Pieces[i].pos = { randX(randomGen), randY(randomGen) };
	}
}

void CAssemblePictureScreen::StartDoingPuzzle()
{
	m_IsStartScreen = false;
	ScatterPieces();
}

void CAssemblePictureScreen::OnMouseLBtnDown(float x, float y)
{
	if (m_IsStartScreen)
		return;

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

void CAssemblePictureScreen::HandleEventForButtons(const SDL_Event& event)
{
	if (!m_IsStartScreen)
	{
		for (auto& button : m_ButtonsForAssembling)
			button.HandleEvent(event);
	}
	else
	{
		for (auto button : m_ButtonsForStart)
			button->HandleEvent(event);
	}
}

void CAssemblePictureScreen::CheckAndUpdateGameState()
{
	if (m_IsVictory && m_FireworkForVictory.IsFireworkActive())
	{
		m_FireworkForVictory.CalcFirework();
	}
	else if (!m_IsVictory)
	{
		int countOfMagnetizedPuzzles = 0;
		for (const auto& p : m_Pieces)
		{
			if (m_MagnetizedGroupIds.count(p.groupId) > 0)
				countOfMagnetizedPuzzles++;
		}
		if (countOfMagnetizedPuzzles == m_Pieces.size())
		{
			m_FireworkForVictory.StartFireworkForVictory();
			m_IsVictory = true;
			m_VictoryStartTime = SDL_GetTicks();
		}
	}

	// Check if it's time to switch to Select Picture Screen after victory:
	if (m_IsVictory)
	{
		if ((SDL_GetTicks() - m_VictoryStartTime) / 1000.f 
			>= c_VictoryDuration)
		{
			CGame::GetInstance().SwitchToSelectPictureScreen(false);
		}
	}	
}

void CAssemblePictureScreen::DrawScreen() const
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

	// Drawing the whole picture if the flag is on:
	if (m_ShowWholePicture)
	{
		SDL_RenderTexture(m_Renderer, m_WholePictureTexture, nullptr, 
			&boardRect);
	}

	// Drawing all the puzzles:
	for (const auto& p : m_Pieces)
	{
		SDL_FRect dstRect = { p.pos.x, p.pos.y, static_cast<float>(p.w), 
			static_cast<float>(p.h) };
		if (!m_ShowWholePicture)
			SDL_RenderTexture(m_Renderer, p.texture, nullptr, &dstRect);
	}

	if (m_IsVictory && m_FireworkForVictory.IsFireworkActive())
		m_FireworkForVictory.DrawFirework();

	// Buttons are drawn after all other elements:
	if (!m_IsStartScreen)
	{
		for (const auto& button : m_ButtonsForAssembling)
			button.DrawButton();
	}
	else
	{
		for (const auto button : m_ButtonsForStart)
			button->DrawButton();
		RenderGoldFrame(m_Renderer, m_FrameForStartScreen, 6.f);
	}

	SDL_RenderPresent(m_Renderer);
}

void CAssemblePictureScreen::OnSwitchingToSelectPictureScreen()
{
	m_FireworkForVictory.DisableFirework();
	ClearAndResetAll();
}

PointF CAssemblePictureScreen::CubicBezier(PointF p0, PointF p1, PointF p2, 
	PointF p3, float t)
{
	float u = 1.0f - t;
	float tt = t * t;
	float uu = u * u;
	float uuu = uu * u;
	float ttt = tt * t;
	return{
		uuu * p0.x + 3.0f * uu * t * p1.x + 3.0f * u * tt * p2.x + ttt * p3.x, 
		uuu * p0.y + 3.0f * uu * t * p1.y + 3.0f * u * tt * p2.y + ttt * p3.y
	};
}

vector<PointF> CAssemblePictureScreen::GeneratePieceContour(
	float w, float h, float padX, float padY, int top, int right, int bottom, 
	int left)
{
	vector<PointF> pts;
	const float neck = 0.2f;
	const float tab = 0.22f;
	const int steps = 20;

	auto addBezier = [&](PointF p0, PointF p1, PointF p2, PointF p3)
	{
		for (int i = 1; i <= steps; ++i)
		{
			pts.push_back(CubicBezier(
				p0, p1, p2, p3, i / static_cast<float>(steps)));
		}
	};

	float x = padX, y = padY;
	pts.push_back({ x, y });

	// Top side:
	if (top == 0)
	{
		pts.push_back({ x + w, y });
	}
	else
	{
		float d = static_cast<float>(top);
		pts.push_back({ x + w * (0.5f - neck / 2), y });
		addBezier(
		{ x + w * (0.5f - neck / 2), y }, 
		{ x + w * (0.5f - neck), y - h * tab * d }, 
		{ x + w * (0.5f + neck), y - h * tab * d }, 
		{ x + w * (0.5f + neck / 2), y }
		);
		pts.push_back({ x + w, y });
	}

	// Right side:
	if (right == 0)
	{
		pts.push_back({ x + w, y + h });
	}
	else
	{
		float d = static_cast<float>(right);
		pts.push_back({ x + w, y + h * (0.5f - neck / 2) });
		addBezier(
		{ x + w, y + h * (0.5f - neck / 2) }, 
		{ x + w + w * tab * d, y + h * (0.5f - neck) }, 
		{ x + w + w * tab * d, y + h * (0.5f + neck) }, 
		{ x + w, y + h * (0.5f + neck / 2) }
		);
		pts.push_back({ x + w, y + h });
	}

	// Bottom side:
	if (bottom == 0)
	{
		pts.push_back({ x, y + h });
	}
	else
	{
		float d = static_cast<float>(bottom);
		pts.push_back({ x + w * (0.5f + neck / 2), y + h });
		addBezier(
		{ x + w * (0.5f + neck / 2), y + h }, 
		{ x + w * (0.5f + neck), y + h + h * tab * d }, 
		{ x + w * (0.5f - neck), y + h + h * tab * d }, 
		{ x + w * (0.5f - neck / 2), y + h }
		);
		pts.push_back({ x, y + h });
	}

	// Left side:
	if (left == 0)
	{
		pts.push_back({ x, y });
	}
	else
	{
		float d = static_cast<float>(left);
		pts.push_back({ x, y + h * (0.5f + neck / 2) });
		addBezier(
		{ x, y + h * (0.5f + neck / 2) }, 
		{ x - w * tab * d, y + h * (0.5f + neck) }, 
		{ x - w * tab * d, y + h * (0.5f - neck) }, 
		{ x, y + h * (0.5f - neck / 2) }
		);
		pts.push_back({ x, y });
	}

	return pts;
}

bool CAssemblePictureScreen::IsPointInPolygon(
	float px, float py, const vector<PointF>& poly)
{
	bool inside = false;
	for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++)
	{
		if (((poly[i].y > py) != (poly[j].y > py)) && 
			(px < (poly[j].x - poly[i].x) * (py - poly[i].y) 
				/ (poly[j].y - poly[i].y) + poly[i].x))
		{
			inside = !inside;
		}
	}
	return inside;
}

SDL_Surface* CAssemblePictureScreen::CreateFallbackSurface()
{
	return CreateFallbackSurface(m_AllPlayAreaW / 2, m_AllPlayAreaH / 2);
}

SDL_Surface* CAssemblePictureScreen::CreateFallbackSurface(int w, int h)
{
	SDL_Surface* surf = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32);
	uint32_t* pixels = static_cast<uint32_t*>(surf->pixels);
	const SDL_PixelFormatDetails* fmt = SDL_GetPixelFormatDetails(surf->format);

	for (int y = 0; y < h; ++y)
	{
		for (int x = 0; x < w; ++x)
		{
			uint8_t r = static_cast<uint8_t>((x * 255) / w);
			uint8_t g = static_cast<uint8_t>((y * 255) / h);
			uint8_t b = 180;
			pixels[y * (surf->pitch / 4) + x] = SDL_MapRGBA(
				fmt, nullptr, r, g, b, 255);
		}
	}
	return surf;
}

SDL_Surface* CAssemblePictureScreen::ResizeSurfaceToFitScreen(
	SDL_Surface* origin)
{
	if (origin->w == m_AllPlayAreaW / 2 && origin->h <= m_AllPlayAreaH - 20)
		return SDL_DuplicateSurface(origin);	// no need to resize

	const int newWidth = m_AllPlayAreaW / 2;
	const int propHeight = origin->h * newWidth / origin->w;
	const int newHeight = (propHeight > m_AllPlayAreaH - 20)? 
		m_AllPlayAreaH - 20 : propHeight;
	SDL_Surface* resized = SDL_ScaleSurface(origin, newWidth, 
		newHeight, SDL_SCALEMODE_LINEAR);
	return resized;
}

// CAssemblePictureScreen
////////////////////////////////////////////////////////////////////////////////