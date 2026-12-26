# CPPFLAGS go to both compilers, so the app and tinyobj agree on TOBJ_* macros
CPPFLAGS = -Ilibs -Ilibs/glfw/include -DGLFW_INCLUDE_NONE -DTOBJ_ENABLE_FILE_IO
CXXFLAGS = -std=c++17 -O2 -Wall
CFLAGS = -std=c11 -O2
UNAME := $(shell uname -s)

SHADERS = $(wildcard $(addprefix shaders/*.,vert frag comp geom tesc tese))
SPV = $(SHADERS:=.spv)

TINYOBJ = libs/tiny_obj_c.o libs/tobj_tess.o

# GLFW is built from libs/glfw and linked statically, so it doesn't have to be
# installed.
GLFW = build/glfw/src/libglfw3.a

ifeq ($(UNAME),Darwin)
# Vulkan comes from Homebrew, whose folder isn't searched on Apple Silicon Macs
BREW := $(shell brew --prefix 2>/dev/null || echo /usr/local)
CPPFLAGS += -I$(BREW)/include
LDFLAGS = -L$(BREW)/lib -Wl,-rpath,$(BREW)/lib -lvulkan \
	-framework Cocoa -framework IOKit -framework QuartzCore -framework CoreFoundation
else
LDFLAGS = -lvulkan -ldl -lpthread -lrt -lm
# GLFW supports every window system whose development files are found
have = $(shell pkg-config --exists $(1) 2>/dev/null && echo ON || echo OFF)
GLFW_X11 = $(call have,x11 xext xrandr xinerama xcursor xi)
GLFW_WAYLAND = $(call have,wayland-client wayland-cursor wayland-egl xkbcommon)
GLFW_OPTIONS = -DGLFW_BUILD_X11=$(GLFW_X11) -DGLFW_BUILD_WAYLAND=$(GLFW_WAYLAND)
endif

main: *.cpp *.h $(TINYOBJ) $(GLFW) | $(SPV)
	g++ $(CPPFLAGS) $(CXXFLAGS) -o main *.cpp $(TINYOBJ) $(GLFW) $(LDFLAGS)

$(GLFW):
	@if [ "$(GLFW_X11) $(GLFW_WAYLAND)" = "OFF OFF" ]; then \
		echo "error: need pkg-config and the X11 or Wayland development files, see README.md"; \
		exit 1; \
	fi
	cmake -S libs/glfw -B build/glfw -DCMAKE_BUILD_TYPE=Release \
		-DBUILD_SHARED_LIBS=OFF -DGLFW_BUILD_EXAMPLES=OFF \
		-DGLFW_BUILD_TESTS=OFF -DGLFW_BUILD_DOCS=OFF -DGLFW_INSTALL=OFF \
		$(GLFW_OPTIONS)
	cmake --build build/glfw --parallel

libs/%.o: libs/%.c $(wildcard libs/*.h libs/*.inc)
	gcc $(CPPFLAGS) $(CFLAGS) -c $< -o $@

shaders/%.spv: shaders/%
	glslc $< -o $@

.PHONY: test clean

test: main
	./main

clean:
	rm -f main $(SPV) $(TINYOBJ)
	rm -rf build
