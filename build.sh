#!/usr/bin/env bash

set -euo pipefail

cd "$(dirname "$0")"

echo "Building Breakout..."

g++ -std=c++11 \
  program.cpp game.cpp game_level.cpp game_object.cpp \
  sprite_renderer.cpp shader.cpp resource_manager.cpp texture.cpp \
  particle_generator.cpp post_processor.cpp ball_object.cpp power_up.cpp audio_engine.cpp \
  text_renderer.cpp \
  includes/SOIL.c includes/image_DXT.c includes/image_helper.c includes/stb_image_aug.c \
  -I/opt/homebrew/include/freetype2 -Iincludes -I. \
  -DSTBI_NO_DDS -DGL_SILENCE_DEPRECATION \
  -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo -framework OpenAL \
  -L/opt/homebrew/lib -I/opt/homebrew/include \
  -lglfw -lGLEW -lfreetype \
  -o breakout

echo "Build complete. Run ./breakout from this directory."


