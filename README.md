# DockingSIM

<img src="images/solid.png" alt="DockingSIM Screenshot" width="800"/>

DockingSIM is an interactive 3D spacecraft docking simulator developed using:

- C++17
- OpenGL
- GLFW
- GLAD
- GLM
- Dear ImGui
- CMake

The project explores real-time 3D rendering, spatial transformations, spacecraft maneuvering, thruster-based controls, and docking alignment. An interactive graphical interface provides control over spacecraft movement and displays simulation data in real time.

<img src="images/wireframe.png" alt="DockingSIM Screenshot"/>

This is an ongoing personal project driven by my interest in C++ programming, computer graphics, mathematics, and simulation software.

Keyboard controls allow the user to maneuver a cone-shaped spacecraft as it approaches a docking station.

The simulator will support both manual and automated docking, allowing users to control spacecraft alignment and maneuvering directly or rely on automated guidance and control algorithms.

A CAD-like wireframe view and rotation option is available for inspection purposes while designing the spacestation.



## Docking Feature

<img src="images/docking.png" alt="DockingSIM Screenshot"/>



## Initial primitives and testing in early development stages

<img src="images/early stages.png" alt="DockingSIM Screenshot" width="400"/>
<img src="images/early stages2.png" alt="DockingSIM Screenshot" width="400"/>

The spacestation was designed using cylinder and rectangle primitives interconnected using slots. 
Each primitive has FWD, AFT, STBD, PORT properties. This allows us to "attach" each spacestation part correctly.







## Platform Compatibility

The project was originally developed on macOS using a Unix-style, terminal-based development workflow.

The CMake configuration has been updated to improve portability and automate dependency management.

- macOS: Successfully compiled and tested
- Windows: Planned
- Linux: Planned

## Build Requirements

- C/C++ compiler (Clang, GCC, or MSVC)
- CMake 3.20 or newer
- Git
- Make, Ninja, or another supported build tool
- Compatible OpenGL graphics driver and development SDK
- Internet connection for initial dependency retrieval

## Dependency Management

CMake uses FetchContent to automatically download and configure the following dependencies:

- GLFW 3.4
- GLM 1.0.1
- Dear ImGui (pinned to a specific Git commit)

The generated GLAD source code and headers are included in the repository.

OpenGL is located through CMake's platform-independent FindOpenGL module.

Manual installation of GLFW, GLM, and Dear ImGui is no longer required.

Downloaded dependencies are stored in:

    build/_deps/

## Building the Project

### 1. Clone the repository

Clone the repository and navigate to the project directory.

### 2. Configure the project

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
```

This step:

- Detects the operating system and compiler.
- Downloads and configures dependencies.
- Resolves library and header locations.
- Generates build instructions.

### 3. Compile and link

```bash
cmake --build build -j 4
```

The `-j 4` option permits up to four parallel compilation jobs.

### 4. Run the simulator

From the project root:

```bash
./build/dockingSIM
```

## Development Workflow

After the initial configuration, the normal development cycle is:

```bash
cmake --build build -j 4
./build/dockingSIM
```

Only modified source files and affected build targets are normally recompiled.

## Clean Rebuild

To perform a complete recompilation while preserving downloaded dependencies and CMake configuration:

```bash
cmake --build build --clean-first -j 4
```

## Complete Build Reset

If a complete reset of the build environment is necessary:

```bash
rm -rf build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j 4
```

Deleting the build directory also deletes the downloaded dependencies. CMake will retrieve them again during configuration.

## Version Control

The build directory should be excluded from Git using the following entry in `.gitignore`:

```gitignore
/build/
```

This prevents downloaded dependencies, compiled libraries, object files, executables, and generated build instructions from being committed to the repository.

## Future Development

- 3D space station model
- Circular docking port
- Improved spacecraft physics
- Automated guidance and docking algorithms
- Cross-platform Windows and Linux support
