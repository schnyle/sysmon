#include <algorithm>
#include <array>
#include <cstddef>
#include <gtest/gtest.h>
#include <poll.h>
#include <pty.h>
#include <stdexcept>
#include <string>
#include <sys/poll.h>
#include <sys/types.h>
#include <termios.h>
#include <unistd.h>

#include "tui/terminal.hpp"

namespace
{
// RAII wrapper for a pty
class Pty
{
public:
  Pty()
  {
    char *name = nullptr;
    const struct termios *termp = nullptr;
    const struct winsize *winp = nullptr;
    if (openpty(&master_, &slave_, name, termp, winp) != 0)
    {
      throw std::runtime_error("failed to create Pty");
    }
  }

  ~Pty()
  {
    close(master_);
    close(slave_);
  }

  Pty(const Pty &) = delete;
  Pty &operator=(const Pty &) = delete;
  Pty(Pty &&) = delete;
  Pty &operator=(Pty &&) = delete;

  // The FD of the slave
  [[nodiscard]] int slave() const { return slave_; }

  // The current termios settings.
  [[nodiscard]] termios attrs() const
  {
    termios attrs;
    if (tcgetattr(slave_, &attrs) != 0)
    {
      throw std::runtime_error("failed to get tc attrs");
    }
    return attrs;
  }

  // Everything written to the slave since the last call
  [[nodiscard]] std::string read_output()
  {
    std::string output;
    std::array<char, 256> buf{};
    pollfd pfd{.fd = master_, .events = POLLIN, .revents = 0};

    while (poll(&pfd, 1, 50) > 0)
    {
      const ssize_t n = read(master_, buf.data(), buf.size());
      if (n <= 0)
      {
        break;
      }
      output.append(buf.data(), static_cast<std::size_t>(n));
    }
    return output;
  }

private:
  int master_ = -1;
  int slave_ = -1;
};

bool same_settings(const termios &a, const termios &b)
{
  return (
      a.c_iflag == b.c_iflag && a.c_oflag == b.c_oflag && a.c_cflag == b.c_cflag && a.c_lflag == b.c_lflag &&
      std::ranges::equal(a.c_cc, b.c_cc)
  );
}
} // namespace

TEST(TerminalConstruction, ThrowsIfInputIsNotATerminal)
{
  Pty pty;
  const termios before = pty.attrs();

  EXPECT_THROW(Terminal(-1, pty.slave()), std::runtime_error);
  // a failed start must not leave the terminal in raw mode
  EXPECT_TRUE(same_settings(pty.attrs(), before));
}

TEST(TerminalConstruction, ThrowsIfOutputIsNotATerminal)
{
  Pty pty;
  const termios before = pty.attrs();

  EXPECT_THROW(Terminal(pty.slave(), -1), std::runtime_error);
  // a failed start must not leave the terminal in raw mode
  EXPECT_TRUE(same_settings(pty.attrs(), before));
}

TEST(TerminalConstruction, SetsRawMode)
{
  Pty pty;
  Terminal term(pty.slave(), pty.slave());

  const termios attrs = pty.attrs();
  EXPECT_EQ(attrs.c_lflag & (ICANON | ECHO | ISIG), 0U);
  EXPECT_EQ(attrs.c_oflag & OPOST, 0U);
  EXPECT_EQ(attrs.c_cc[VMIN], 0);
  EXPECT_EQ(attrs.c_cc[VTIME], 0);
}

TEST(TerminalConstruction, EnablesAltScreenAndHidesCursor)
{
  Pty pty;
  Terminal term(pty.slave(), pty.slave());
  const std::string output = pty.read_output();

  using namespace escape_codes;
  EXPECT_TRUE(output.contains(ALT_SCREEN_ON));
  EXPECT_TRUE(output.contains(CURSOR_HIDE));
}

TEST(TerminalDestruction, RestoresOriginalSettings)
{
  Pty pty;
  const termios before = pty.attrs();

  {
    Terminal term(pty.slave(), pty.slave());
    ASSERT_FALSE(same_settings(pty.attrs(), before));
  }

  EXPECT_TRUE(same_settings(pty.attrs(), before));
}

TEST(TerminalDestruction, DisablesAltScreenAndShowsCursor)
{
  Pty pty;
  {
    Terminal term(pty.slave(), pty.slave());
    (void)pty.read_output(); // discard any terminal output
  }

  using namespace escape_codes;
  const std::string output = pty.read_output();
  EXPECT_TRUE(output.contains(ALT_SCREEN_OFF));
  EXPECT_TRUE(output.contains(CURSOR_SHOW));
}
