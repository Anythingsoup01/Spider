#pragma once

#include <algorithm>
#include <cctype>
#include <charconv>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace Spider {

// Makes "content-length" and "Content-Length" the same key
struct CaseInsensitiveLess {
  bool operator()(const std::string &a, const std::string &b) const {
    return std::lexicographical_compare(
        a.begin(), a.end(), b.begin(), b.end(),
        [](unsigned char x, unsigned char y) { return std::tolower(x) < std::tolower(y); });
  }
};

using HeaderMap = std::map<std::string, std::string, CaseInsensitiveLess>;

// headerBlock: everything before "\r\n\r\n"
inline HeaderMap ParseHeaders(std::string_view headerBlock) {
  HeaderMap headers;
  size_t pos = headerBlock.find("\r\n"); // skip "GET / HTTP/1.1"
  while (pos != std::string_view::npos) {
    pos += 2;
    size_t end = headerBlock.find("\r\n", pos);
    std::string_view line = headerBlock.substr(pos, end - pos);
    size_t colon = line.find(':');
    if (colon != std::string_view::npos) {
      // Trim spaces around the value
      std::string_view value = line.substr(colon + 1);
      size_t first = value.find_first_not_of(" \t");
      size_t last = value.find_last_not_of(" \t");
      value = first == std::string_view::npos ? "" : value.substr(first, last - first + 1);
      headers.emplace(std::string(line.substr(0, colon)), std::string(value));
    }
    pos = end;
  }
  return headers;
}

// nullopt = present but invalid, so send a 400
inline std::optional<size_t> GetContentLength(const HeaderMap &headers) {
  auto it = headers.find("Content-Length");
  if (it == headers.end())
    return 0; // no header = no body

  const std::string &value = it->second;
  const char *end = value.data() + value.size();
  size_t length = 0;
  auto [ptr, error] = std::from_chars(value.data(), end, length);
  if (error != std::errc() || ptr != end)
    return std::nullopt;
  return length;
}

} // namespace Spider
