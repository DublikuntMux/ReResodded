#include "Properties.hpp"

#include <string>
#include <vector>

using namespace Sexy;

const std::string *Properties::FindString(const std::string &theId) const {
  auto const anItr = mStrings.find(theId);
  return anItr != mStrings.end() ? &anItr->second : nullptr;
}

std::string Properties::GetString(const std::string &theId, const std::string &theDefault) const {
  auto const anItr = mStrings.find(theId);
  return anItr != mStrings.end() ? anItr->second : theDefault;
}

bool Properties::GetBoolean(const std::string &theId, bool theDefault) const {
  auto const anItr = mBooleans.find(theId);
  return anItr != mBooleans.end() ? anItr->second : theDefault;
}

int Properties::GetInteger(const std::string &theId, int theDefault) const {
  auto const anItr = mIntegers.find(theId);
  return anItr != mIntegers.end() ? anItr->second : theDefault;
}

double Properties::GetDouble(const std::string &theId, double theDefault) const {
  auto const anItr = mDoubles.find(theId);
  return anItr != mDoubles.end() ? anItr->second : theDefault;
}

std::vector<std::string> Properties::GetStringVector(const std::string &theId) const {
  auto const anItr = mStringVectors.find(theId);
  return anItr != mStringVectors.end() ? anItr->second : std::vector<std::string>();
}

void Properties::SetString(const std::string &theId, const std::string &theValue) {
  mStrings.insert_or_assign(theId, theValue);
}

void Properties::SetBoolean(const std::string &theId, bool theValue) {
  mBooleans.insert_or_assign(theId, theValue);
}

void Properties::SetInteger(const std::string &theId, int theValue) {
  mIntegers.insert_or_assign(theId, theValue);
}

void Properties::SetDouble(const std::string &theId, double theValue) {
  mDoubles.insert_or_assign(theId, theValue);
}

void Properties::SetStringVector(const std::string &theId, const std::vector<std::string> &theValue) {
  mStringVectors.insert_or_assign(theId, theValue);
}
