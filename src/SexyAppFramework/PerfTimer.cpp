#include "PerfTimer.hpp"

#include <cstdint>
#include <format>
#include <set>
#include <string>
#include <vector>

#include <SDL3/SDL_timer.h>

#include "StringCompare.hpp"

using namespace Sexy;

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
namespace {

uint64_t QueryCounters(uint64_t *theOut) {
  *theOut = SDL_GetPerformanceCounter();
  return *theOut;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////

} // namespace

void PerfTimer::CalcDuration() {
  uint64_t anEnd = 0;
  uint64_t aFreq = 0;
  anEnd = SDL_GetPerformanceCounter();
  aFreq = SDL_GetPerformanceFrequency();
  mDuration = ((anEnd - mStart) * 1000.0) / static_cast<double>(aFreq);
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void PerfTimer::Start() {
  mRunning = true;
  mStart = SDL_GetPerformanceCounter();
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void PerfTimer::SetStartTime(int theTimeMillisecondsAgo) {
  mStart = SDL_GetPerformanceCounter() - static_cast<uint64_t>(theTimeMillisecondsAgo) * SDL_GetPerformanceFrequency() / 1000;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void PerfTimer::Stop() {
  if (mRunning) {
    CalcDuration();
    mRunning = false;
  }
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
double PerfTimer::GetDuration() {
  if (mRunning) {
    CalcDuration();
  }

  return mDuration;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
namespace {

struct PerfInfo {
  const char *mPerfName;
  mutable uint64_t mStartTime = 0;
  mutable uint64_t mDuration = 0;
  mutable double mMillisecondDuration = 0.0;
  mutable double mLongestCall = 0;
  mutable int mStartCount = 0;
  mutable int mCallCount = 0;

  explicit PerfInfo(const char *theName) : mPerfName(theName) {
  }

  bool operator<(const PerfInfo &theInfo) const {
    return CompareNoCase(mPerfName, theInfo.mPerfName) < 0;
  }
};

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
using PerfInfoSet = std::set<PerfInfo>;
PerfInfoSet gPerfInfoSet;
bool gPerfOn = false;
uint64_t gStartTime;
uint64_t gCollateTime;
double gDuration = 0;
int gStartCount = 0;
int gPerfRecordTop = 0;

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
struct PerfRecord {
  const char *mName = nullptr;
  uint64_t mTime = 0;
  bool mStart = false;

  PerfRecord() = default;
  PerfRecord(const char *theName, bool theStart) : mName(theName), mStart(theStart) {
    QueryCounters(&mTime);
  }
};
using PerfRecordVector = std::vector<PerfRecord>;
PerfRecordVector gPerfRecordVector;

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void InsertPerfRecord(PerfRecord const &theRecord) {
  if (theRecord.mStart) {
    auto const anItr = gPerfInfoSet.insert(PerfInfo(theRecord.mName)).first;
    anItr->mCallCount++;

    if (++anItr->mStartCount == 1) {
      anItr->mStartTime = theRecord.mTime;
    }
  } else {
    auto const anItr = gPerfInfoSet.find(PerfInfo(theRecord.mName));
    if ((anItr != gPerfInfoSet.end()) && (--anItr->mStartCount == 0)) {
      uint64_t const aDuration = theRecord.mTime - anItr->mStartTime;
      anItr->mDuration += aDuration;

      if (aDuration > anItr->mLongestCall) {
        anItr->mLongestCall = static_cast<double>(aDuration);
      }
    }
  }
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void CollatePerfRecords() {
  uint64_t aTime1 = 0;
  uint64_t aTime2 = 0;
  QueryCounters(&aTime1);

  for (int i = 0; i < gPerfRecordTop; i++) {
    InsertPerfRecord(gPerfRecordVector[i]);
  }

  gPerfRecordTop = 0;
  QueryCounters(&aTime2);

  gCollateTime += aTime2 - aTime1;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void PushPerfRecord(PerfRecord const &theRecord) {
  if (gPerfRecordTop >= static_cast<int>(gPerfRecordVector.size())) {
    gPerfRecordVector.push_back(theRecord);
  } else {
    gPerfRecordVector[gPerfRecordTop] = theRecord;
  }

  ++gPerfRecordTop;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////

} // namespace

bool SexyPerf::IsPerfOn() {
  return gPerfOn;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void SexyPerf::BeginPerf(bool theMeasurePerfOverhead) {
  gPerfInfoSet.clear();
  gPerfRecordTop = 0;
  gStartCount = 0;
  gCollateTime = 0;

  if (!theMeasurePerfOverhead) {
    gPerfOn = true;
  }

  QueryCounters(&gStartTime);
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void SexyPerf::EndPerf() {
  uint64_t anEndTime = 0;
  QueryCounters(&anEndTime);

  CollatePerfRecords();

  gPerfOn = false;

  const uint64_t aFreq = SDL_GetPerformanceFrequency();

  const uint64_t anElapsed = anEndTime - gStartTime;
  const uint64_t aMeasured = anElapsed > gCollateTime ? anElapsed - gCollateTime : 0;
  gDuration = static_cast<double>(aMeasured) * 1000 / aFreq;

  for (const auto &anInfo : gPerfInfoSet) {
    anInfo.mMillisecondDuration = static_cast<double>(anInfo.mDuration) * 1000 / aFreq;
    anInfo.mLongestCall = anInfo.mLongestCall * 1000 / aFreq;
  }
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void SexyPerf::StartTiming(const char *theName) {
  if (gPerfOn) {
    ++gStartCount;
    PerfRecord const aRecord(theName, true);
    PushPerfRecord(aRecord);
  }
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void SexyPerf::StopTiming(const char *theName) {
  if (gPerfOn) {
    PerfRecord const aRecord(theName, false);
    PushPerfRecord(aRecord);
    if (--gStartCount == 0) {
      CollatePerfRecords();
    }
  }
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
std::string SexyPerf::GetResults() {
  std::string aResult;
  std::string aBuf;

  aBuf = std::format("Total Time: {:.2f}\n", gDuration);
  aResult += aBuf;
  for (const auto &anInfo : gPerfInfoSet) {
    const double aPct = (gDuration > 0.0) ? (anInfo.mMillisecondDuration / gDuration * 100.0) : 0.0;
    const double aAvg = (anInfo.mCallCount > 0) ? (anInfo.mMillisecondDuration / anInfo.mCallCount) : 0.0;
    aBuf = std::format("{} ({} calls, %{:.2f} time): {:.2f} ({:.2f} avg, {:.2f} longest)\n", anInfo.mPerfName, anInfo.mCallCount, aPct, anInfo.mMillisecondDuration, aAvg, anInfo.mLongestCall);
    aResult += aBuf;
  }

  return aResult;
}
