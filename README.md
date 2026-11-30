# MetalNES
Transistor level NES-001 simulation. Builds on OSX and Linux. No MMU support.

Only possible due to the tremendous efforts of [Visual2C02](https://wiki.nesdev.org/w/index.php/Visual_2C02) and [Visual2A03](http://www.qmtpro.com/~nes/chipimages/visual2a03/). 

Added support chips for main board. Support voltage ladders for composite output and audio. Needs lots of optimization.

<img width="1191" alt="MetalNES-Screen1" src="https://user-images.githubusercontent.com/904052/155648218-39b8e5b4-b89a-47b0-b9e9-ca1e94e74c80.png">

## Linux

The Linux build uses SDL2, GLEW and OpenGL. With Nix, enter the provided shell first:

```sh
nix-shell --run 'cmake -B build && cmake --build build -j'
./build/MetalNes nes-test-roms/instr_misc/rom_singles/01-abs_x_wrap.nes
```

Without Nix, install the SDL2 and GLEW development packages for your distribution, then run:

```sh
cmake -B build && cmake --build build -j
```

Run from the repository root so the emulator can find `data/` and its ROMs.


