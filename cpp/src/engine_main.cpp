/*
============================================================
CLI Port Validator — Reference Notes
============================================================

PURPOSE:
  Validates a TCP port from command-line args before starting
  a network engine. Usage: ./engine --port <port>

FLOW (6 steps):
  1. argc != 3        → wrong number of args, print usage, exit 1
  2. argv[1] != --port → wrong flag, exit 1
  3. std::from_chars  → convert string to int (C++17, no exceptions)
  4. error/ptr check  → reject non-numeric or partially-parsed input
  5. range check      → port must be 1..65535 (16-bit TCP/UDP range)
  6. success          → print confirmation, return 0

KEY CONCEPTS:

  argc / argv:
    argc = number of args (including program name)
    argv[0] = program name, argv[1] = first arg, etc.

  std::from_chars(begin, end, value):
    - Scans [begin, end) for digits, stores result in `value`
    - Returns {ptr, error}:
        ptr   → pointer to first unconsumed char (end if fully parsed)
        error → std::errc{} (0) on success, non-zero on failure
    - Never throws. Faster than stoi (no locale, no exceptions).
    - Works on any char range, not just null-terminated strings.

  std::errc{}:
  std::errc - It's a C++ enum (specifically an enum class) that lists all the standard portable error codes — things like invalid_argument, result_out_of_range, file_not_found, etc. It's defined in <system_error>. ⁠

    What does the {} mean?
    std::errc{} is value-initialization of the enum. ⁠ For any enum, the default-constructed / value-initialized value is 0.
    - Value-initialized enum = 0 = "no error"
    - All real error codes start at 1
    - Can't compare to raw 0 (scoped enum), must use std::errc{}

  auto [ptr, error] = ...:
    - C++17 structured binding: unpacks a 2-field struct into
      named variables in one line
    - Equivalent to: auto r = ...; auto ptr = r.ptr; auto error = r.ec;

  The two-condition check:
    error != std::errc{}       → "no digits found at all" (e.g. "abc")
    ptr != data() + size()     → "junk left after the number" (e.g. "8080abc")
    Both needed: error alone misses partial parses, ptr alone misses "abc".

  return 0 vs return 1:
    0 = success (shell/scripts see $? == 0)
    1 = failure (signals error to caller, e.g. bash && / || chains)

  std::cerr vs std::cout:
    cerr → stderr (errors, unbuffered, separate stream)
    cout → stdout (normal output)
============================================================
*/

#include <iostream>
#include <string>
#include <charconv>
#include <system_error>
#include <tcp_server.hpp>

int main(int argc, char *argv[])
{

    if (argc != 3)
    {
        std::cerr << "Usage: ./build/engine --port <port>\n";
        return 1;
    }

    std::string option = argv[1];

    if (option != "--port")
    {
        std::cerr << "Error: expected --port\n";
        return 1;
    }

    int port = 0;

    std::string port_text = argv[2];

    // ptr → the first field (where reading stopped) , error → the second field (the error code) , pointer at starting , pointer at end , port passed as reference
    auto [ptr, error] = std::from_chars(port_text.data(), port_text.data() + port_text.size(), port);

    // we check,  1. is there a error or no ?   2. did it read till end .
    if (error != std::errc{} || ptr != port_text.data() + port_text.size())
    {

        std::cerr << "Error: port must be a valid integer\n";
        return 1;
    }

    if (port < 1 || port > 65535)
    {
        std::cerr << "Error: port must be between 1 and 65535\n";
        return 1;
    }

    run_tcp_server(port);

    return 0;
}