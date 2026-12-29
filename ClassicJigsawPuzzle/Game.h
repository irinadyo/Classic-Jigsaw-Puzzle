////////////////////////////////////////////////////////////////////////////////
//
// Game.h: contains CGame class for the main program loop and additional 
//   universal stuff like a random generator and universal helpers.
//

#pragma once

#include "AboutScreen.h"
#include "AssemblePictureScreen.h"
#include "BasicScreen.h"
#include "SelectPictureScreen.h"

#include <random>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

////////////////////////////////////////////////////////////////////////////////
// Universal helpers:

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

// Universal helpers
////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////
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

// CNonCopyableRng
////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////
// CGame class contains the main program loop and additional universal stuff 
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

	// The main program loop
	int Run();

	void SwitchToSelectPictureScreen(bool askUserConfirm);
	void SwitchToAssemblePictureScreen();
	void ShowAboutScreen(bool show);

	TTF_Font* GetButtonFont() { return m_ButtonFont; }
	TTF_Font* GetHeaderFont() { return m_HeaderFont; }
	TTF_Font* GetPlainTextFont() { return m_PlainTextFont; }
	TTF_Font* GetLinkFont() { return m_LinkFont; }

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

	// Returns true if the user clicked "Yes"
	bool ShowYesNoDialog(const std::string &title, 
		const std::string &message);

private:
	CGame();
	~CGame();

	void InitScreens();
	void LoadFonts();

	// The renderer and the program's main window are created and destroyed 
	//   here. Other classes only receive a pointer to the renderer.
	SDL_Window *m_MainWindow;
	SDL_Renderer* m_Renderer;

	CAboutScreen *m_AboutScreen;
	CSelectPictureScreen *m_SelectPictureScreen;
	CAssemblePictureScreen *m_AssemblePictureScreen;
	// A pointer to the current screen (it can be Select Picture Screen or 
	//   Assemble Picture Screen)
	CBasicScreen *m_CurrScreen;

	// Fonts:
	TTF_Font* m_ButtonFont;
	TTF_Font* m_HeaderFont;
	TTF_Font* m_PlainTextFont;
	TTF_Font* m_LinkFont;

	// Maximum window width and height. With these width and height values, 
	//   the window occupies 4/5 of the screen at a resolution of 1920x1080.
	const int c_MaxWindowW = 1536;
	const int c_MaxWindowH = 864;

	// Random generation:
	CNonCopyableRng m_RandomGenerator;
};

// CGame
////////////////////////////////////////////////////////////////////////////////