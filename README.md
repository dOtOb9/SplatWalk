# SplatWalk

Walk through 3D Gaussian Splatting scenes in VR and measure them. Built with Unreal Engine 5.8 for Meta Quest connected to a PC (Quest Link / Air Link).

Status: early prototype. Loading, walking and point-to-point measuring work.

## Requirements

- Unreal Engine 5.8, Visual Studio 2022 or later with the C++ workload
- Meta Horizon Link set as the OpenXR runtime (for VR)
- [LCC4Unreal](https://developer.xgrids.com/) v3.6.0 for UE 5.8, placed at `Plugins/LCC4Unreal/`. It is not included in this repository.

## Build

```powershell
./build.ps1
```

## Run

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "$PWD\SplatWalk.uproject" -game -SplatFile="C:\path\to\scene.ply"
```

Supported files: `.ply`, `.spz`, `.sog`, `.lcc`, `.lcc2`. Without `-SplatFile`, a test stage loads.

| Action | Quest controllers | Desktop |
|---|---|---|
| Walk | Left stick | WASD |
| Turn | Right stick (snap) | Mouse |
| Place a measuring point | Right trigger | Left click |
| Cancel the open measurement | A | Right click |
| Clear all measurements | B | C |

Measuring: aim the laser, place a start point, then an end point. The distance appears above the line.

| Option | Meaning |
|---|---|
| `-StartX= -StartY= -StartZ=` | Start position in cm |
| `-StartYaw= -StartPitch=` | Start view direction in degrees (pitch is desktop only) |
| `-NoGravity` | Do not follow the ground |
| `-MeasureDemo` | Add sample measurements on the test stage |
| `-AutoCapture=name [-AutoCaptureDelay=s]` | Save `Saved/AutoCapture/name.png` after a delay, then quit |

## Tests

```powershell
& "C:Program FilesEpic GamesUE_5.8EngineBinariesWin64UnrealEditor-Cmd.exe" "$PWDSplatWalk.uproject" -ExecCmds="Automation RunTests SplatWalk; Quit" -unattended -nullrhi
```

## Layout

| Path | Role |
|---|---|
| `Source/SplatWalk` | Game module that wires the plugins together |
| `Plugins/SplatMeasure` | Laser pointer and point-to-point measuring |
