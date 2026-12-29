////////////////////////////////////////////////////////////////////////////////
//
// Firework.h: contains CFirework class that calculates and draws firework 
//   over some SDL window within a specified time. It doesn't draw any 
//   background.
//

#pragma once

#include <SDL3/SDL.h>
#include <random>
#include <vector>

////////////////////////////////////////////////////////////////////////////////
// CFirework class calculates and draws firework over some SDL window within 
//   a specified time. It doesn't draw any background.

class CFirework
{
public:
	CFirework();
	~CFirework() = default;
	// Must be called before the first start of firework to initialize the 
	//   renderer pointer (and the window width and height)
	void SetRenderingParameters(SDL_Renderer* renderer, int windowW, 
		int windowH);
	void StartFireworkForVictory();	// with default parameters
	void StartFireworkForVictory(float fireworkDuration, 
		float timeBetweenBlasts);

	bool IsFireworkActive() const { return m_FireworkIsActive; }
	void DisableFirework();

	// Calculates positions of all the firework's particles at the current 
	//   moment. Must be called before drawing.
	void CalcFirework();
	// Draws firework without background
	void DrawFirework() const;

private:
	// Prepares particles for a blast with the center in (cx, cy).
	// Parameters of the blast (for example lifetime) are set here.
	void SpawnBlast(float cx, float cy);
	// Clears particles for all blasts
	void ClearParticles();

	// Rendering parameters:
	SDL_Renderer* m_Renderer;
	int m_WindowW, m_WindowH;

	bool m_FireworkIsActive;
	Uint64 m_FireworkStartTime;	// in msec

	// These parameters are used in CalcFirework():
	Uint64 m_LastTimeOfCalc;	// in msec
	Uint64 m_LastBlastTime;	// in msec

	// Parameters of firework set by the client:
	float m_FireworkDuration;	// in seconds
	float m_TimeBetweenBlasts;	// in seconds

	// Default parameters of firework that seem to be optimal:
	const float c_DefaultFireworkDuration = 3;	// in seconds
	const float c_DefaultTimeBetweenBlasts = 0.3f;	// in seconds

	struct Particle
	{
		float x, y;
		float vx, vy; // speed
		Uint8 r, g, b;
		float life;       // remaining lifetime (in seconds)
		float maxLife;    // initial lifetime
	};

	// Particles for all the blasts of the current firework
	std::vector<Particle> m_AllParticles;
};

// CFirework
////////////////////////////////////////////////////////////////////////////////