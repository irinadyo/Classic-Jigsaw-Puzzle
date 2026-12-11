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

// CNonCopyableRng class contains non-copyable random generator
class CNonCopyableRng 
{
private:
	std::mt19937 gen;
public:
	using result_type = std::mt19937::result_type;

	explicit CNonCopyableRng(result_type seed = std::random_device{}()) 
		: gen(seed) {}

	// Copying and assignment are prohibited:
	CNonCopyableRng(const CNonCopyableRng&) = delete;
	CNonCopyableRng& operator = (const CNonCopyableRng&) = delete;

	// Moving can be allowed:
	CNonCopyableRng(CNonCopyableRng&&) = default;
	CNonCopyableRng& operator = (CNonCopyableRng&&) = default;

	// UniformRandomBitGenerator interface (for 
	//   std::uniform_int_distribution etc.):
	result_type operator()() { return gen(); }
	static constexpr result_type min() { return std::mt19937::min(); }
	static constexpr result_type max() { return std::mt19937::max(); }
};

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
	CNonCopyableRng& GetRandomGen() { return m_RandomGenerator; }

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
	CNonCopyableRng m_RandomGenerator;
};