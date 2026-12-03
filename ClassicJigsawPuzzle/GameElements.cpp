////////////////////////////////////////////////////////////////////////////////
//
// GameElements.cpp: Implementation of helper functions
//

#include "GameElements.h"

using namespace std;

PointF CubicBezier(PointF p0, PointF p1, PointF p2, PointF p3, float t)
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

vector<PointF> GeneratePieceContour(float w, float h, float padX,
	float padY, int top, int right, int bottom, int left)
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

bool IsPointInPolygon(float px, float py, const vector<PointF>& poly)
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

SDL_Surface* CreateFallbackSurface(int w, int h)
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
			pixels[y * (surf->pitch / 4) + x] = SDL_MapRGBA(fmt, nullptr, r, g, b, 255);
		}
	}
	return surf;
}