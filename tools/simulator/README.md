# CPU desktop simulator

Build from the repository root with CMake 3.16 or later and a C++17 compiler.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/tools/simulator/scene_sim tools/simulator/frames
~~~

For Visual Studio use build/tools/simulator/Release/scene_sim.exe. For MinGW on Windows add -G "MinGW Makefiles" to the configure command.

The optional directory argument selects the output folder. The simulator writes 160 numbered PPM frames at 50 ms intervals and five named stills. Matching files are overwritten. The demo taps A every 2.5 seconds to show all three modes. On the device, tap A to change modes yourself.

On Windows, run ./tools/simulator/make_images.ps1 in PowerShell with ImageMagick 7 on PATH to generate the GIF and PNGs in docs/images.

The tests cover mode changes and pause and resume, deterministic frames, palette cycling, byte order, partial strips, buffer guards and both output sizes.
