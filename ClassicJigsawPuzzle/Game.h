////////////////////////////////////////////////////////////////////////////////
//
// Game.h: contains CGame class for the main program cycle and additional 
//   universal stuff like a random generator.
//

#pragma once

#include <random>

// CGame class contains the main program cycle and additional universal stuff 
//   like a random generator. It is designed as a singlton.
class CGame
{
public:
	// Returns the only instance of CGame class
	static CGame& GetInstance();

	// Deleting all default constructors and assignment operators:
	CGame(const CGame&) = delete;
	CGame& operator = (const CGame&) = delete;
	CGame(CGame&&) = delete;
	CGame& operator = (CGame&&) = delete;

	// The main program cycle
	int Run();

	// Gets random generator
	std::mt19937& GetRandomGen() { return m_RandomGenerator; }

private:
	CGame();
	~CGame() = default;

	// Random generation:
	std::random_device m_RandomDevice;
	std::mt19937 m_RandomGenerator;	
};