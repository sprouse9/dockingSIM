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



