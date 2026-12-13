#pragma once

#include <array>
#include <algorithm>
#include <iostream>
#include <vector>
#include <random>
#include <ranges>


struct Point {
  int x;
  int y;
};

static std::array<Point, 4> diagonal = {{{+1,+1}, {+1,-1}, {-1,+1}, {-1,-1}}}; // the four diagonal directions
static std::array<Point, 4> axis = {{{+1,0}, {-1,0}, {0,+1}, {0,-1}}}; // the four axis directions

class DiamondSquare {
  public:
    explicit DiamondSquare(int n) : dim((1 << n) + 1), field(dim * dim) {}

    void initRNG(int seed = 0){
      rng.seed(seed);
    }

    int randomOffset(int range) {
      std::uniform_int_distribution<int> dist{-range, range};
      return dist(rng);
    }

    bool isInBound(int x, int y){
      if (x < 0 || y < 0 || x >= dim || y >= dim) {
        return false;
      }
      return true;
    }

    std::vector<Point> getDiaStepIdx(int stepsize){
      std::vector<Point>vecIdx{};
      for(int x = stepsize; x < dim -1; x += 2*stepsize){
        for(int y = stepsize; y < dim -1; y += 2*stepsize){
          vecIdx.emplace_back(idx(x, y));
        }
      }
      return vecIdx;
    }

    std::vector<Point> getSquareStepIdx(int stepsize){
      std::vector<Point>vecIdx{};
      for(int x = stepsize; x < dim -1; x += 2*stepsize){
        for(int y = stepsize; y < dim -1; y += 2*stepsize){
          vecIdx.emplace_back(idx(x, y));
        }
      }
      return vecIdx;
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

    void initField(){
      field[idx(0,0)]         = randomOffset(range);
      field[idx(dim-1,0)]     = randomOffset(range);
      field[idx(0,dim-1)]     = randomOffset(range);
      field[idx(dim-1,dim-1)] = randomOffset(range);
    }

    void fillField(){
      int stepsize = (dim-1)/2;
      while(stepsize >= 1){
        // Diamond step
        for(int x = stepsize; x < dim-1; x += 2*stepsize) {
          for(int y = stepsize; y < dim-1; y += 2*stepsize) {
            field[idx(x,y)] = std::clamp(getAverageDiaStep(x,y, stepsize, field) + randomOffset(range),-128, 128);
          }
        }

        // square step
        for(int x = 0; x <= dim-1; x += 2*stepsize) {
          for(int y = stepsize; y <= dim-1; y += 2*stepsize) {
            field[idx(x,y)] = getAverageSquareStep(x,y, stepsize, field) + randomOffset(range);
            field[idx(y,x)] = getAverageSquareStep(y,x, stepsize, field) + randomOffset(range);
          }
        }

        range /= 2;
        stepsize /= 2;
      }
    }

    void printHeightmap() {
      constexpr std::string_view shades[] = { "  ", "░░", "▒▒", "▓▓", "██" };
      auto [lo, hi] = std::ranges::minmax(field);

      for (int y = 0; y < dim; ++y) {
        for (int x = 0; x < dim; ++x) {
          int level = (hi == lo) ? 0 : (field[idx(x, y)] - lo) * 4 / (hi - lo);
          std::cout << shades[level];
        }
        std::cout << "\n";
      }
      std::cout << "\n";
    }

    void setRange(int value){
      range = value;
    }

    int getRange(){
      return range;
    }
  private:
    int idx(int x, int y) {
      return x + dim * y;
    };

    int dim;
    int range{128};
    std::mt19937 rng{};
    std::vector<int> field;
  };
