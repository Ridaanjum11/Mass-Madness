# 🎮 MassMadness

A sophisticated **C++ agent-based crowd simulation** with real-time graphics rendering using SFML 3.0.2. Watch as dynamic agents interact, make autonomous decisions, and create emergent behaviors in a visual sandbox environment.

![Status](https://img.shields.io/badge/status-active-brightgreen)
![Language](https://img.shields.io/badge/language-C%2B%2B17-blue)
![Platform](https://img.shields.io/badge/platform-Windows-lightgrey)
![SFML](https://img.shields.io/badge/SFML-3.0.2-brightgreen)

## 🌟 Features

- **🤖 Agent-Based Simulation** — Autonomous agents with independent AI behaviors, decision-making systems, and social interactions
- **🎨 Real-time Graphics** — SFML-powered 2D rendering with smooth animations and visual feedback
- **👥 Crowd Dynamics** — Simulate realistic crowd movement, emergent group behaviors, and complex interactions
- **🏗️ Modular Architecture** — Clean separation between Agent logic, Simulation engine, and Graphics rendering
- **⚙️ Configurable Difficulty** — Multiple difficulty levels (EASY, MEDIUM, HARD) with adjustable AI parameters
- **🔧 Windows Native Build** — Optimized compilation with MinGW g++ and native Windows support

## 📋 Requirements

| Requirement | Version | Details |
|------------|---------|---------|
| **Compiler** | C++17+ | MinGW g++ or MSVC |
| **SFML** | 3.0.2 | Graphics library for rendering |
| **OS** | Windows | Windows 10/11 (64-bit recommended) |
| **Build Tool** | PowerShell/CMD | For running build scripts |

## 🚀 Quick Start

### Step 1: Install Dependencies

#### Option A: Using Windows Package Manager
```powershell
winget install MinGW
```

#### Option B: Manual Installation
1. Download [MinGW-w64](https://www.mingw-w64.org/)
2. Add to system PATH

### Step 2: Install SFML 3.0.2

1. Download from [SFML GitHub Releases](https://github.com/SFML/SFML/releases/tag/3.0.2)
   - **Recommended**: `SFML-3.0.2-windows-gcc-13.2.0-mingw-64-bit.zip`
   
2. Extract to: **`C:\SFML-3.0.2`**

3. Verify installation:
   ```powershell
   Test-Path "C:\SFML-3.0.2\include\SFML\Graphics.hpp"
   ```
   Should return: `True`

### Step 3: Build & Run

```powershell
cd MassMadness
.\build.bat
```

The executable will launch automatically! 🎮

## 📁 Project Structure

```
MassMadness/
├── 📄 README.md              # Project documentation
├── 📄 SFML_SETUP.md          # Detailed SFML installation guide
├── 🔨 build.bat              # Windows build script
├── 🔧 setup-sfml.bat         # SFML configuration helper
│
├── 📦 include/               # Header files
│   ├── Agent.h              # Agent entity definition & AI logic
│   ├── Simulation.h         # Simulation engine & game logic
│   └── Graphics.h           # Rendering system & visualization
│
├── 💻 src/                   # Implementation files
│   ├── main.cpp             # Application entry point
│   ├── Agent.cpp            # Agent behavior implementation
│   ├── Simulation.cpp       # Game loop & simulation logic
│   ├── Graphics.cpp         # Rendering implementation
│   └── console_main.cpp     # Console/debug interface
│
├── 🎨 assets/                # Game assets & resources
└── 🏗️ build/                 # Build output directory
```

## 🏗️ Building

### On Windows with build.bat

1. Update paths in `build.bat` if SFML location differs:
   ```batch
   set SFML=D:\tools\SFML-3.0.2  (change to your SFML path)
   ```

2. Run the build script:
   ```powershell
   .\build.bat
   ```

3. The script will:
   - Compile source files with g++
   - Copy SFML DLL files to the working directory
   - Automatically launch the executable

### Manual Compilation (Visual Studio Code)

Press **Ctrl+Shift+B** to run the configured build task (requires `.vscode/tasks.json`).

### Manual Compilation (Command Line)

```bash
g++ -fopenmp -std=c++17 -O2 ^
    src/main.cpp src/Agent.cpp src/Simulation.cpp src/Graphics.cpp ^
    -I include ^
    -I "D:/SFML-3.0.2/include" ^
    -L "D:/SFML-3.0.2/lib" ^
    -lsfml-graphics -lsfml-window -lsfml-system ^
    -o MassMadness.exe
```

Then copy SFML DLLs:
```powershell
copy "D:/SFML-3.0.2/bin/sfml-graphics-3.dll" .
copy "D:/SFML-3.0.2/bin/sfml-window-3.dll" .
copy "D:/SFML-3.0.2/bin/sfml-system-3.dll" .
```

## Running

After building, launch the executable:
```powershell
.\MassMadness.exe
```

The `build.bat` script automatically runs the program upon successful compilation.

## Development

### Build Flags

- `-fopenmp` — OpenMP support for parallel processing
- `-std=c++17` — C++17 standard
- `-O2` — Optimization level (balanced speed/compile time)

### Linking

Linked against SFML libraries:
- `sfml-graphics` — 2D graphics
- `sfml-window` — Window and input handling
- `sfml-system` — System utilities

## 🎮 Usage & Features

### Game Mechanics

The simulation creates an interactive environment where:

1. **Agents** spawn with individual AI personalities and behaviors
2. **Decision Making** — Agents respond to environmental stimuli and neighboring agents
3. **Interaction Systems** — Agents form groups, chase, flee, and collaborate
4. **Difficulty Levels**:
   - 🟢 **EASY** — Slower agents (0.80x speed), more forgiving AI
   - 🟡 **MEDIUM** — Balanced gameplay (1.00x speed)
   - 🔴 **HARD** — Aggressive AI (1.25x speed), complex strategies

### Controls

| Key | Action |
|-----|--------|
| `ESC` | Exit/Pause menu |
| `MOUSE` | Interact with simulation |
| `SPACE` | Start/Resume simulation |

## 🏗️ Architecture

### Core Components

#### 1. **Agent System** (`Agent.h/.cpp`)
- Autonomous entity with independent state
- AI decision-making and behavior trees
- Collision detection and interaction
- Position, velocity, and acceleration tracking
- Team/group affiliations

#### 2. **Simulation Engine** (`Simulation.h/.cpp`)
- Main game loop and update logic
- Agent lifecycle management
- Physics and collision resolution
- Difficulty configuration
- Game state management

#### 3. **Graphics System** (`Graphics.h/.cpp`)
- SFML-based 2D rendering
- Agent visualization
- UI and HUD elements
- Camera and viewport management
- Real-time visual feedback

### Data Flow

```
┌─────────────┐
│   Graphics  │  ◄─── User Input
│   (Render)  │
└──────┬──────┘
       │
       ▼
┌─────────────────────┐
│  Simulation Engine  │  ◄─── Game Logic
│  (Update/Physics)   │       & Collision
└──────┬──────────────┘
       │
       ▼
┌──────────────────────┐
│ Agents & AI Systems  │  ◄─── Behavior
│ (Decide/Interact)    │       & Decision
└──────────────────────┘
```

## 🔧 Building for Different Configurations

### Release Build (Optimized)
```batch
g++ -fopenmp -std=c++17 -O3 ^
    src/main.cpp src/Agent.cpp src/Simulation.cpp src/Graphics.cpp ^
    -I include -I "C:\SFML-3.0.2\include" ^
    -L "C:\SFML-3.0.2\lib" ^
    -lsfml-graphics -lsfml-window -lsfml-system ^
    -o MassMadness.exe
```

### Debug Build (Development)
```batch
g++ -fopenmp -std=c++17 -g -O0 ^
    src/main.cpp src/Agent.cpp src/Simulation.cpp src/Graphics.cpp ^
    -I include -I "C:\SFML-3.0.2\include" ^
    -L "C:\SFML-3.0.2\lib" ^
    -lsfml-graphics -lsfml-window -lsfml-system ^
    -o MassMadness_Debug.exe
```

## 📊 Performance

| Aspect | Specs |
|--------|-------|
| **Agents** | Hundreds to thousands |
| **Update Rate** | 60+ FPS (on modern hardware) |
| **Rendering** | Hardware-accelerated with SFML |
| **Memory** | ~50-200 MB depending on agent count |

## 🐛 Troubleshooting

### Build Fails: "SFML not found"
- Verify SFML installation path in `build.bat`
- Ensure include files exist at `${SFML}/include/SFML`
- Check library files exist at `${SFML}/lib`
- Run `setup-sfml.bat` for automatic configuration

### DLL Not Found at Runtime
- Ensure `sfml-*.dll` files are in the same directory as `.exe`
- `build.bat` copies them automatically; if using manual compilation, copy them manually
- Check PATH includes SFML bin directory

### Compilation Errors
- Verify MinGW g++ is in PATH: `g++ --version`
- Check C++17 is supported: `g++ -std=c++17 --version`
- Ensure OpenMP is available: `g++ -fopenmp --version`

### Performance Issues
- Reduce number of agents in simulation
- Disable graphics effects if needed
- Run in Release mode (`-O3` optimization flag)
- Check GPU drivers are up to date

## 🤝 Contributing

Contributions are welcome! Please:

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

## 📄 License

This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.

## 👨‍💻 Author & Credits

- **Created by**: Rida Anjum
- **Library**: SFML 3.0.2 (Simple and Fast Multimedia Library)
- **Compiler**: MinGW g++ (GCC)
- **Language**: C++17

## 📞 Support & Feedback

For issues, questions, or suggestions:
- Open an [Issue](https://github.com/Ridaanjum11/Mass-Madness/issues)
- Check existing documentation in [SFML_SETUP.md](SFML_SETUP.md)
- Review build scripts for platform-specific details

---

**Last Updated**: May 2026 | **Status**: Active Development | **Version**: 1.0.0

