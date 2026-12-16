DockingSIM is an interactive 3D spacecraft docking simulator developed using 
- Linux
- C++
- OpenGL
- GLFW
- GLM
- Dear ImGui

The project explores real-time 3D rendering, spatial transformations, spacecraft maneuvering, thruster-based controls, and docking alignment. An interactive graphical interface provides control over spacecraft movement and displays simulation data in real time.

This is an ongoing personal project driven by my interest in C++ programming, computer graphics, mathematics, and simulation software.

Keyboard controls allow the user to maneuver a cone-shaped spacecraft as it approaches a docking station. Future development will include a 3D space station model with a circular docking port. 

The simulator will support both manual and automated docking, allowing users to control spacecraft alignment and maneuvering directly or rely on automated guidance and control algorithms.

<img src="images/image1.png" alt="main_image" width="800"/>

Boiler Plate Code for new OpenGL projects


1) Edit the CMakeLists.txt and rename the project.


2) Run the cmake. It will create the \build folder:

cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_C_COMPILER=clang \
  -DCMAKE_CXX_COMPILER=clang++

3) After that, your normal loop is only:

	cmake --build build
	./build/boilerplate


To do a clean rebuild once:

rm -rf build



