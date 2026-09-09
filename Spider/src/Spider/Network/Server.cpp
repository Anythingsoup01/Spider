#include "Server.h"
#include "spch.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include "GenericRoutes.h"

namespace Spider {

namespace Util {

uint64_t GenerateFNVHash(const std::string_view &str) {
  uint64_t hash = 0xcbf29ce484222325;      // FNV offset basis
  uint64_t fnv_prime = 0x00000100000001B3; // FNV prime

  for (char c : str) {
    hash ^= static_cast<uint64_t>(c);
    hash *= fnv_prime;
  }
  return hash;
}

} // namespace Util

Server::Server(const uint16_t &port)
    : m_ResourceDirectory(std::filesystem::current_path()) {
  // Create the socket
  m_FD = socket(AF_INET, SOCK_STREAM, 0);
  if (m_FD < 0) { // Server Failed to Create!
    std::cerr << "Server socket creation failed\n";
    return;
  }

  // Socket Options
  int opt = 1;
  setsockopt(m_FD, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, (const char *)&opt,
             sizeof(opt));

  int flags = fcntl(m_FD, F_GETFL, 0);
  fcntl(m_FD, F_SETFL, flags | O_NONBLOCK); // Sets the socket to non blocking

  // Create and bind address
  sockaddr_in addr;
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  addr.sin_addr.s_addr = INADDR_ANY;

  if (bind(m_FD, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    std::cerr << "Server failed to bind\n";
    close(m_FD);
    return;
  }

  listen(m_FD, 3); // 3 Maximum pending connections

  m_IsValid = true; // Do very last
}

Server::~Server() {
  if (m_IsValid) {
    close(m_FD);
  }
}

void Server::Update() {
  pollfd pfd;
  pfd.fd = m_FD;
  pfd.events = POLLIN;
  pfd.revents = 0;

  int ret = poll(&pfd, 1, 0);

  if (ret > 0 && (pfd.revents & POLLIN)) {
    int client_fd = accept(m_FD, nullptr, nullptr);
    if (client_fd >= 0) {
      // int flags = fcntl(client_fd, F_GETFL, 0);
      // fcntl(client_fd, F_SETFL, flags | O_NONBLOCK);

      ProcessRequest(client_fd);
    }
  }
}

bool Server::AddRoute(const Request &request, const std::string_view &route,
                      const RouteFunc &func) {
  std::string stringToHash = RequestToString(request) + route.data();
  uint64_t hash = Util::GenerateFNVHash(stringToHash);

  if (m_Routes.contains(hash)) // Request+Route already exists
    return false;

  Route rt = {.RequestType = request,
              .RouteString = route.data(),
              .Method = func,
              .GenericMethod = nullptr};

  m_Routes.emplace(std::pair<uint64_t, Route>(hash, rt));
  return true;
}

bool Server::AddRoute(const Request &request,
                      const std::string_view &existing_route,
                      const std::string_view &new_route) {
  std::string old_stringToHash =
      RequestToString(request) + existing_route.data();
  uint64_t old_hash = Util::GenerateFNVHash(old_stringToHash);

  std::string stringToHash = RequestToString(request) + new_route.data();
  uint64_t hash = Util::GenerateFNVHash(stringToHash);

  if (!m_Routes.contains(old_hash) ||
      m_Routes.contains(hash)) // Request+Route doesn't exist return false
    return false;

  const Route &route = m_Routes[old_hash];

  Route rt = {.RequestType = request,
              .RouteString = new_route.data(),
              .Method = route.Method,
              .FilePath = route.FilePath,
              .GenericMethod = route.GenericMethod};

  m_Routes.emplace(std::pair<uint64_t, Route>(hash, rt));
  return true;
}

bool Server::HostFile(const std::filesystem::path &filePath,
                      const std::string &routeOverride) {
  std::string route = "/" + filePath.generic_string();
  if (!routeOverride.empty()) {
    route = routeOverride;
  }
  std::string stringToHash = RequestToString(Request::Get) + route.data();
  uint64_t hash = Util::GenerateFNVHash(stringToHash);

  if (m_Routes.contains(hash)) // Request+Route already exists
    return false;

  Route rt;
  rt.RequestType = Request::Get;
  rt.RouteString = route;
  rt.Method = nullptr;
  rt.FilePath = m_ResourceDirectory / filePath;

  std::string extension = filePath.extension().string();
  if (extension == ".json") {
    rt.GenericMethod = GenericApplicationJson;
  } else if (extension == ".xml") {
    rt.GenericMethod = GenericApplicationXml;
  } else if (extension == ".urlencoded") {
    rt.GenericMethod = GenericApplicationFormUrlEncoded;
  } else if (extension == ".bin" || extension == ".exe" ||
             extension == ".dat") {
    rt.GenericMethod = GenericApplicationOctetStream;
  } else if (extension == ".pdf") {
    rt.GenericMethod = GenericApplicationPdf;
  } else if (extension == ".zip") {
    rt.GenericMethod = GenericApplicationZip;
  } else if (extension == ".js") {
    rt.GenericMethod = GenericApplicationJavascript;
  } else if (extension == ".txt") {
    rt.GenericMethod = GenericTextPlain;
  } else if (extension == ".html" || extension == ".htm") {
    rt.GenericMethod = GenericTextHtml;
  } else if (extension == ".css") {
    rt.GenericMethod = GenericTextCss;
  } else if (extension == ".csv") {
    rt.GenericMethod = GenericTextCsv;
  } else if (extension == ".png") {
    rt.GenericMethod = GenericImagePng;
  } else if (extension == ".jpg" || extension == ".jpeg") {
    rt.GenericMethod = GenericImageJpeg;
  } else if (extension == ".gif") {
    rt.GenericMethod = GenericImageGif;
  } else if (extension == ".svg") {
    rt.GenericMethod = GenericImageSvg;
  } else if (extension == ".webp") {
    rt.GenericMethod = GenericImageWebp;
  } else if (extension == ".ico") {
    rt.GenericMethod = GenericImageIco;
  } else if (extension == ".mp3") {
    rt.GenericMethod = GenericAudioMpeg;
  } else if (extension == ".ogg") {
    rt.GenericMethod = GenericAudioOgg;
  } else if (extension == ".mp4") {
    rt.GenericMethod = GenericVideoMp4;
  } else if (extension == ".webm") {
    rt.GenericMethod = GenericVideoWebm;
  }

  m_Routes.emplace(std::pair<uint64_t, Route>(hash, rt));
  return true;
}

void Server::SetResourceDirectory(const std::filesystem::path &path,
                                  const bool &loadAllFiles) {
  if (m_ResourceDirectory == path || path.empty())
    return;

  m_ResourceDirectory = path;
  m_Routes.clear();

  if (!loadAllFiles || !std::filesystem::exists(m_ResourceDirectory))
    return;

  for (const auto &entry :
       std::filesystem::recursive_directory_iterator(m_ResourceDirectory)) {
    if (entry.is_directory())
      continue;

    std::filesystem::path relPath =
        std::filesystem::relative(entry.path(), m_ResourceDirectory);

    if (relPath.filename() == "index.html") { // Root
      HostFile(relPath, "/");
    } else {
      HostFile(relPath);
    }
  }
}

void Server::SetHeader(const ResponseCode &code, const ResponseType &type, const std::string_view &cookie) {
  m_Header.SetResponseCode(code);
  m_Header.SetResponseType(type);
  m_Header.SetCookie(cookie);
}

std::string Server::ReadFullRequest(const int &fd) {
  std::string full_request;
  char buffer[4096];
  ssize_t bytes_received;

  bytes_received = read(fd, buffer, sizeof(buffer));
  if (bytes_received <= 0)
    return "";

  full_request.append(buffer, bytes_received);

  size_t header_end = full_request.find("\r\n\r\n");

  size_t content_length = 0;
  size_t cl_pos = full_request.find("Content-Length: ");
  if (cl_pos != std::string::npos) {
    content_length = std::stoi(full_request.substr(cl_pos + 16));
  }

  size_t body_already_read = (header_end != std::string::npos)
                                 ? (full_request.length() - (header_end + 4))
                                 : 0;

  while (body_already_read < content_length) {
    bytes_received = read(fd, buffer, sizeof(buffer));
    if (bytes_received <= 0)
      break;

    full_request.append(buffer, bytes_received);
    body_already_read += bytes_received;
  }

  return full_request;
}

std::unordered_map<std::string, std::string>
Server::ParseCookies(const std::string_view &requestStr) {
  std::unordered_map<std::string, std::string> cookies;
  std::stringstream ss(requestStr.data());
  std::string item;

  while (std::getline(ss, item, ';')) {
    size_t eqPos = item.find('=');
    if (eqPos != std::string::npos) {
      // Trim leading spaces
      size_t start = item.find_first_not_of(" ");
      std::string key = item.substr(start, eqPos - start);
      std::string value = item.substr(eqPos + 1);
      cookies[key] = value;
    }
  }
  return cookies;
}

void Server::ProcessRequest(const int &fd) {
  std::string requestStr = ReadFullRequest(fd);

  if (requestStr.length() <= 0)
    return;

  size_t spacePos = requestStr.find_first_of(" ");
  std::string requestTypeStr = requestStr.substr(0, spacePos);

  size_t currPos = spacePos + 1;
  spacePos = requestStr.find_first_of(" ", currPos);
  std::string routeStr = requestStr.substr(currPos, spacePos - currPos);

  uint64_t hash = Util::GenerateFNVHash(requestTypeStr + routeStr);
  if (!m_Routes.contains(hash)) {
    std::string message = "Page Not Found";
    SetHeader(ResponseCode::NotFound, ResponseType::TextPlain);
    m_Header.SetResponseLength(message.length());
    std::string response = "HTTP/1.1 " + m_Header.GetHeader() + message;
    send(fd, response.c_str(), response.size(), 0);
    close(fd);
    return;
  }

  std::unordered_map<std::string, std::string> cookies;
  currPos = requestStr.find("Cookie: ", spacePos);
  if (currPos != std::string::npos) { // Cookies found!
    currPos += strlen("Cookie: ");
    size_t nextLine = requestStr.find_first_of("\r\n", currPos);
    std::string cookieStr = requestStr.substr(currPos, nextLine - currPos);
    cookies = ParseCookies(cookieStr);
  }

  nlohmann::json data = nlohmann::json::object();

  currPos = requestStr.find("\r\n\r\n", spacePos);
  if (currPos != std::string::npos) {
    std::string jsonData = requestStr.substr(currPos + 4);

    if (!jsonData.empty()) {
      try {
        nlohmann::json parsed = nlohmann::json::parse(jsonData);
        if (parsed.is_object()) {
          data = parsed;
        }
      } catch (const nlohmann::json::parse_error &e) {}
    }
  }

  data["_cookies"] = nlohmann::json::object();

  if (!cookies.empty()) {
    for (const auto &[key, value] : cookies) {
      data["_cookies"][key] = value;
    }
  }

  std::string message;
  if (m_Routes[hash].Method) {
    message = m_Routes[hash].Method(data);
  } else {
    message = m_Routes[hash].GenericMethod(this, m_Routes[hash].FilePath);
  }
  m_Header.SetResponseLength(message.size());

  std::string response = "HTTP/1.1 " + m_Header.GetHeader() + message;

  send(fd, response.c_str(), response.size(), 0);
  close(fd);
}

} // namespace Spider
