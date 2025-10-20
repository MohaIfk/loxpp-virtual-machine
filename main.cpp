#include "common.h"
#include "vm.h"

#ifndef NDEBUG
#pragma message ("Debug build")
#else
#pragma message ("Release build")
#endif

static void repl(vm &v) {
  std::string line;
  for (;;) {
    std::cout << "> ";
    if (!std::getline(std::cin, line)) break;

    if (line.empty()) continue;

    v.interpret(line);
  }
}

static void runFile(vm &v, const char* path) {
  std::ifstream source(path, std::ios::in | std::ios::binary);
  if (!source.is_open()) {
    std::cerr << "Failed to open file: " << path << std::endl;
    throw std::runtime_error("Failed to open file");
  }
  source.seekg(0, std::ios::end);
  auto size = source.tellg();
  source.seekg(0, std::ios::beg);
  std::string buffer;
  buffer.resize(size);

  if (!source.read(buffer.data(), size)) {
    std::cerr << "Failed to read file: " << path << std::endl;
    throw std::runtime_error("Failed to read file");
  }
  const interpret_result result = v.interpret(buffer);

  if (result == interpret_compile_error) exit(65);
  if (result == interpret_runtime_error) exit(70);
}

int main(const int argc, const char** argv) {
  try {
    vm v;

    if (argc == 1) {
      repl(v);
    } else if (argc == 2) {
      runFile(v, argv[1]);
    } else {
      fprintf(stderr, "Usage: loxpp [path]\n");
      exit(64);
    }
  } catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
  }
  return 0;
}