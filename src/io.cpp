#include "io.h"

#include <iostream>

std::string read() {
  std::string input;
  std::getline(std::cin, input);
  return input;
}
