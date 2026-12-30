#include "spch.h" // IWYU pragma: keep

#include "Server.h"

#include "Spider/File/FileReader.h"
#include "Spider/Format/HeaderParser.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace Spider {

static std::string RouteKey(const Request &method, const std::string &path) {
  return RequestToString(method) + " " + path;
}

static ResponseType TypeFromExtension(const std::string &extension) {
  static const std::unordered_map<std::string, ResponseType> types = {
      {".json", ResponseType::ApplicationJson},
      {".xml", ResponseType::ApplicationXml},
      {".pdf", ResponseType::ApplicationPdf},
      {".zip", ResponseType::ApplicationZip},
      {".js", ResponseType::ApplicationJavascript},
      {".txt", ResponseType::TextPlain},
      {".html", ResponseType::TextHtml},
      {".htm", ResponseType::TextHtml},
      {".css", ResponseType::TextCss},
      {".csv", ResponseType::TextCsv},
      {".png", ResponseType::ImagePng},
      {".jpg", ResponseType::ImageJpeg},
      {".jpeg", ResponseType::ImageJpeg},
      {".gif", ResponseType::ImageGif},
      {".svg", ResponseType::ImageSvg},
      {".webp", ResponseType::ImageWebp},
      {".ico", ResponseType::ImageIco},
      {".mp3", ResponseType::AudioMpeg},
      {".ogg", ResponseType::AudioOgg},
      {".mp4", ResponseType::VideoMp4},
      {".webm", ResponseType::VideoWebm},
  };
  auto it = types.find(extension);
  return it != types.end() ? it->second : ResponseType::ApplicationOctetStream;
}

char DecodeCharacter(const char &in) {
  if (in >= 'a') return in - 'a' - 'A';
  else if (in >= 'A') return in - ('A' - 10);
  else return in - '0';
}

std::string DecodePercent(const char *in) {
  char a, b;
  std::string out;
  while (*in) {
    if ((*in == '%') && ((a = in[1]) && (b = in[2]))
        && (isxdigit(a) && isxdigit(b))) {
      a = DecodeCharacter(a);
      b = DecodeCharacter(b);
      out += (16 * a + b);
      in += 3;
    } else if (*in == '+') {
      out += (" ");
      in++;
    } else {
      out += (*in++);
    }
  }
  return out;
}

// "a=1&b=2" -> {a: 1, b: 2}
static std::unordered_map<std::string, std::string> ParseQuery(const std::string &query) {
  std::string decodedQuery = DecodePercent(query.c_str());
  std::unordered_map<std::string, std::string> result;
  std::stringstream stream(decodedQuery);
  std::string pair;
  while (std::getline(stream, pair, '&')) {
    size_t equals = pair.find('=');
    if (equals == std::string::npos)
      result[pair] = "";
    else
      result[pair.substr(0, equals)] = pair.substr(equals + 1);
  }
  return result;
}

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

void Server::Update(int timeoutMs) {
  pollfd pfd;
  pfd.fd = m_FD;
  pfd.events = POLLIN;
  pfd.revents = 0;

  int ret = poll(&pfd, 1, timeoutMs);

  if (ret > 0 && (pfd.revents & POLLIN)) {
    int client_fd = accept(m_FD, nullptr, nullptr);
    if (client_fd >= 0) {
      timeval timeout{.tv_sec = 2, .tv_usec = 0};
      setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
      ProcessRequest(client_fd);
    }
  }
}

bool Server::AddRoute(const Request &request, const std::string_view &route,
                      const RouteFunc &func) {
  // emplace returns false in .second if the route already exists
  return m_Routes.emplace(RouteKey(request, std::string(route)), func).second;
}

bool Server::HostFile(const std::filesystem::path &filePath, const std::string &routeOverride) {
  std::string route = routeOverride.empty() ? "/" + filePath.generic_string() : routeOverride;
  std::filesystem::path fullPath = m_ResourceDirectory / filePath;
  ResponseType type = TypeFromExtension(filePath.extension().string());

  return AddRoute(Request::Get, route, [fullPath, type](const HttpRequest &) {
    if (!std::filesystem::exists(fullPath))
      return HttpResponse::Text("Page Not Found", ResponseCode::NotFound);
    return HttpResponse{ResponseCode::OK, type, ReadFile(fullPath)};
  });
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



ResponseCode Server::ReadRequest(const int &fd, HttpRequest &request) {
  // New payload constraints
  constexpr size_t maxHeaderSize = 16 * 1024;
  constexpr size_t maxBodySize = 10 * 1024 * 1024;
  char buffer[4096];
  std::string raw;

  // Read until the '\r\n\r\n' block at the end of header payload
  size_t header_end;

  while ((header_end = raw.find("\r\n\r\n")) == std::string::npos) {
    if (raw.size() > maxHeaderSize)
      return ResponseCode::BadRequest;

    ssize_t bytes_received = read(fd, buffer, sizeof(buffer));
    if (bytes_received <= 0)
      return ResponseCode::Unknown;

    raw.append(buffer, bytes_received);
  }

  // parse request and path "GET /path?query HTTP/1.1"
  std::string line = raw.substr(0, raw.find("\r\n"));
  size_t firstSpace = line.find(' ');
  size_t secondSpace = line.find(' ', firstSpace + 1);
  if (firstSpace == std::string::npos || secondSpace == std::string::npos)
    return ResponseCode::BadRequest;

  request.Method = ParseRequest(line.substr(0, firstSpace));
  std::string target = line.substr(firstSpace + 1, secondSpace - firstSpace - 1);
  target = DecodePercent(target.c_str());
  size_t question = target.find('?');
  request.Path = target.substr(0, question);
  if (question != std::string::npos)
    request.Query = ParseQuery(target.substr(question + 1));

  // Work out length of body
  request.Headers = ParseHeaders(std::string_view(raw).substr(0, header_end));
  std::optional<size_t> content_length = GetContentLength(request.Headers);
  if (!content_length)
    return ResponseCode::BadRequest;
  if (*content_length > maxBodySize)
    return ResponseCode::PayloadTooLarge;

  // Read rest of body
  request.Body = raw.substr(header_end + 4);
  while (request.Body.size() < *content_length) {
    ssize_t bytes_received = read(fd, buffer, sizeof(buffer));
    if (bytes_received <= 0)
      return ResponseCode::Unknown;
    request.Body.append(buffer, bytes_received);
  }
  request.Body.resize(*content_length); // drop anything after the body

  return ResponseCode::OK;
}

void Server::SendResponse(const int &fd, const HttpResponse &response) {
  FormatHeader header;
  header.SetResponseCode(response.Code);
  header.SetResponseType(response.Type);
  header.SetResponseLength(response.Body.size());

  std::string data = "HTTP/1.1 " + header.GetHeader() + response.Body;
  send(fd, data.c_str(), data.size(), MSG_NOSIGNAL);
  close(fd);
}

void Server::ProcessRequest(const int &fd) {
  HttpRequest request;
  ResponseCode result = ReadRequest(fd, request);

  if (result == ResponseCode::Unknown) {
    close(fd); // client left, nobody to answer
    return;
  }
  if (result != ResponseCode::OK) {
    SendResponse(fd, HttpResponse::Text("Invalid Request", result));
    return;
  }

  auto it = m_Routes.find(RouteKey(request.Method, request.Path));
  if (it == m_Routes.end()) {
    SendResponse(fd, HttpResponse::Text("Page Not Found", ResponseCode::NotFound));
    return;
  }

  HttpResponse response;
  try {
    response = it->second(request);
  } catch (const BadRequestError &e) {
    response = HttpResponse::Text(e.what(), ResponseCode::BadRequest);
  } catch (const std::exception &e) {
    std::cerr << "Route " << request.Path << " failed: " << e.what() << "\n";
    response = HttpResponse::Text("Internal Server Error", ResponseCode::InternalServerError);
  }
  SendResponse(fd, response);
}

} // namespace Spider
