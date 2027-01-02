#pragma once

#include <string_view>
#include <termios.h>

namespace escape_codes
{
inline constexpr std::string_view CLEAR_SCREEN = "\033[2J";
inline constexpr std::string_view CURSOR_HOME = "\033[H";
inline constexpr std::string_view CURSOR_HIDE = "\033[?25l";
inline constexpr std::string_view CURSOR_SHOW = "\033[?25h";
inline constexpr std::string_view ALT_SCREEN_ON = "\033[?1049h";
inline constexpr std::string_view ALT_SCREEN_OFF = "\033[?1049l";
} // namespace escape_codes

// Manages termios for the TUI application.
class Terminal
{
public:
  Terminal(int in_fd, int out_fd);
  ~Terminal();

  Terminal(const Terminal &) = delete;
  Terminal &operator=(const Terminal &) = delete;
  Terminal(Terminal &&) = delete;
  Terminal &operator=(Terminal &&) = delete;

private:
  int in_fd_;
  int out_fd_;
  termios original_settings_;

  [[nodiscard]] bool write_string(std::string_view sv) const;
};
