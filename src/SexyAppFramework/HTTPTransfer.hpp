#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <thread>

namespace Sexy {

class HTTPTransfer {
public:
  static constexpr int RESULT_DONE = 0;
  static constexpr int RESULT_NOT_STARTED = 1;
  static constexpr int RESULT_NOT_COMPLETED = 2;
  static constexpr int RESULT_NOT_FOUND = 3;
  static constexpr int RESULT_HTTP_ERROR = 4;
  static constexpr int RESULT_ABORTED = 5;
  static constexpr int RESULT_SOCKET_ERROR = 6;
  static constexpr int RESULT_INVALID_ADDR = 7;
  static constexpr int RESULT_CONNECT_FAIL = 8;
  static constexpr int RESULT_DISCONNECTED = 9;

  int mTransferId = 0;
  std::string mSendStr;
  std::string mSpecifiedBaseURL;
  std::string mSpecifiedRelURL;
  std::string mURL;

  int mContentLength = 0;
  std::string mContent;

  std::atomic<bool> mThreadRunning{false};
  std::atomic<bool> mExiting{false};
  std::atomic<bool> mAborted{false};
  std::atomic<int> mResult{RESULT_NOT_STARTED};

  int mDemoLastKnownResult = RESULT_NOT_STARTED;

private:
  std::thread mThread;
  std::mutex mContentMutex;

protected:
  void PrepareTransfer();
  void StartTransfer();
  void GetHelper(const std::string &theURL);
  void PostHelper(const std::string &theURL, const std::string &theParams);

  void Fail(int theResult);
  void GetThreadProc();
  static std::string GetAbsURL(const std::string &theBaseURL, const std::string &theRelURL);

  void UpdateStatus();

public:
  HTTPTransfer();
  virtual ~HTTPTransfer();

  void Get(const std::string &theURL);
  void Get(const std::string &theBaseURL, const std::string &theRelURL);

  void Post(const std::string &theURL, const std::string &theParams);
  void Post(const std::string &theBaseURL, const std::string &theRelURL, const std::string &theParams);

  void SendRequestString(const std::string &theHost, const std::string &theSendString);

  void Reset();
  void Abort();
  int GetResultCode();
  std::string GetContent();
};

}; // namespace Sexy
