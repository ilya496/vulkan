# Vulkan renderer

A small Vulkan renderer in C++17 for Linux and macOS. It draws OBJ models lit by moving
point lights.

## Build and run

You need a GPU driver with Vulkan support and these packages. GLFW, GLM and
tinyobjloader are included in `libs/`, so you don't have to install them.

**Ubuntu / Debian**

```sh
sudo apt install git g++ make cmake pkg-config glslc libvulkan-dev \
  libwayland-dev libxkbcommon-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

**Fedora**

```sh
sudo dnf install git gcc-c++ make cmake pkgconf-pkg-config glslc vulkan-loader-devel \
  wayland-devel libxkbcommon-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel
```

**Arch**

```sh
sudo pacman -S --needed git base-devel cmake shaderc vulkan-headers vulkan-icd-loader \
  wayland libxkbcommon libxrandr libxinerama libxcursor libxi
```

**macOS** (with [Homebrew](https://brew.sh))

```sh
xcode-select --install
brew install cmake shaderc vulkan-headers vulkan-loader molten-vk
```

macOS has no Vulkan driver of its own. MoltenVK provides one on top of Metal.

Then:

```sh
git clone https://github.com/ilya496/vulkan.git
cd vulkan
make
./main
```

Run `./main` from the project folder, because it loads `shaders/` and `models/`
from there.

On Linux, GLFW is built with support for X11, Wayland or both, depending on which
development packages are installed. After installing the other one, run
`make clean && make`.

Vulkan validation layers are used if they are installed
(`vulkan-validationlayers` on Ubuntu, Debian and Homebrew,
`vulkan-validation-layers` on Fedora and Arch).

## Controls

| Keys | Action |
| --- | --- |
| W A S D | Move |
| E / Q | Move up / down |
| Arrow keys | Look around |
