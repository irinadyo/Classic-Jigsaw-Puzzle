////////////////////////////////////////////////////////////////////////////////
//
// AssemblePictureScreen.h: contains CAssemblePictureScreen class for the 
//   screen where a picture from puzzles is assembled.
//

#pragma once

#include <SDL3/SDL.h>
#include <set>
#include <vector>

#include "BasicScreen.h"
#include "Button.h"
#include "Firework.h"

// Universal float point
struct PointF
{
	float x, y;
};

////////////////////////////////////////////////////////////////////////////////
// CAssemblePictureScreen class prepares puzzles (pieces) from a picture, 
//   draws them and processes mouse events related to moving puzzles.

class CAssemblePictureScreen : public CBasicScreen
{
public:
	// A basic constructor used by other constructors. If createFallbackSurf 
	//   == true, creates a backfall surface for the picture. 
	CAssemblePictureScreen(SDL_Renderer* renderer, int allPlayAreaW, 
		int allPlayAreaH, bool createFallbackSurf = true);
	// If surf == nullptr, creates a backfall surface for the picture
	CAssemblePictureScreen(SDL_Renderer* renderer, SDL_Surface* surf, 
		int allPlayAreaW, int allPlayAreaH);
	// If file loading from imgFilePath failed, creates a backfall surface for 
	//   the picture
	CAssemblePictureScreen(SDL_Renderer* renderer, std::string &imgFilePath, 
		int allPlayAreaW, int allPlayAreaH);
	~CAssemblePictureScreen();

	// Clears the previous picture and its tiles, then loads a new picture 
	//   from imgFilePath. If loading failed, creates a backfall surface for 
	//   the picture.
	// If createPieces == true, it also creates puzzles from the picture.
	void SetPicture(std::string &imgFilePath, bool createPieces = true);

	void OnMouseLBtnDown(float x, float y) override;
	// Processes dragging
	void OnMouseMove(float x, float y) override;
	// Processes releasing the mouse button: magnetizing to the board and 
	//   gluing with adjacent neighbors
	void OnMouseLBtnUp() override;

	void HandleEventForButtons(const SDL_Event& event) override;

	void CheckAndUpdateGameState() override;

	void DrawScreen() const override;

	void OnSwitchingToSelectPictureScreen();

private:
	///////////////////////////////////////////////////////////////////////////
	// Auxiliary methods:

	// A helper for the basic constructor
	void InitButtons();

	// Clears SDL surfaces and textures, resets initial parameters of the game
	void ClearAndResetAll();

	// Helper for other methods. Loads a new picture from imgFilePath. If 
	//   loading failed, creates a backfall surface for the picture.
	void LoadPictureFromFile(std::string &imgFilePath);

	// Generates a backup image if the selected picture loading goes wrong
	SDL_Surface* CreateFallbackSurface();	// with default width and height
	SDL_Surface* CreateFallbackSurface(int w, int h);

	// Resizes the surface so its width becomes half the window's width. If 
	//   the surface's height is larger than the window's height, it diminishes 
	//   to fit the window's height.
	SDL_Surface* ResizeSurfaceToFitScreen(SDL_Surface* origin);

	// Auxiliary methods
	///////////////////////////////////////////////////////////////////////////

	///////////////////////////////////////////////////////////////////////////
	// User interface:
	
	// Shows the whole picture instead of scattered puzzles if "show" is true.
	//   If "show" is false, shows scattered puzzles again.
	void ShowWholePicture(bool show);

	// The origin of the board where puzzles are magnetized to form a picture
	PointF m_BoardOrigin;

	// Flag for Start Screen at the beggining where the whole picture is shown 
	//   and the user chooses the amount of puzzles to play. 
	bool m_IsStartScreen;

	bool m_ShowWholePicture;
	SDL_Surface* m_WholePictureSurf;
	SDL_Texture* m_WholePictureTexture;
	float m_WholePictureW, m_WholePictureH;

	CFirework m_FireworkForVictory;

	Uint64 m_VictoryStartTime;	// in msec
	// When this time passes after the victory, the game will automatically 
	//   switch to Select Picture Screen.
	const float c_VictoryDuration = 4;	// in seconds

	std::vector<CButton> m_ButtonsForAssembling;
	// The buttons for Start Screen are stored as pointers bacause they 
	//   include CRadioButton objects
	std::vector<CButton*> m_ButtonsForStart;
	// A rect for a border around the buttons on Start Screen
	SDL_FRect m_FrameForStartScreen{};

	// User interface
	///////////////////////////////////////////////////////////////////////////

	///////////////////////////////////////////////////////////////////////////
	// Game logics:	

	// Creates pieces from the whole picture, the pieces stay in their places
	void CreatePieces();
	// Scatters pieces previously created
	void ScatterPieces();

	// Starts the game by scattering pieces of the picture.
	// Must be called after the user has selected the amount of puzzles and 
	//   clicked "Play" on Start Screen.
	void StartDoingPuzzle();

	// Cubic Bezier curve
	PointF CubicBezier(PointF p0, PointF p1, PointF p2, PointF p3, float t);
	// Generates points of a closed contour of a single puzzle
	std::vector<PointF> GeneratePieceContour(float w, float h, float padX, 
		float padY, int top, int right, int bottom, int left);
	// Checks if a point is inside a polygon
	bool IsPointInPolygon(float px, float py, const std::vector<PointF>& poly);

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

	int m_DifficultyLevel = 1;	// 0 = easy, 1 = normal, 2 = hard
	std::vector<Piece> m_Pieces;
	float m_PieceW, m_PieceH;

	std::set<int> m_MagnetizedGroupIds;
	int m_DraggedGroup;
	bool m_IsVictory;

	// Game logics
	///////////////////////////////////////////////////////////////////////////
};

// CAssemblePictureScreen
////////////////////////////////////////////////////////////////////////////////