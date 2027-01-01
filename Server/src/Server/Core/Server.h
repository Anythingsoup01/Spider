#pragma once

#include "Spider/Network/Http.h"


namespace Spider {

class Server;

using RouteFunc = std::function<HttpResponse(const HttpRequest &)>;

class Server {
public:
  // Creates a socket on the provided port.
  // Check IsValid() before using.
  Server(const uint16_t &port);

  // Closes the socket if it was successfully created.
  ~Server();

  // If the socket was successfully created and bound
  const bool &IsValid() const { return m_IsValid; }

  // Polls the server for connections and requests
  void Update(int timeoutMs = 0);

  // Adds a route to the server for web requests
  bool AddRoute(const Request &request, const std::string_view &route, const RouteFunc &func);

  // Points a new route to an already exising route
  bool AddRoute(const Request &request, const std::string_view &existing_route, const std::string_view &new_route);

  // Locates the given file in the resource directory and hosts it,
  //  to utilized with other resource files you will only need to
  //  use the relative path from the resource path.
  bool HostFile(const std::filesystem::path &filePath, const std::string &routeOverride = std::string());

  // Sets the directory for the resource folder for easy file hosting.
  //  If loadAllFiles is true then it will recursively loop over the resource
  //  directory and host the files. This will also locate the index.html
  //  file and set it as the root route '/'
  void SetResourceDirectory(const std::filesystem::path &path, const bool &loadAllFiles);
private:
private:
  // Reads and parses one request. Anything but OK means it failed.
  ResponseCode ReadRequest(const int &fd, HttpRequest &request);

  // Finds and runs the matching route
  void ProcessRequest(const int &fd);

  // Sends the response and closes the connection
  void SendResponse(const int &fd, const HttpResponse &response);

private:
  int m_FD = -1;
  bool m_IsValid = false;
  std::filesystem::path m_ResourceDirectory;

  std::unordered_map<std::string, RouteFunc> m_Routes;
};

}

