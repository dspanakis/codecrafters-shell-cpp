#include <iostream>
#include <cstdlib>
#include "executor.h"
#include "io.h"
#include "parser.h"
#include "readline_utils.h"

int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  initialize_history_file();

  while (true) {
    char* res = read_by_line();

    ParsedPipeline pipeline = parsePipeline(res);
    free(res);
    Result result = executePipeline(pipeline);
    if (!result.success) {
      std::cout << result.message << std::endl;
    }
  }

}
