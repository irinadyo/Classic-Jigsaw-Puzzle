////////////////////////////////////////////////////////////////////////////////
//
// Firework.cpp: implementation of CFirework class 
//

#include "Firework.h"
#include "Game.h"

using namespace std;

////////////////////////////////////////////////////////////////////////////////
// CFirework

CFirework::CFirework() 
	:
	m_Renderer(nullptr),
	m_WindowW(400),
	m_WindowH(300),
	m_FireworkDuration(c_DefaultFireworkDuration),
	m_TimeBetweenBlasts(c_DefaultTimeBetweenBlasts),
	m_FireworkIsActive(false),
	m_FireworkStartTime(0),
	m_LastTimeOfCalc(0),
	m_LastBlastTime(0)
{
}

void CFirework::SetRenderingParameters(SDL_Renderer* renderer, int windowW, 
	int windowH)
{
	m_Renderer = renderer;
	m_WindowW = windowW;
	m_WindowH = windowH;

	if (m_Renderer == nullptr)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"Error in %s: renderer == nullptr", __func__);
	}
	if (m_WindowW <= 0)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"Error in %s: m_WindowW == %d", __func__, m_WindowW);
	}
	if (m_WindowH <= 0)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, 
			"Error in %s: m_WindowH == %d", __func__, m_WindowH);
	}
}

void CFirework::StartFireworkForVictory()
{
	StartFireworkForVictory(c_DefaultFireworkDuration, 
		c_DefaultTimeBetweenBlasts);
}

void CFirework::StartFireworkForVictory(float fireworkDuration, 
	float timeBetweenBlasts)
{
	m_FireworkDuration = fireworkDuration;
	m_TimeBetweenBlasts = timeBetweenBlasts;
	m_FireworkIsActive = true;
	m_FireworkStartTime = 0;	// will be updated in CalcFirework()

	// The first blast at the center of the window
	SpawnBlast(m_WindowW / 2.f, m_WindowH / 2.f);
}

void CFirework::SpawnBlast(float cx, float cy)
{
	const int count = 150; // number of sparks

	CNonCopyableRng& randomGen = CGame::GetInstance().GetRandomGen();

	// Random bright color for the entire blast:
	uniform_int_distribution<int> distColor(100, 255);
	Uint8 r = distColor(randomGen);
	Uint8 g = distColor(randomGen);
	Uint8 b = distColor(randomGen);

	for (int i = 0; i < count; ++i)
	{
		// Random angle from 0 to 2*PI:
		uniform_real_distribution<float> distAngle(0.f, 2.f * 3.14159265f);
		float angle = distAngle(randomGen);
		// Random expansion speed:
		uniform_real_distribution<float> distSpeed(50.f, 250.f);
		float speed = distSpeed(randomGen);

		Particle p;
		p.x = cx;
		p.y = cy;
		p.vx = cos(angle) * speed;
		p.vy = sin(angle) * speed;
		p.r = r;
		p.g = g;
		p.b = b;
		uniform_real_distribution<float> distMaxLife(1.8f, 2.5f);
		p.maxLife = distMaxLife(randomGen);
		p.life = p.maxLife;

		m_AllParticles.push_back(p);
	}
}

void CFirework::DisableFirework()
{
	m_FireworkIsActive = false;
	m_FireworkStartTime = 0;
	ClearParticles();
}

void CFirework::CalcFirework()
{
	if (!m_FireworkIsActive)
		return;

	if (m_FireworkStartTime == 0)
	{	// So this method is called for the first time after the current 
		//   firework started.
		m_FireworkStartTime = SDL_GetTicks();
		m_LastTimeOfCalc = m_LastBlastTime = SDL_GetTicks();
	}

	Uint64 currentTime = SDL_GetTicks();
	if ((currentTime - m_FireworkStartTime) / 1000.f >= m_FireworkDuration)
	{
		DisableFirework();
		return;
	}

	float dt = (currentTime - m_LastTimeOfCalc) / 1000.0f;

	// The time for a next blast:
	if ((currentTime - m_LastBlastTime) / 1000.f >= m_TimeBetweenBlasts)
	{
		m_LastBlastTime = SDL_GetTicks();
		CNonCopyableRng& randomGen = CGame::GetInstance().GetRandomGen();
		uniform_real_distribution<float> distX(100.f,
			static_cast<float>(m_WindowW - 101));
		uniform_real_distribution<float> distY(50.f,
			static_cast<float>(m_WindowH - 51));
		float rx = distX(randomGen);
		float ry = distY(randomGen);
		SpawnBlast(rx, ry);
	}

	// Particles physics update:
	const float gravity = 180.0f; // gravity
	const float drag = 0.98f;     // air resistance

	for (size_t i = 0; i < m_AllParticles.size(); )
	{
		m_AllParticles[i].life -= dt;
		if (m_AllParticles[i].life <= 0.0f)
		{
			// Removing the extinguished particle:
			m_AllParticles[i] = m_AllParticles.back();
			m_AllParticles.pop_back();
		}
		else
		{
			m_AllParticles[i].vx *= drag;
			m_AllParticles[i].vy *= drag;
			m_AllParticles[i].vy += gravity * dt;

			m_AllParticles[i].x += m_AllParticles[i].vx * dt;
			m_AllParticles[i].y += m_AllParticles[i].vy * dt;
			++i;
		}
	}
	m_LastTimeOfCalc = SDL_GetTicks();
}

void CFirework::DrawFirework() const
{
	if (!m_FireworkIsActive)
		return;

	// Enable color blending for smooth fading (transparency)
	SDL_SetRenderDrawBlendMode(m_Renderer, SDL_BLENDMODE_BLEND);

	// Particles rendering:
	for (const auto& p : m_AllParticles)
	{
		// Transparency decreases as the particle fades away
		Uint8 alpha = static_cast<Uint8>((p.life / p.maxLife) * 255.0f);
		SDL_SetRenderDrawColor(m_Renderer, p.r, p.g, p.b, alpha);

		// Drawing the particle as a small 3x3 pixel square for better 
		//   visibility
		SDL_FRect rect = { p.x - 1.5f, p.y - 1.5f, 3.0f, 3.0f };
		SDL_RenderFillRect(m_Renderer, &rect);
	}
}

void CFirework::ClearParticles()
{
	m_AllParticles.clear();
}

// CFirework
////////////////////////////////////////////////////////////////////////////////