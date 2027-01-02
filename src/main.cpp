#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

void read_key_value_file(const std::filesystem::path &file_path)
{
  std::ifstream ifs(file_path);
  if (!ifs)
  {
    throw std::runtime_error(std::format("failed to open {}", std::string(file_path)));
  }

  std::string line;
  while (std::getline(ifs, line))
  {
    // parse (key, value)
    const std::size_t pos = line.find(':');
    if (pos == std::string::npos)
    {
      std::cerr << std::format("failed to parse line '{}'\n", line);
      continue;
    }
    const std::string key = line.substr(0, pos);
    const std::string value = line.substr(pos + 1);

    if (key == "flags")
    {
      continue;
    }

    std::cout << std::format("{}: {}\n", key, value);
  }
}

void read_cpu_info() { read_key_value_file("/proc/cpuinfo"); }
void read_mem_info() { read_key_value_file("/proc/meminfo"); }

int main()
{
  try
  {
    std::cout << "sysmon\n";
    read_cpu_info();
    std::cout << "\n";
    read_mem_info();
  }
  catch (const std::exception &e)
  {
    std::cerr << e.what() << "\n";
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
