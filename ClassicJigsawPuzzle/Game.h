////////////////////////////////////////////////////////////////////////////////
//
// Game.h: contains CGame class for the main program cycle and additional 
//   universal stuff like a random generator.
//

#pragma once

#include <random>
#include <SDL3/SDL.h>

// Universal string formatting 
template <typename... Args>
std::string stringf(const char* format, Args... args)
{
	// Ñalculating the required buffer size (+1 for terminal zero '\0'):
	int size = std::snprintf(nullptr, 0, format, args...) + 1;
	if (size <= 0)
	{
		return {};
	}

	std::vector<char> buf(size);
	std::snprintf(buf.data(), size, format, args...);

	// Return string without the extra '\0' at the end
	return std::string(buf.data(), buf.data() + size - 1);
}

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

	void ShowMessage(const std::string &title, const std::string &message, 
		SDL_MessageBoxFlags flags = SDL_MESSAGEBOX_ERROR);
	// Shows the message and logs to debug thread (OutputDebugString in 
	//   Windows). The log priority level depends on flags (error, warning 
	//   or info).
	void ShowMessageAndLog(const std::string &title, 
		const std::string &message, 
		SDL_MessageBoxFlags flags = SDL_MESSAGEBOX_ERROR);

private:
	CGame();
	~CGame() = default;

	SDL_Window *m_MainWindow;

	// Random generation:
	std::random_device m_RandomDevice;
	std::mt19937 m_RandomGenerator;	
};