# FH3 Barn Finds in Autoshow

An offline mod for Forza Horizon 3 running through Azimuth. It makes the 22 cars in the game's Barn Find roster eligible for the Autoshow at their existing credit prices. This includes the Blizzard Mountain and Hot Wheels Barn Finds when the game makes their content available. Rumours, discovery, restoration, and collection continue through the existing game logic.

## Install

Use [FH3 Mod Platform](https://github.com/Levilente/FH3_ModPlatform) and the Opus 1.0.125.0 x64 game build. Copy `BarnFindAutoshow.dll` into `fh3-mods` next to `azimuth.exe` and restart the game. The mod uses the platform's update checker for published releases of this repository.

## Build

Run the following from the repository with 64-bit llvm-mingw and the FH3 Mod Platform headers.

```powershell
.\build.ps1 -ToolchainBin C:\llvm-mingw\bin -PlatformInclude C:\FH3_ModPlatform\include
```
