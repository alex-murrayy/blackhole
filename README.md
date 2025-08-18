# Black Hole Simulation - Refactored Version

## Overview

This is a refactored version of the black hole simulation that demonstrates gravitational lensing effects using OpenGL. The code has been completely restructured to be more maintainable, modular, and easier to understand.

## Project Structure

```
blackhole/
├── include/                    # Header files
│   ├── Constants.h            # All configuration constants
│   ├── Camera.h               # Camera system
│   ├── BlackHole.h            # Black hole physics
│   ├── Physics.h              # Gravitational simulation
│   ├── GridRenderer.h         # Spacetime grid rendering
│   └── Engine.h               # OpenGL engine
├── src/                       # Source files
│   ├── main.cpp               # Entry point
│   ├── Camera.cpp             # Camera implementation
│   ├── BlackHole.cpp          # Black hole physics
│   ├── Physics.cpp            # Physics simulation
│   ├── GridRenderer.cpp       # Grid rendering
│   └── Engine.cpp             # Engine implementation
├── grid.vert                  # Grid vertex shader
├── grid.frag                  # Grid fragment shader
├── CMakeLists_refactored.txt  # Build configuration
└── README_REFACTORED.md       # This file
```

## Key Improvements

### 1. **Modular Architecture**

- **Camera**: Handles all camera logic and input processing
- **BlackHole**: Encapsulates black hole physics and properties
- **Physics**: Manages gravitational simulation and object interactions
- **GridRenderer**: Handles spacetime grid generation and rendering
- **Engine**: Manages OpenGL resources and window management

### 2. **Centralized Configuration**

- All magic numbers moved to `Constants.h`
- Easy to tune simulation parameters
- Clear documentation of what each constant does

### 3. **Separation of Concerns**

- Each class has a single, clear responsibility
- Physics calculations are isolated from rendering
- Input handling is separate from camera logic

### 4. **Better Error Handling**

- Proper initialization checks
- Clear error messages
- Graceful cleanup on exit

### 5. **Improved Maintainability**

- Clear class interfaces
- Consistent naming conventions
- Comprehensive comments

## Building the Project

### Prerequisites

- CMake 3.16 or higher
- OpenGL 4.1 or higher
- GLFW3
- GLEW
- GLM

### Build Instructions

1. **Create build directory:**

   ```bash
   mkdir build_refactored
   cd build_refactored
   ```

2. **Configure with CMake:**

   ```bash
   cmake -f ../CMakeLists_refactored.txt ..
   ```

3. **Build the project:**

   ```bash
   make
   ```

4. **Run the simulation:**
   ```bash
   ./BlackHoleRefactored
   ```

## Controls

- **Left Mouse Button**: Orbit camera around the black hole
- **Mouse Wheel**: Zoom in/out
- **Right Mouse Button**: Enable gravity simulation (hold)
- **G Key**: Toggle gravity simulation on/off

## Configuration

All simulation parameters can be easily modified in `include/Constants.h`:

### Camera Settings

```cpp
constexpr float DEFAULT_CAMERA_RADIUS = 1e10f;    // Distance from black hole
constexpr float CAMERA_ORBIT_SPEED = 0.005f;      // Mouse sensitivity
constexpr float CAMERA_FOV = 60.0f;               // Field of view
```

### Viewport Settings (Critical for Scaling)

```cpp
constexpr float DEFAULT_VIEWPORT_WIDTH = 10000.0f;   // World space width
constexpr float DEFAULT_VIEWPORT_HEIGHT = 7500.0f;   // World space height
```

### Grid Settings

```cpp
constexpr int GRID_SIZE = 50;                    // Number of grid lines
constexpr float GRID_SPACING = 5e10f;            // Distance between lines
```

### Physics Settings

```cpp
constexpr double SAGITTARIUS_A_MASS = 4.154e6 * SOLAR_MASS;  // Black hole mass
```

## Troubleshooting the Scaling Issue

The original "tiny in the corner" problem was caused by incorrect viewport scaling. In the refactored version:

1. **Viewport dimensions** are clearly defined in `Constants.h`
2. **Camera projection** uses proper near/far planes
3. **Grid spacing** is configurable and documented

To fix scaling issues:

- **Decrease** `DEFAULT_VIEWPORT_WIDTH` and `DEFAULT_VIEWPORT_HEIGHT` to zoom in
- **Increase** these values to zoom out
- **Adjust** `GRID_SPACING` to match the scale of your objects

## Benefits of Refactoring

1. **Easier Debugging**: Issues are isolated to specific classes
2. **Better Testing**: Each component can be tested independently
3. **Improved Performance**: Clear separation allows for optimization
4. **Enhanced Features**: Easy to add new functionality
5. **Code Reuse**: Components can be used in other projects

## Future Improvements

- Add unit tests for each class
- Implement configuration file loading
- Add more sophisticated physics models
- Create a GUI for real-time parameter adjustment
- Add support for multiple black holes
- Implement more advanced rendering techniques

## Comparison with Original

| Aspect           | Original                   | Refactored                 |
| ---------------- | -------------------------- | -------------------------- |
| File Count       | 1 massive file (794 lines) | 6 focused files            |
| Magic Numbers    | Scattered throughout       | Centralized in Constants.h |
| Responsibilities | Mixed together             | Clearly separated          |
| Maintainability  | Difficult                  | Easy                       |
| Debugging        | Hard to isolate issues     | Issues are localized       |
| Testing          | Impossible to test parts   | Each class testable        |
| Documentation    | Minimal                    | Comprehensive              |

The refactored version maintains all the original functionality while being much more maintainable and extensible.
