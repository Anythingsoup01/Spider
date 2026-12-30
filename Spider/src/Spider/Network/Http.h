#pragma once

#include "Request.h"

#include "Spider/Format/Header.h"
#include "Spider/Format/HeaderParser.h"

#include <stdexcept>
#include <string>
#include <unordered_map>

#include <nlohmann/json.hpp>

namespace Spider {

struct BadRequestError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

struct HttpRequest {
  Request Method = Request::Unknown;
  std::string Path;
  std::unordered_map<std::string, std::string> Query;
  HeaderMap Headers;
  std::string Body;

  nlohmann::json Json() const {
    if (Body.empty())
      return nlohmann::json::object();
    nlohmann::json data = nlohmann::json::parse(Body, nullptr, false);
    if (data.is_discarded())
      throw BadRequestError("Invalid JSON");
    return data;
  }
};

struct HttpResponse {
  ResponseCode Code = ResponseCode::OK;
  ResponseType Type = ResponseType::TextPlain;
  std::string Body;

  static HttpResponse Text(const std::string &text, ResponseCode code = ResponseCode::OK) {
    return {code, ResponseType::TextPlain, text};
  }

  static HttpResponse Json(const nlohmann::json &data, ResponseCode code = ResponseCode::OK) {
    return {code, ResponseType::ApplicationJson, data.dump()};
  }
};

} // namespace Spider
