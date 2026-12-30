# Spider

A small HTTP server library for C++20. Point it at a folder to host a website, and add routes in plain C++ when you need a backend.

```cpp
#include "Spider/Network/Server.h"

using namespace Spider;

int main() {
  Server server(/*port: */8080);
  if (!server.IsValid())
    return 1;

  // Host everything in resources/
  server.SetResourceDirectory(/*path: */"resources", /*loadAllFiles: */true);

  // Add a backend route
  server.AddRoute(Request::Get, "/hello", [](const HttpRequest &request) {
    auto it = request.Query.find("name");
    std::string name = it != request.Query.end() ? it->second : "stranger";
    return HttpResponse::Text(/*text: */"Hello " + name, /*code = ResponseCode::OK*/);
  });

  while (true)
    server.Update(/*timeoutMs: */-1); // sleep until someone connects
}
```

```sh
$ curl "localhost:8080/hello?name=Sam"
Hello Sam
```

> **Status:** early development. Spider is good for local tools and learning, but isn't ready for the public internet. See [Limitations](#limitations).

## Features

- **Static files:** host a whole folder with one call, with content types set from the file extension (See Server.cpp)
- **Routes:** any function or lambda that takes an `HttpRequest` and returns an `HttpResponse`
- **JSON:** built in through [nlohmann/json](https://github.com/nlohmann/json)
- **Error handling:** bad requests get a 400, and an exception in a route returns a 500 instead of stopping the server
- **Fits in your own loop:** `Update()` returns immediately by default, so it can run inside an app or game loop

## Requirements

- Linux
- A C++20 compiler
- [nlohmann/json](https://github.com/nlohmann/json)

## Building

```sh
$ cmake -S . -B build -DCMAKE_BUILD_TYPE=(Release/Debug)
$ cmake --build build -j N
```

## Usage

### Hosting files

```cpp
server.SetResourceDirectory("resources", true);
```

| File | URL |
|---|---|
| `resources/index.html` | `/` |
| `resources/style.css` | `/style.css` |
| `resources/img/logo.png` | `/img/logo.png` |

Files are found when you make this call, so restart Spider after adding new ones. Edits to existing files show up right away.

To pick files yourself, pass `false` and host them one at a time:

```cpp
server.SetResourceDirectory("resources", false);
server.HostFile("about.html", "/about");
```

> **Everything in the folder is public**, including hidden files such as `.env`. Keep secrets somewhere else.

Call `SetResourceDirectory` **before** `AddRoute`, because it clears existing routes.

### Handling JSON

```cpp
server.AddRoute(Request::Post, "/submission", [](const HttpRequest &request) {
  nlohmann::json data = request.Json();

  if (!data.contains("username") || !data["username"].is_string())
    throw BadRequestError("username is required");

  return HttpResponse::Json({{"message", data["username"]}});
});
```

```sh
$ curl -d '{"username":"Sam"}' localhost:8080/submission
{"message":"Sam"}
```

`request.Json()` returns `{}` for an empty body, and sends the client a 400 if the JSON is invalid.

### `HttpRequest`

| Field | Contains |
|---|---|
| `Method` | `Request::Get`, `Request::Post`, ... |
| `Path` | The path without the query, such as `/hello` |
| `Query` | Query values: `?name=Sam` gives `Query["name"] == "Sam"` |
| `Headers` | Request headers, with case-insensitive names |
| `Body` | The raw body |
| `Json()` | The body parsed as JSON |


### `HttpResponse`

```cpp
return HttpResponse::Text("Hello");
return HttpResponse::Json({{"id", 1}}, ResponseCode::Created);
return HttpResponse{ResponseCode::OK, ResponseType::TextHtml, "<h1>Hi</h1>"};
```

### Errors


| In a route | The client gets |
|---|---|
| `throw BadRequestError("message")` | 400 with your message |
| Any other exception | 500, with the details printed to `stderr` |


### `Update(timeoutMs)`


| Value | Behaviour |
|---|---|
| `0` (default) | Checks for a connection and returns immediately |
| `-1` | Waits until someone connects |
| `n` | Waits up to `n` milliseconds |

Use `-1` for a standalone server. Calling `Update()` in an empty loop uses a full CPU core.

## Limitations

- Handles one request at a time, so a slow route or client holds up the others
- No HTTPS
- Request bodies are limited to 10 MB and headers to about 16 KB
- URLs aren't decoded yet, so files with spaces in their names can't be reached

## Roadmap

- [x] URL decoding
- [ ] Thread pool, to handle requests in parallel
- [ ] HTTP client, for building wrappers around other web APIs
