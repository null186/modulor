#ifndef MODULOR_NETWORK_H_
#define MODULOR_NETWORK_H_

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace nt {

enum class NetworkError {
  kNoError = 0,
  kInvalidUrl,
  kConnectionFailed,
  kTimeout,
  kRequestFailed,
  kDownloadFailed,
  kInvalidFile,
  kUnknownError
};

class Network {
 public:
  enum class Type {
    kUnknown,
    kEthernet,
    kWifi,
    k2G,
    k3G,
    k4G,
    k5G,
    kUnknownCellular,
    kBluetooth,
    kVpn,
    kNone
  };

  enum class Env {
    kUnknown,
    kTest,
    kStaging,
    kProduction,
  };

  class Observer {
   public:
    virtual void TypeChanged(Type new_type) = 0;
    virtual void EnvChanged(Env new_env) = 0;
    virtual void Connected() = 0;
    virtual void Disconnected() = 0;
  };

  virtual bool IsConnected() = 0;
  virtual bool IsWifiConnected() = 0;
  virtual bool IsMobileConnected() = 0;
  virtual std::string Name() = 0;
  virtual std::string Host() = 0;
  virtual Env Env() = 0;
  virtual Type Type() = 0;
  virtual void AddObserver(std::shared_ptr<Observer> observer) = 0;
  virtual void RemoveObserver(std::shared_ptr<Observer> observer) = 0;

 protected:
  virtual ~Network() = default;
};

using StatusCode = int32_t;
using TimeoutMs = int64_t;
using Headers = std::map<std::string, std::string>;

enum class HttpMethod { kGet, kPost, kPut, kDelete, kPatch };

enum class Priority { kLow, kNormal, kHigh, kCritical };

enum class Compress { kRaw, kGzip };

enum class BodyType {
  kCustom,     // 自定义
  kUrlEncode,  // Content-Type: application/x-www-form-urlencoded
  kText,       // Content-Type: text/plain
  kJson,       // Content-Type: application/json
  kMultipart,  // Content-Type: multipart/form-data
  kBinary,
  kFileStream,
};

struct CustomBody {
  Compress compress = Compress::kRaw;
  std::string content_type;
  std::vector<char> data;
};

struct UrlEncodeBody {
  Compress compress = Compress::kRaw;
  std::map<std::string, std::string> data;
};

struct TextBody {
  Compress compress = Compress::kRaw;
  std::string data;
};

struct JsonBody {
  Compress compress = Compress::kRaw;
  std::string data;
};

struct BinaryBody {
  Compress compress = Compress::kRaw;
  std::vector<char> data;
};

struct FileStreamBody {
  Compress compress = Compress::kRaw;
  std::string file_path;
};

struct MultipartBody {
  struct Part {
    std::string name;
    std::string content_type;
    std::vector<char> data;
    Compress compress = Compress::kRaw;
  };
  std::vector<Part> parts;
};

using Body = std::variant<CustomBody, UrlEncodeBody, TextBody, JsonBody,
                          BinaryBody, FileStreamBody, MultipartBody>;

struct HttpRequest {
  std::string url;
  HttpMethod method = HttpMethod::kGet;
  Headers headers;
  std::string from;
  TimeoutMs timeout = 0;
  uint32_t retry_count = 0;  // Exponential Backoff
  Priority priority = Priority::kNormal;
  std::optional<Body> body;
};

struct DownloadRequest {
  std::string url;
  std::string save_path;
  std::string from;
  TimeoutMs timeout = 0;
  uint32_t retry_count = 0;  // Exponential Backoff
  Priority priority = Priority::kNormal;
  bool enableResume = true;
  std::string etag;               // ETag，用于断点续传
  uint64_t ResumeFromOffset = 0;  // 从哪个偏移量开始下载
};

struct HttpResponse {
  StatusCode status_code;
  std::string status_message;
  std::string body;
  Headers headers;
};

class HttpServer {
 protected:
  virtual ~HttpServer() = default;

 public:
  class Handler {
   protected:
    virtual ~Handler() = default;

   public:
    virtual HttpResponse HandleRequest(const HttpRequest& request) = 0;
  };

  virtual void Start(int port) = 0;
  virtual void Stop() = 0;
  virtual void RegisterHandler(const std::string& path,
                               std::shared_ptr<Handler> handler) = 0;
};

class RequestHandler {
 protected:
  virtual ~RequestHandler() = default;

 public:
  virtual void Success(const HttpResponse& response) = 0;
  virtual void Failure(const HttpResponse& response) = 0;
};

class StreamHandler {
 protected:
  virtual ~StreamHandler() = default;

 public:
  virtual void Header(StatusCode status, const Headers& headers) = 0;
  virtual void Body(const std::string& bodyPart) = 0;
  virtual void Success(const HttpResponse& response) = 0;
  virtual void Failure(const HttpResponse& response) = 0;
};

class DownloadHandler {
 protected:
  ~DownloadHandler() = default;

 public:
  virtual void Progress(size_t downloaded, size_t total) = 0;
  virtual void Success(const HttpResponse& response) = 0;
  virtual void Failure(const HttpResponse& response) = 0;
};

class HttpClient {
 protected:
  virtual ~HttpClient() = default;

 public:
  struct RequestState {
    uint32_t request_id = 0;
    std::mutex mutex;
    bool is_cancelled = false;
  };
  using State = std::shared_ptr<RequestState>;

  virtual State Request(const HttpRequest& request, RequestHandler handler) = 0;

  virtual State Request(const HttpRequest& request, StreamHandler handler) = 0;

  virtual State Download(const DownloadRequest& request,
                         DownloadHandler handler) = 0;

  virtual void Cancel(State state) = 0;
};

}  // namespace nt

#endif  // MODULOR_NETWORK_H_