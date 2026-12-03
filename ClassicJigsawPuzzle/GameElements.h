////////////////////////////////////////////////////////////////////////////////
//
// GameElements.h: structs and helper functions needed for the game
//

#pragma once

#include <SDL3/SDL.h>
#include <vector>

////////////////////////////////////////////////////////////////////////////////

struct PointF
{
	float x, y;
};

struct Piece
{
	int row, column;
	int top, right, bottom, left; // -1 depression, 0 flat side, 1 protrusion
	int groupId;
	PointF pos;
	PointF correctPos;
	PointF dragOffset;
	int w, h;
	SDL_Texture* texture = nullptr;
	std::vector<uint8_t> alphaMask; // to precisely click on a curved edge
};

// Cubic Bezier curve
PointF CubicBezier(PointF p0, PointF p1, PointF p2, PointF p3, float t);

// Generates points of a closed contour of a single puzzle
std::vector<PointF> GeneratePieceContour(float w, float h, float padX,
	float padY, int top, int right, int bottom, int left);

// Checks if a point is inside a polygon
bool IsPointInPolygon(float px, float py, const std::vector<PointF>& poly);

// Generates a backup image if the selected picture loading goes wrong
SDL_Surface* CreateFallbackSurface(int w, int h);