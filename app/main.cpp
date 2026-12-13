#include "Renderer/Application.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <format>
#include <array>
#include <concepts>
#include <iostream>
#include <random>
#include <ranges>
#include <cmath>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

constexpr int seed = 0;
constexpr int N = 6;
constexpr int Dim = (1 << N) + 1; // 9 for N = 3
constexpr int Dim2 = Dim * Dim;
// constexpr float h = 0.5f;

bool isInBound(int x, int y){
  if (x < 0 || y < 0 || x >= Dim || y >= Dim) {
    return false;
  }
  return true;
}

constexpr int idx(int x, int y) {
  return x + Dim * y;
};

void printField(std::array<int, Dim2> const& arr) {
  constexpr int w = 5;   // characters per cell, enough for "-128" plus a space

  std::cout << std::format("{:>{}}", "", w) << " ";   // empty corner
  for (int x = 0; x < Dim; ++x) {
    std::cout << std::format("{:>{}}", x, w);
  }
  std::cout << "\n" << std::string(w, ' ') << "+" << std::string(w * Dim, '-') << "\n";

  for (int y = 0; y < Dim; ++y) {
    std::cout << std::format("{:>{}}", y, w) << "|";
    for (int x = 0; x < Dim; ++x) {
      std::cout << std::format("{:>{}}", arr[idx(x, y)], w);
    }
    std::cout << "\n";
  }
  std::cout << "\n";
}

void printHeightmap(std::array<int, Dim2> const& arr) {
  constexpr std::string_view shades[] = { "  ", "░░", "▒▒", "▓▓", "██" };
  auto [lo, hi] = std::ranges::minmax(arr);

  for (int y = 0; y < Dim; ++y) {
    for (int x = 0; x < Dim; ++x) {
      int level = (hi == lo) ? 0 : (arr[idx(x, y)] - lo) * 4 / (hi - lo);
      std::cout << shades[level];
    }
    std::cout << "\n";
  }
  std::cout << "\n";
}

int average(std::integral auto... values) {
  static_assert(sizeof...(values) > 0, "average() needs at least one value");
  return (values + ...) / static_cast<int>(sizeof...(values));
}

std::array<int, 4> getDiaStepCorners(int x, int y, int length){
  std::array<int, 4> val{};
  int i = 0;
  for(const auto& xx :{x-length, x+length}){
    for(const auto& yy :{y-length, y+length}){
      val[i++] = idx(xx,yy);
    }
  }

  return val;
}


std::array<int, 4> getSquareStepCorners(int x, int y, int length){
  std::array<int, 4> val{};
  int i = 0;
  for(const auto& xx :{x-length, x+length}){
    if(isInBound(xx, y)){
      val[i++] = idx(xx,y);
    } else {
      val[i++] = -1;
    }
  }
  for(const auto& yy :{y-length, y+length}){
   if(isInBound(x, yy)){
      val[i++] = idx(x, yy);
    } else {
      val[i++] = -1;
    }
  }

  return val;
}

int getAverageSquareStep(int x, int y, int length, std::array<int, Dim2> const& field){
  auto arr = getSquareStepCorners(x, y, length);
  auto valid = arr | std::views::filter([](int i) { return i >= 0; });
  auto values = valid | std::views::transform([&](int i) { return field[i]; });
  int count = static_cast<int>(std::ranges::distance(valid));
  return std::accumulate(values.begin(), values.end(), 0) / count;
}

int getAverageDiaStep(int x, int y, int length, std::array<int, Dim2> const& field){
  auto arr = getDiaStepCorners(x, y, length);
  auto values = arr | std::views::transform([&](int i) { return field[i]; });
  return std::accumulate(values.begin(), values.end(), 0) / static_cast<int>(arr.size());
}

int main() {

  // std::random_device dev;
	std::mt19937 rng(seed);
  int range = 128;
  auto randomOffset = [&rng](int range) {
    std::uniform_int_distribution<int> dist(-range, range);
    return dist(rng);
  };


	std::cout << "Doing some Dimond Square testing\n";

  int length = Dim - 1;
  int stepsize = length/2;

  std::array<int, Dim2> field{};
	// init field
  field[idx(0,0)]           = randomOffset(range);
  field[idx(length,0)]      = randomOffset(range);
  field[idx(0,length)]      = randomOffset(range);
  field[idx(length,length)] = randomOffset(range);

  while(stepsize >= 1){
    // Diamond step
    for(int x = stepsize; x < length; x += 2*stepsize) {
      for(int y = stepsize; y < length; y += 2*stepsize) {
        field[idx(x,y)] = getAverageDiaStep(x,y, stepsize, field) + randomOffset(range);
      }
    }

    // square step
    for(int x = 0; x <= length; x += 2*stepsize) {
      for(int y = stepsize; y <= length; y += 2*stepsize) {
        field[idx(x,y)] = getAverageSquareStep(x,y, stepsize, field) + randomOffset(range);
        field[idx(y,x)] = getAverageSquareStep(y,x, stepsize, field) + randomOffset(range);
      }
    }

    range /= 2;
    stepsize /= 2;
  }

  printHeightmap(field);

//   Application app;

//   if (!app.Initialize()) {
//     return 1;
//   }

// #ifdef __EMSCRIPTEN__
//   // Equivalent of the main loop when using Emscripten:
//   auto callback = [](void *arg) {
//     //                   ^^^ 2. We get the address of the app in the callback.
//     Application *pApp = reinterpret_cast<Application *>(arg);
//     //                  ^^^^^^^^^^^^^^^^ 3. We force this address to be
//     //                  interpreted
//     //                                      as a pointer to an Application
//     //                                      object.
//     pApp->MainLoop(); // 4. We can use the application object
//   };
//   emscripten_set_main_loop_arg(callback, &app, 0, true);
// //                                     ^^^^ 1. We pass the address of our
// //                                     application object.
// #else  // __EMSCRIPTEN__
//   while (app.IsRunning()) {
//     app.MainLoop();
//   }
// #endif // __EMSCRIPTEN__

//   app.Terminate();

  return 0;
}
