#include "../core/app.h"

#define NOMINMAX
#include <windows.h>

#include <stdexcept>
#include <mutex>
#include <string>
#include <system_error>
#include <utility>
#include <unordered_map>
#include <tlhelp32.h>

#include "../core/platform.h"
#include "../core/exceptions/window_does_not_valid.h"
#include "../core/process_tree.h"

namespace appwindows::windows {

namespace {
struct CloseWindowsContext { DWORD process_id; bool found; };
std::unordered_map<int, int> process_parents() {
  std::unordered_map<int, int> parents;
  HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snapshot == INVALID_HANDLE_VALUE)
    throw std::system_error(GetLastError(), std::system_category(), "CreateToolhelp32Snapshot failed");
  PROCESSENTRY32W entry{};
  entry.dwSize = sizeof(entry);
  try {
    if (Process32FirstW(snapshot, &entry)) {
      do {
        parents.emplace(static_cast<int>(entry.th32ProcessID), static_cast<int>(entry.th32ParentProcessID));
      } while (Process32NextW(snapshot, &entry));
      const DWORD error = GetLastError();
      if (error != ERROR_NO_MORE_FILES)
        throw std::system_error(error, std::system_category(), "Process32NextW failed");
    } else {
      const DWORD error = GetLastError();
      if (error != ERROR_NO_MORE_FILES)
        throw std::system_error(error, std::system_category(), "Process32FirstW failed");
    }
  } catch (...) {
    CloseHandle(snapshot);
    throw;
  }
  CloseHandle(snapshot);
  return parents;
}
BOOL CALLBACK request_close(HWND window, LPARAM parameter) {
  auto* context = reinterpret_cast<CloseWindowsContext*>(parameter);
  DWORD window_pid = 0;
  GetWindowThreadProcessId(window, &window_pid);
  if (window_pid == context->process_id) {
    context->found = true;
    PostMessageW(window, WM_CLOSE, 0, 0);
  }
  return TRUE;
}
}  // namespace

class WindowsApp final : public core::App {
 public:
  explicit WindowsApp(std::string path) : path_(std::move(path)) {
    if (path_.empty()) throw std::invalid_argument("path must not be empty");
  }
  explicit WindowsApp(int pid) : attached_(true), process_id_(static_cast<DWORD>(pid)) {
    if (pid <= 0) throw std::invalid_argument("pid must be positive");
    process_ = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE, process_id_);
    if (!process_) throw std::system_error(GetLastError(), std::system_category(), "OpenProcess failed");
    if (WaitForSingleObject(process_, 0) != WAIT_TIMEOUT) {
      CloseHandle(process_); process_ = nullptr;
      throw std::invalid_argument("process is not running");
    }
  }
  ~WindowsApp() override {
    if (process_) CloseHandle(process_);
  }

  void start() override {
    std::lock_guard<std::mutex> lock(mutex_);
    if (attached_) throw std::logic_error("cannot start an attached process");
    if (path_.find('\0') != std::string::npos) throw std::invalid_argument("path contains NUL");
    if (process_) {
      if (WaitForSingleObject(process_, 0) == WAIT_TIMEOUT)
        throw std::logic_error("App process is already running");
      CloseHandle(process_);
      process_ = nullptr;
      process_id_ = 0;
    }
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path_.c_str(), -1, nullptr, 0);
    if (!count) throw std::system_error(GetLastError(), std::system_category(), "invalid executable path");
    std::wstring wide_path(static_cast<size_t>(count - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path_.data(), static_cast<int>(path_.size()),
                        wide_path.data(), count - 1);
    std::wstring command = L"\"" + wide_path + L"\"";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION info{};
    if (!CreateProcessW(wide_path.c_str(), command.data(), nullptr, nullptr, FALSE, 0,
                        nullptr, nullptr, &startup, &info))
      throw std::system_error(GetLastError(), std::system_category(), "CreateProcessW failed");
    CloseHandle(info.hThread);
    process_ = info.hProcess;
    process_id_ = info.dwProcessId;
    ++generation_;
  }

  void stop() override {
    std::lock_guard<std::mutex> lock(mutex_);
    if (attached_ && process_id_ == GetCurrentProcessId())
      throw std::logic_error("refusing to stop the current process");
    if (!process_) return;
    if (WaitForSingleObject(process_, 0) == WAIT_TIMEOUT) {
      CloseWindowsContext context{process_id_, false};
      EnumWindows(request_close, reinterpret_cast<LPARAM>(&context));
      if (context.found) WaitForSingleObject(process_, 5000);
      if (WaitForSingleObject(process_, 0) == WAIT_TIMEOUT) {
        if (!TerminateProcess(process_, 1))
          throw std::system_error(GetLastError(), std::system_category(), "TerminateProcess failed");
        WaitForSingleObject(process_, INFINITE);
      }
    }
    CloseHandle(process_);
    process_ = nullptr;
    process_id_ = 0;
  }

  std::vector<std::shared_ptr<core::Window>> get_windows() const override {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!process_ || WaitForSingleObject(process_, 0) != WAIT_TIMEOUT) return {};
    const auto pids = core::process_descendants(static_cast<int>(process_id_), process_parents());
    std::vector<std::shared_ptr<core::Window>> result;
    for (auto& window : appwindows::get_finder()->get_all_windows()) {
      try {
        auto window_pid = window->get_process_id();
        if (window_pid && pids.find(*window_pid) != pids.end()) result.push_back(std::move(window));
      } catch (const core::exceptions::WindowDoesNotValidException&) {
        // The window can close between enumeration and its PID query.
      }
    }
    if (WaitForSingleObject(process_, 0) != WAIT_TIMEOUT) return {};
    return result;
  }

  core::App::LaunchState get_launch_state() const override {
    std::lock_guard<std::mutex> lock(mutex_);
    return {generation_, process_ && WaitForSingleObject(process_, 0) == WAIT_TIMEOUT};
  }

 private:
  std::string path_;
  bool attached_ = false;
  mutable std::mutex mutex_;
  HANDLE process_ = nullptr;
  DWORD process_id_ = 0;
  std::uint64_t generation_ = 0;
};

std::shared_ptr<core::App> create_app(std::string path) {
  return std::make_shared<WindowsApp>(std::move(path));
}
std::shared_ptr<core::App> create_app(int pid) { return std::make_shared<WindowsApp>(pid); }

}  // namespace appwindows::windows
