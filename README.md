# TUGASAKHIR1 - 3D Graphics Application

A modern OpenGL-based 3D graphics application with model loading, camera control, and lighting.

## Features

- **OpenGL 3.3 Core Profile**: Modern graphics rendering
- **Assimp Model Loading**: Load 3D models from various formats
- **Camera System**: Free-look camera with keyboard and mouse input
- **Lighting**: Basic Phong lighting with diffuse, specular, and ambient components
- **Shader System**: Modular vertex and fragment shaders
- **Texture Support**: Load and render textured models

## Project Structure

```
TUGASAKHIR1/
├── src/
│   ├── main.cpp              # Main application
│   ├── glad.c                # OpenGL loader
│   ├── shader.h              # Shader class
│   ├── camera.h              # Camera class
│   ├── model.h               # Model loader class
│   ├── shaders/
│   │   ├── vertex.glsl       # Vertex shader
│   │   └── fragment.glsl     # Fragment shader
│   └── Objek/                # 3D model files
├── include/
│   ├── glad/
│   ├── GLFW/
│   ├── KHR/
│   └── stb/
├── lib/                      # GLFW libraries
├── CMakeLists.txt           # CMake build configuration
├── build.bat                # Windows build script
└── README.md
```

## Build Instructions

### Windows (Visual Studio)

1. Install dependencies:
   - Visual Studio 2022 (or later)
   - CMake 3.10+
   - Vcpkg (optional, for dependency management)

2. Run the build script:
   ```bash
   build.bat
   ```

3. Or manually with CMake:
   ```bash
   mkdir build
   cd build
   cmake -G "Visual Studio 17 2022" ..
   cmake --build . --config Release
   ```

### Linux/Mac

```bash
mkdir build
cd build
cmake ..
make
```

## Controls

- **W/A/S/D**: Move forward/left/backward/right
- **Space**: Move up
- **Ctrl**: Move down
- **Mouse**: Look around (hold right-click to enable mouse capture)
- **Scroll**: Zoom in/out
- **ESC**: Exit

## Dependencies

- **GLFW3**: Window creation and input handling
- **GLAD**: OpenGL function loader
- **GLM**: Mathematics library for graphics
- **Assimp**: Model loading
- **stb_image**: Image loading for textures

## Model Loading

The application attempts to load 3D models from these locations:

```
src/Objek/server-room/source/
src/Objek/data-center-rack/source/
src/Objek/network-server-rack/source/
```

Supported formats (via Assimp): `.obj`, `.fbx`, `.dae`, `.blend`, `.3ds`, etc.

## Shader System

### Vertex Shader
- Handles vertex transformations
- Calculates normal vectors
- Passes data to fragment shader

### Fragment Shader
- Implements Phong lighting model
- Samples diffuse and specular textures
- Calculates final pixel color

## Camera Class

The `Camera` class provides:
- Free-look camera movement
- Mouse and keyboard input handling
- Zoom functionality
- Euler angle-based rotation

Usage:
```cpp
Camera camera(glm::vec3(0.0f, 1.5f, 3.0f));

// In update loop
camera.ProcessKeyboard(FORWARD, deltaTime);
camera.ProcessMouseMovement(xOffset, yOffset);

glm::mat4 view = camera.GetViewMatrix();
```

## Model Class

The `Model` class:
- Loads 3D models using Assimp
- Manages meshes and textures
- Renders models with proper material properties

Usage:
```cpp
Model model("path/to/model.obj");

// In render loop
shader.use();
model.Draw(shader);
```

## Shader Class

The `Shader` class:
- Compiles vertex and fragment shaders
- Links shader programs
- Provides uniform variable setters

Usage:
```cpp
Shader shader("vertex.glsl", "fragment.glsl");
shader.use();
shader.setMat4("projection", projectionMatrix);
shader.setVec3("lightPos", lightPosition);
```

## Troubleshooting

### Models not loading
- Check that model files exist at specified paths
- Ensure file extensions are supported by Assimp
- Check console output for specific error messages

### Black screen
- Verify shader files exist at `src/shaders/`
- Check that models are being loaded
- Ensure camera is positioned correctly

### Compilation errors
- Ensure all dependencies are installed
- Check that include paths are correct
- Verify GLM and Assimp are installed system-wide or in vcpkg

## Future Improvements

- [ ] Shadow mapping
- [ ] Normal mapping
- [ ] Parallax occlusion mapping
- [ ] Skybox rendering
- [ ] Particle system
- [ ] Post-processing effects
- [ ] UI system
- [ ] Animation support
- [ ] Performance optimization

## License

Educational project for graphics programming course.
