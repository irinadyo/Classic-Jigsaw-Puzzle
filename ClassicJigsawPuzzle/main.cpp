////////////////////////////////////////////////////////////////////////////////
//
// main.cpp: main program cycle
//

#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <vector>
#include <set>
#include <cmath>
#include <random>
#include <algorithm>
#include <iostream>

#include "GameElements.h"

using namespace std;

int main(int argc, char* argv[])
{
	const int WIN_W = 1280;
	const int WIN_H = 800;
	const int ROWS = 4;
	const int COLS = 4;

	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		cerr << "SDL_Init Error: " << SDL_GetError() << "\n";
		return 1;
	}

	SDL_Window* window = SDL_CreateWindow("Classic Jigsaw Puzzle",
		WIN_W, WIN_H, 0);
	SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
	SDL_SetRenderVSync(renderer, 1);

	// Loading an image and converting it to a single RGBA32 format:
	SDL_Surface* loaded = IMG_Load("img/image.jpg");
	if (!loaded)
	{
		loaded = CreateFallbackSurface(640, 480);
	}
	SDL_Surface* sourceSurf = SDL_ConvertSurface(loaded,
		SDL_PIXELFORMAT_RGBA32);
	SDL_DestroySurface(loaded);

	float imgW = static_cast<float>(sourceSurf->w);
	float imgH = static_cast<float>(sourceSurf->h);
	float pieceW = imgW / COLS;
	float pieceH = imgH / ROWS;
	float padX = pieceW * 0.3f;
	float padY = pieceH * 0.3f;

	PointF boardOrigin = { (WIN_W - imgW) / 2.0f, (WIN_H - imgH) / 2.0f };

	mt19937 rng(random_device{}());
	uniform_int_distribution<int> sideDist(0, 1);
	uniform_real_distribution<float> randX(
		20.0f, WIN_W - pieceW - padX * 2 - 20.0f);
	uniform_real_distribution<float> randY(
		20.0f, WIN_H - pieceH - padY * 2 - 20.0f);

	vector<Piece> pieces(ROWS * COLS);
	const SDL_PixelFormatDetails* fmt = SDL_GetPixelFormatDetails(
		SDL_PIXELFORMAT_RGBA32);
	uint32_t* srcPixels = static_cast<uint32_t*>(sourceSurf->pixels);
	int srcPitch = sourceSurf->pitch / 4;

	// Cutting an image into shaped SDL_Textures:
	for (int row = 0; row < ROWS; ++row)
	{
		for (int column = 0; column < COLS; ++column)
		{
			int idx = row * COLS + column;
			Piece& p = pieces[idx];
			p.row = row;
			p.column = column;
			p.groupId = idx;

			p.top = (row == 0) ? 0 : -pieces[(row - 1) * COLS + column].bottom;
			p.right = (column == COLS - 1) ? 0 : (sideDist(rng) ? 1 : -1);
			p.bottom = (row == ROWS - 1) ? 0 : (sideDist(rng) ? 1 : -1);
			p.left = (column == 0) ? 0 : -pieces[row * COLS + (column - 1)].right;

			p.correctPos = { boardOrigin.x + column * pieceW - padX,
				boardOrigin.y + row * pieceH - padY };
			p.pos = { randX(rng), randY(rng) };

			p.w = static_cast<int>(pieceW + padX * 2);
			p.h = static_cast<int>(pieceH + padY * 2);
			p.alphaMask.resize(p.w * p.h, 0);

			auto contour = GeneratePieceContour(pieceW, pieceH, padX, padY,
				p.top, p.right, p.bottom, p.left);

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
						int srcX = static_cast<int>(column * pieceW - padX + px);
						int srcY = static_cast<int>(row * pieceH - padY + py);

						if (srcX >= 0 && srcX < sourceSurf->w && srcY >= 0
							&& srcY < sourceSurf->h)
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

			p.texture = SDL_CreateTextureFromSurface(renderer, pieceSurf);
			SDL_SetTextureBlendMode(p.texture, SDL_BLENDMODE_BLEND);
			SDL_DestroySurface(pieceSurf);
		}
	}
	SDL_DestroySurface(sourceSurf);

	int draggedGroup = -1;
	set<int> magnetizedGroupIds;	// already magnetized to the board
	bool running = true;
	bool isVictory = false;
	SDL_Event event;

	while (running)
	{
		while (SDL_PollEvent(&event))
		{
			if (event.type == SDL_EVENT_QUIT)
			{
				running = false;
			}

			// Left mouse button press (in SDL3, event.button.x/y coordinates 
			//   are float):
			if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN
				&& event.button.button == SDL_BUTTON_LEFT)
			{
				float mx = event.button.x;
				float my = event.button.y;

				// We search for the puzzle from top to bottom (from the end 
				//   of the vector):
				for (int i = static_cast<int>(pieces.size()) - 1; i >= 0; --i)
				{
					int localX = static_cast<int>(mx - pieces[i].pos.x);
					int localY = static_cast<int>(my - pieces[i].pos.y);

					if (localX >= 0 && localY >= 0 && localX < pieces[i].w
						&& localY < pieces[i].h)
					{
						if (pieces[i].alphaMask[localY * pieces[i].w + localX]
						> 0)
						{
							if (magnetizedGroupIds.count(pieces[i].groupId) > 0)
								break;
							draggedGroup = pieces[i].groupId;

							// Bringing the selected group to the foreground:
							stable_partition(pieces.begin(), pieces.end(),
								[&](const Piece& p)
							{
								return p.groupId != draggedGroup;
							});

							for (auto& p : pieces)
							{
								if (p.groupId == draggedGroup)
								{
									p.dragOffset = { mx - p.pos.x, my - p.pos.y };
								}
							}
							break;
						}
					}
				}
			}
			// Dragging:
			if (event.type == SDL_EVENT_MOUSE_MOTION && draggedGroup != -1)
			{
				float mx = event.motion.x;
				float my = event.motion.y;

				for (auto& p : pieces)
				{
					if (p.groupId == draggedGroup)
					{
						p.pos = { mx - p.dragOffset.x, my - p.dragOffset.y };
					}
				}
			}

			// Releasing the mouse button: magnetizing to the board and gluing 
			//   with adjacent neighbors:
			if (event.type == SDL_EVENT_MOUSE_BUTTON_UP
				&& event.button.button == SDL_BUTTON_LEFT && draggedGroup != -1)
			{
				float snapDist = min(pieceW, pieceH) * 0.25f;

				for (auto& p : pieces)
				{
					if (p.groupId != draggedGroup)
						continue;

					// Magnetizing to the field frame:
					if (hypot(p.pos.x - p.correctPos.x,
						p.pos.y - p.correctPos.y) < snapDist)
					{
						PointF shift = { p.correctPos.x - p.pos.x,
							p.correctPos.y - p.pos.y };
						for (auto& gp : pieces)
						{
							if (gp.groupId == draggedGroup)
							{
								gp.pos.x += shift.x;
								gp.pos.y += shift.y;
							}
						}
						magnetizedGroupIds.insert(draggedGroup);
					}

					// Gluing with adjacent pieces:
					int dirRow[] = { -1, 1, 0, 0 };
					int dirCol[] = { 0, 0, -1, 1 };
					float dx[] = { 0.0f, 0.0f, -pieceW, pieceW };
					float dy[] = { -pieceH, pieceH, 0.0f, 0.0f };

					for (int dir = 0; dir < 4; ++dir)
					{
						int neighborRow = p.row + dirRow[dir];
						int neighborCol = p.column + dirCol[dir];

						for (auto& other : pieces)
						{
							if (other.row == neighborRow
								&& other.column == neighborCol
								&& other.groupId != draggedGroup)
							{
								PointF expected = { other.pos.x - dx[dir],
									other.pos.y - dy[dir] };
								if (hypot(p.pos.x - expected.x,
									p.pos.y - expected.y) < snapDist)
								{
									PointF shift = { expected.x - p.pos.x,
										expected.y - p.pos.y };
									int targetGroup = other.groupId;

									for (auto& gp : pieces)
									{
										if (gp.groupId == draggedGroup)
										{
											gp.pos.x += shift.x;
											gp.pos.y += shift.y;
											gp.groupId = targetGroup;
										}
									}
									draggedGroup = targetGroup;
								}
							}
						}
					}
				}
				draggedGroup = -1;
			}
		}

		// Rendering:
		SDL_SetRenderDrawColor(renderer, 24, 24, 37, 255);
		SDL_RenderClear(renderer);

		// Assembly board:
		SDL_FRect boardRect = { boardOrigin.x, boardOrigin.y, imgW, imgH };
		SDL_SetRenderDrawColor(renderer, 36, 39, 58, 255);
		SDL_RenderFillRect(renderer, &boardRect);
		SDL_SetRenderDrawColor(renderer, 110, 115, 141, 255);
		SDL_RenderRect(renderer, &boardRect);

		// Drawing all the puzzles and checking if the picture is complited:
		int countOfMagnetizedPuzzles = 0;
		for (const auto& p : pieces)
		{
			SDL_FRect dstRect = { p.pos.x, p.pos.y, static_cast<float>(p.w),
				static_cast<float>(p.h) };
			SDL_RenderTexture(renderer, p.texture, nullptr, &dstRect);
			if (!isVictory)
			{
				if (magnetizedGroupIds.count(p.groupId) > 0)
					countOfMagnetizedPuzzles++;
			}
		}

		SDL_RenderPresent(renderer);

		if (countOfMagnetizedPuzzles == pieces.size() && !isVictory)
		{
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,
				"Congratulations", "You won!", window);
			isVictory = true;
		}
	}

	// Resource cleanup:
	for (auto& p : pieces)
	{
		if (p.texture)
			SDL_DestroyTexture(p.texture);
	}
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();

	return 0;
}
