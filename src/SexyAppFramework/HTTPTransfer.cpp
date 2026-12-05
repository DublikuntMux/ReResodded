#include "HTTPTransfer.hpp"

#include <thread>

#ifdef _WIN32
// Load Win32 through Platform.hpp before curl can include it.
#include "Platform.hpp" // IWYU pragma: keep
#endif

#include <atomic>
#include <cstddef>
#include <format>
#include <mutex>
#include <print>
#include <string>
#include <utility>

#include <curl/curl.h>

#include "Demo.hpp"
#include "SexyAppBase.hpp"

using namespace Sexy;

namespace {

std::atomic<int> gCurTransferId{1};

size_t WriteCallback(void *theContents, size_t theSize, size_t theNmemb, void *theUserp) {
  size_t const aTotalSize = theSize * theNmemb;
  auto *aOutput = static_cast<std::string *>(theUserp);
  aOutput->append(static_cast<char *>(theContents), aTotalSize);
  return aTotalSize;
}

int ProgressCallback(void *theClientp, curl_off_t /*unused*/, curl_off_t /*unused*/, curl_off_t /*unused*/, curl_off_t /*unused*/) {
  auto const *aSelf = static_cast<HTTPTransfer *>(theClientp);
  if (aSelf->mAborted.load(std::memory_order_relaxed) || aSelf->mExiting.load(std::memory_order_relaxed)) {
    return 1;
  }
  return 0;
}

} // namespace

HTTPTransfer::HTTPTransfer() : mTransferId(gCurTransferId.fetch_add(1, std::memory_order_relaxed)) {

  mResult.store(RESULT_NOT_STARTED, std::memory_order_relaxed);
}

HTTPTransfer::~HTTPTransfer() {
  Abort();
  if (mThread.joinable()) {
    mThread.join();
  }
}

std::string HTTPTransfer::GetAbsURL(const std::string &theBaseURL, const std::string &theRelURL) {
  if (theRelURL.contains("://")) {
    return theRelURL;
  }

  if (theBaseURL.empty()) {
    return theRelURL;
  }

  if (theRelURL.empty()) {
    return theBaseURL;
  }

  std::string aBaseURL = theBaseURL;
  if (aBaseURL.back() != '/' && theRelURL.front() != '/') {
    aBaseURL += '/';
  }

  return aBaseURL + theRelURL;
}

void HTTPTransfer::Fail(int theResult) {
  mResult.store(theResult, std::memory_order_release);
  mExiting.store(true, std::memory_order_release);
}

void HTTPTransfer::GetThreadProc() {
  if (mSendStr.empty()) {
    GetHelper(mURL);
  } else {
    PostHelper(mURL, mSendStr);
  }

  if (mAborted.load(std::memory_order_acquire)) {
    Fail(RESULT_ABORTED);
  } else if (mResult.load(std::memory_order_acquire) == RESULT_NOT_COMPLETED) {
    mResult.store(RESULT_DONE, std::memory_order_release);
  }

  mThreadRunning.store(false, std::memory_order_release);
}

void HTTPTransfer::PrepareTransfer() {
  Reset();

  mTransferId = gCurTransferId.fetch_add(1, std::memory_order_relaxed);
  mExiting.store(false, std::memory_order_relaxed);
  mAborted.store(false, std::memory_order_relaxed);
  mResult.store(RESULT_NOT_COMPLETED, std::memory_order_release);
  {
    auto const aLock = std::scoped_lock(mContentMutex);
    mContent.clear();
    mContentLength = 0;
  }
}

void HTTPTransfer::StartTransfer() {
  if ((gSexyAppBase != nullptr) && gSexyAppBase->mDemo.IsPlaying()) {
    return;
  }

  if (mThread.joinable()) {
    Abort();
    mThread.join();
  }

  mExiting.store(false, std::memory_order_relaxed);
  mAborted.store(false, std::memory_order_relaxed);
  mResult.store(RESULT_NOT_COMPLETED, std::memory_order_release);
  mThreadRunning.store(true, std::memory_order_release);
  mThread = std::thread(&HTTPTransfer::GetThreadProc, this);
}

void HTTPTransfer::GetHelper(const std::string &theURL) {
  std::string aLocalContent;
  CURL *aCurl = curl_easy_init();
  if (!aCurl) {
    Fail(RESULT_HTTP_ERROR);
    return;
  }

  curl_easy_setopt(aCurl, CURLOPT_URL, theURL.c_str());
  curl_easy_setopt(aCurl, CURLOPT_USERAGENT, "ReResodded");
  curl_easy_setopt(aCurl, CURLOPT_WRITEFUNCTION, WriteCallback);
  curl_easy_setopt(aCurl, CURLOPT_XFERINFOFUNCTION, ProgressCallback);
  curl_easy_setopt(aCurl, CURLOPT_XFERINFODATA, this);
  curl_easy_setopt(aCurl, CURLOPT_NOPROGRESS, 0L);
  curl_easy_setopt(aCurl, CURLOPT_WRITEDATA, &aLocalContent);
  curl_easy_setopt(aCurl, CURLOPT_FOLLOWLOCATION, 1L);
  curl_easy_setopt(aCurl, CURLOPT_CONNECTTIMEOUT, 5L);
  curl_easy_setopt(aCurl, CURLOPT_TIMEOUT, 10L);

  CURLcode res = curl_easy_perform(aCurl);
  if (res != CURLE_OK) {
    std::print("CURL error: {} ({})\n", curl_easy_strerror(res), static_cast<int>(res));
    Fail(RESULT_HTTP_ERROR);
  } else {
    long aResponseCode = 0;
    curl_easy_getinfo(aCurl, CURLINFO_RESPONSE_CODE, &aResponseCode);
    {
      auto const aLock = std::scoped_lock(mContentMutex);
      mContent = std::move(aLocalContent);
      mContentLength = static_cast<int>(mContent.size());
    }
    int aResult = RESULT_HTTP_ERROR;
    if (aResponseCode == 200) {
      aResult = RESULT_DONE;
    } else if (aResponseCode == 404) {
      aResult = RESULT_NOT_FOUND;
    }
    mResult.store(aResult, std::memory_order_release);
  }

  curl_easy_cleanup(aCurl);
}

void HTTPTransfer::PostHelper(const std::string &theURL, const std::string &theParams) {
  std::string aLocalContent;
  CURL *aCurl = curl_easy_init();
  if (!aCurl) {
    Fail(RESULT_HTTP_ERROR);
    return;
  }

  curl_easy_setopt(aCurl, CURLOPT_URL, theURL.c_str());
  curl_easy_setopt(aCurl, CURLOPT_POST, 1L);
  curl_easy_setopt(aCurl, CURLOPT_POSTFIELDS, theParams.c_str());
  curl_easy_setopt(aCurl, CURLOPT_WRITEFUNCTION, WriteCallback);
  curl_easy_setopt(aCurl, CURLOPT_XFERINFOFUNCTION, ProgressCallback);
  curl_easy_setopt(aCurl, CURLOPT_XFERINFODATA, this);
  curl_easy_setopt(aCurl, CURLOPT_NOPROGRESS, 0L);
  curl_easy_setopt(aCurl, CURLOPT_WRITEDATA, &aLocalContent);
  curl_easy_setopt(aCurl, CURLOPT_FOLLOWLOCATION, 1L);
  curl_easy_setopt(aCurl, CURLOPT_CONNECTTIMEOUT, 5L);
  curl_easy_setopt(aCurl, CURLOPT_TIMEOUT, 10L);

  CURLcode const res = curl_easy_perform(aCurl);
  if (res != CURLE_OK) {
    Fail(RESULT_HTTP_ERROR);
  } else {
    long aResponseCode = 0;
    curl_easy_getinfo(aCurl, CURLINFO_RESPONSE_CODE, &aResponseCode);
    {
      auto const aLock = std::scoped_lock(mContentMutex);
      mContent = std::move(aLocalContent);
      mContentLength = static_cast<int>(mContent.size());
    }
    int aResultCode = RESULT_HTTP_ERROR;
    if (aResponseCode == 200) {
      aResultCode = RESULT_DONE;
    } else if (aResponseCode == 404) {
      aResultCode = RESULT_NOT_FOUND;
    }
    mResult.store(aResultCode, std::memory_order_release);
  }

  curl_easy_cleanup(aCurl);
}

void HTTPTransfer::Get(const std::string &theURL) {
  PrepareTransfer();
  mSpecifiedBaseURL.clear();
  mSpecifiedRelURL = theURL;
  GetHelper(theURL);
}

void HTTPTransfer::Post(const std::string &theURL, const std::string &theParams) {
  PrepareTransfer();
  mSpecifiedBaseURL.clear();
  mSpecifiedRelURL = theURL;
  PostHelper(theURL, theParams);
}

void HTTPTransfer::Get(const std::string &theBaseURL, const std::string &theRelURL) {
  PrepareTransfer();
  mSpecifiedBaseURL = theBaseURL;
  mSpecifiedRelURL = theRelURL;
  mURL = GetAbsURL(theBaseURL, theRelURL);
  mSendStr.clear();
  StartTransfer();
}

void HTTPTransfer::Post(const std::string &theBaseURL, const std::string &theRelURL, const std::string &theParams) {
  PrepareTransfer();
  mSpecifiedBaseURL = theBaseURL;
  mSpecifiedRelURL = theRelURL;
  mURL = GetAbsURL(theBaseURL, theRelURL);
  mSendStr = theParams;
  StartTransfer();
}

void HTTPTransfer::SendRequestString(const std::string &theHost, const std::string &theSendString) {
  mSpecifiedBaseURL.clear();
  mSpecifiedRelURL.clear();
  PrepareTransfer();
  mURL = theHost;
  mSendStr = theSendString;
  StartTransfer();
}

void HTTPTransfer::Abort() {
  mAborted.store(true, std::memory_order_release);
  mExiting.store(true, std::memory_order_release);
}

void HTTPTransfer::Reset() {
  Abort();
  if (mThread.joinable()) {
    mThread.join();
  }

  mResult.store(RESULT_NOT_STARTED, std::memory_order_release);
  mDemoLastKnownResult = RESULT_NOT_STARTED;
  mTransferId = gCurTransferId.fetch_add(1, std::memory_order_relaxed);
  {
    auto const aLock = std::scoped_lock(mContentMutex);
    mContent.clear();
    mContentLength = 0;
  }
  mExiting.store(false, std::memory_order_relaxed);
  mAborted.store(false, std::memory_order_relaxed);
}

void HTTPTransfer::UpdateStatus() {
  if (gSexyAppBase == nullptr) {
    return;
  }

  Demo &aDemo = gSexyAppBase->mDemo;
  if (aDemo.IsPlaying()) {
    if (!aDemo.PrepareCommand() || !aDemo.IsCommand(DemoCommand::HTTP_RESULT)) {
      return;
    }

    const int anOldBufferPos = aDemo.mBuffer.mReadBitPos;
    if (aDemo.mBuffer.ReadLong() != mTransferId) {
      aDemo.mBuffer.mReadBitPos = anOldBufferPos;
      return;
    }

    const int aRes = aDemo.mBuffer.ReadByte();
    std::string aStr = aDemo.mBuffer.ReadString();
    {
      auto const aLock = std::scoped_lock(mContentMutex);
      mContent = std::move(aStr);
      mContentLength = static_cast<int>(mContent.size());
    }
    mResult.store(aRes, std::memory_order_release);
    mDemoLastKnownResult = aRes;
    aDemo.FinishCommand();
  } else if (aDemo.IsRecording()) {
    const int aRes = mResult.load(std::memory_order_acquire);
    if (aRes == mDemoLastKnownResult) {
      return;
    }

    aDemo.WriteCommand(DemoCommand::HTTP_RESULT);
    aDemo.mBuffer.WriteLong(mTransferId);
    aDemo.mBuffer.WriteByte(aRes);
    if (aRes == RESULT_NOT_COMPLETED) {
      aDemo.mBuffer.WriteString("");
    } else {
      auto const aLock = std::scoped_lock(mContentMutex);
      aDemo.mBuffer.WriteString(mContent);
    }
    mDemoLastKnownResult = aRes;
  }
}

int HTTPTransfer::GetResultCode() {
  UpdateStatus();
  return mResult.load(std::memory_order_acquire);
}

std::string HTTPTransfer::GetContent() {
  if (mResult.load(std::memory_order_acquire) == RESULT_NOT_COMPLETED) {
    return "";
  }

  UpdateStatus();
  auto const aLock = std::scoped_lock(mContentMutex);
  return mContent;
}
