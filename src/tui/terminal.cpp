#include <cerrno>
#include <cstdio>
#include <format>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <termios.h>
#include <unistd.h>
#include <utility>

#include "tui/terminal.hpp"

namespace
{
termios make_raw(termios settings)
{
  // Turn off the kernel's input/output processing: keys arrive immediately (ICANON), aren't printed (ECHO), Ctrl-C is a
  // plain byte rather than SIGINT (ISIG), and output is passed through untouched (OPOST).
  cfmakeraw(&settings);

  // Return from read() immediately, even with no input. The main loop waits in poll() instead.
  settings.c_cc[VMIN] = 0;  // minimum bytes to wait for
  settings.c_cc[VTIME] = 0; // no timeout

  return settings;
}
} // namespace

Terminal::Terminal(const int in_fd, const int out_fd) : in_fd_(in_fd), out_fd_(out_fd)
{
  if (isatty(in_fd) != 1)
  {
    throw std::runtime_error(std::format("fd {} (in) is not a terminal", in_fd));
  }
  if (isatty(out_fd) != 1)
  {
    throw std::runtime_error(std::format("fd {} (out) is not a terminal", out_fd));
  }

  if (tcgetattr(in_fd, &original_settings_) != 0)
  {
    throw std::system_error(errno, std::generic_category(), "tcgetattr failed");
  }

  const termios raw_settings = make_raw(original_settings_);

  if (tcsetattr(in_fd_, TCSAFLUSH, &raw_settings) != 0)
  {
    throw std::system_error(errno, std::generic_category(), "tcsetattr failed");
  }

  using namespace escape_codes;
  if (!write_string(ALT_SCREEN_ON))
  {
    throw std::system_error(errno, std::generic_category(), "write ALT_SCREEN_ON failed");
  }
  if (!write_string(CURSOR_HIDE))
  {
    throw std::system_error(errno, std::generic_category(), "write CURSOR_HIDE failed");
  }
}

Terminal::~Terminal()
{
  if (tcsetattr(in_fd_, TCSAFLUSH, &original_settings_) != 0)
  {
    perror("failed to restore terminal settings");
  }

  using namespace escape_codes;
  if (!write_string(ALT_SCREEN_OFF))
  {
    perror("write ALT_SCREEN_OFF failed");
  }
  if (!write_string(CURSOR_SHOW))
  {
    perror("write CURSOR_SHOW failed");
  }
}

bool Terminal::write_string(std::string_view sv) const
{
  return std::cmp_equal(write(out_fd_, sv.data(), sv.size()), sv.size());
}
