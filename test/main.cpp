#include "Spider/Network/Server.h"

using namespace Spider;

HttpResponse SubmissionRoute(const HttpRequest &request) {
  nlohmann::json data = request.Json();

  if (!data.contains("username") || !data["username"].is_string())
    throw BadRequestError("username is required");

  return HttpResponse::Json({{"message", data["username"]}});
}

int main() {
  Server server(8080);
  if (!server.IsValid())
    return 1;

  server.SetResourceDirectory("resources", true);
  server.AddRoute(Request::Post, "/submission", SubmissionRoute);

  while (true)
    server.Update(-1); // sleep until someone connects
}
