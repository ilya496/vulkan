# Vulkan renderer

A small Vulkan renderer in C++17 for Linux. It draws OBJ models lit by moving
point lights.

## Build and run

You need a GPU driver with Vulkan support and these packages. GLFW and
tinyobjloader are included in `libs/`, so you don't have to install them.

**Ubuntu / Debian**

```sh
sudo apt install git g++ make cmake pkg-config glslc libvulkan-dev libglm-dev \
  libwayland-dev libxkbcommon-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

**Fedora**

```sh
sudo dnf install git gcc-c++ make cmake pkgconf-pkg-config glslc vulkan-loader-devel glm-devel \
  wayland-devel libxkbcommon-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel
```

**Arch**

```sh
sudo pacman -S --needed git base-devel cmake shaderc vulkan-headers vulkan-icd-loader glm \
  wayland libxkbcommon libxrandr libxinerama libxcursor libxi
```

Then:

```sh
git clone https://github.com/ilya496/vulkan.git
cd vulkan
make
./main
```

Run `./main` from the project folder, because it loads `shaders/` and `models/`
from there.

GLFW is built with support for X11, Wayland or both, depending on which
development packages are installed. After installing the other one, run
`make clean && make`.

Vulkan validation layers are used if they are installed
(`vulkan-validationlayers` on Ubuntu and Debian, `vulkan-validation-layers` on
Fedora and Arch).

## Controls

| Keys | Action |
| --- | --- |
| W A S D | Move |
| E / Q | Move up / down |
| Arrow keys | Look around |
