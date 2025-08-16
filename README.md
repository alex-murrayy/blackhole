# Black Hole Simulation

A real-time 3D black hole simulation with gravitational lensing, accretion disk visualization, and spacetime curvature effects using OpenGL and compute shaders.

## 🎯 Features

- **3D Black Hole Visualization**: Realistic rendering of Sagittarius A* with proper Schwarzschild geometry
- **Gravitational Lensing**: Ray-traced gravitational lensing effects using compute shaders
- **Accretion Disk**: Simulated accretion disk with proper relativistic effects
- **Spacetime Grid**: Visual representation of spacetime curvature around the black hole
- **Interactive Camera**: Orbital camera system with zoom and rotation controls
- **Gravity Simulation**: N-body gravitational physics simulation
- **Cross-platform**: Works on Windows, macOS, and Linux

## 🎮 Controls

- **Left Mouse**: Orbit camera around the black hole
- **Mouse Wheel**: Zoom in/out
- **Right Mouse**: Toggle gravity simulation
- **G Key**: Toggle gravity simulation on/off

## 🛠️ Building Requirements

- C++ Compiler supporting C++17 or newer
- CMake 3.21+
- Vcpkg package manager
- Git
- OpenGL 4.1+ compatible graphics card
- GLEW, GLFW3, and GLM libraries

## 📦 Installation & Build

1. **Clone the repository**
   ```bash
   git clone https://github.com/YOUR_USERNAME/black_hole.git
   cd black_hole
   ```

2. **Install dependencies with Vcpkg**
   ```bash
   vcpkg install
   ```

3. **Get the vcpkg cmake toolchain file path**
   ```bash
   vcpkg integrate install
   ```
   This will output something like: `CMake projects should use: "-DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake"`

4. **Create build directory and configure**
   ```bash
   mkdir build
   cd build
   cmake .. -DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
   ```

5. **Build the project**
   ```bash
   make
   ```

6. **Run the simulation**
   ```bash
   ./BlackHole3D
   ```

## 🏗️ Project Structure

- `black_hole.cpp` - Main 3D simulation with OpenGL rendering
- `geodesic.comp` - Compute shader for ray-tracing gravitational lensing
- `grid.vert/frag` - Shaders for spacetime grid visualization
- `2D_lensing.cpp` - 2D gravitational lensing demonstration
- `CMakeLists.txt` - Build configuration

## 🔬 Technical Details

### Rendering Pipeline
- **Compute Shader**: GPU-accelerated ray-tracing for gravitational lensing
- **Uniform Buffer Objects (UBOs)**: Efficient data transfer to GPU
- **Vertex/Fragment Shaders**: Grid and texture rendering
- **OpenGL 4.1**: Modern OpenGL with compute shader support

### Physics Simulation
- **Schwarzschild Geometry**: Relativistic spacetime calculations
- **Geodesic Equations**: Ray-tracing through curved spacetime
- **N-body Gravity**: Multi-object gravitational interactions
- **Accretion Disk**: Realistic disk rendering with proper physics

### Performance Optimizations
- **Dynamic Resolution**: Lower resolution during camera movement
- **GPU Compute**: Heavy calculations offloaded to GPU
- **Efficient Memory Management**: Proper UBO usage and texture management

## 🎥 Demo Video

For a detailed explanation of how the code works, check out the original creator's video: [Black Hole Simulation Code Explanation](https://www.youtube.com/watch?v=8-B6ryuBkCM)

## 🤝 Contributing

Contributions are welcome! Please feel free to submit a Pull Request.

## 📄 License

This project is based on the original work by [kavan010](https://github.com/kavan010/black_hole).

## 🙏 Acknowledgments

**Original Creator**: [kavan010](https://github.com/kavan010/black_hole) - This project is a fork and improvement of their excellent black hole simulation work.

The original project has been enhanced with:
- Improved camera controls and positioning
- Better grid scaling and visualization
- Enhanced gravity simulation with proper time steps
- Cross-platform compatibility improvements
- Updated build system and documentation

## 🔗 Links

- [Original Repository](https://github.com/kavan010/black_hole)
- [Original Demo Video](https://www.youtube.com/watch?v=8-B6ryuBkCM)

---

**Note**: This is a fork of the original black hole simulation project by [kavan010](https://github.com/kavan010/black_hole). All original work and credit goes to them. This fork includes various improvements and fixes for better cross-platform compatibility and user experience.
