# Classic Jigsaw Puzzle

A small C++ jigsaw puzzle game built with SDL3.

## Dependencies and Environment

* **OS:** Windows
* **IDE & Compiler:** Visual Studio 2015 (MSVC)
* **Libraries:** SDL3.dll, SDL3_image.dll, SDL3_ttf.dll (all required files are included in 
`ClassicJigsawPuzzle\SDL\lib\_arch_` directory; no separate installation is needed)

## Build and Run

1. Open the solution file (`.sln`) in Visual Studio 2015.
2. Select a build configuration (`Debug` or `Release`) and build the solution.
3. If the system cannot locate the libraries on launch, copy the `.dll` files from 
`ClassicJigsawPuzzle\SDL\lib\_arch_` into the `Debug` or `Release` directory next to the compiled `.exe`.
4. Run the game from Visual Studio or launch the `.exe` directly (make sure the `res` and `img` folders from 
` ClassicJigsawPuzzle` directory are in the same directory as the `.exe`).

## Credits

* **Development:** Irina Domkina
* **Libraries:** [SDL](https://libsdl.org "SDL official website")
* **Images (`img`):** Found online; the exact original authors are unknown to the developer.
* **Resources (`res`):** Free fonts found online; icons created by the developer.
