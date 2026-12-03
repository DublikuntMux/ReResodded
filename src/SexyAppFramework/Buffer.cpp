#include "Buffer.hpp"

#include <algorithm>
#include <array>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>

#include "Debug.hpp"

using namespace Sexy;

namespace {

constexpr uint32_t POLYNOMIAL = 0x04C11DB7u;
constexpr std::string_view WEB_ENCODE_MAP = ".-0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

// clang-format off
constexpr std::array<int, 256> WEB_DECODE_MAP = {
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0, -1, 1, 0, -1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
    -1, -1, -1, -1, -1, -1, -1, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33,
    34, 35, 36, 37, -1, -1, -1, -1, -1, -1, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56,
    57, 58, 59, 60, 61, 62, 63, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
};
// clang-format on

//----------------------------------------------------------------------------
// Generate the table of CRC remainders for all possible bytes.
//----------------------------------------------------------------------------
constexpr auto CRCTable() {
  std::array<uint32_t, 256> aTable{};
  for (size_t i = 0; i < aTable.size(); ++i) {
    uint32_t aRemainder = static_cast<uint32_t>(i) << 24u;
    for (int j = 0; j < 8; ++j) {
      const bool aCarry = (aRemainder & 0x80000000u) != 0;
      aRemainder <<= 1u;
      if (aCarry) {
        aRemainder ^= POLYNOMIAL;
      }
    }
    aTable[i] = aRemainder;
  }
  return aTable;
}

uint32_t UpdateCRC(uint32_t theChecksum, std::span<const uint8_t> theBytes) {
  constexpr auto TABLE = CRCTable();
  for (const auto aByte : theBytes) {
    const auto anIndex = static_cast<uint8_t>((theChecksum >> 24u) ^ aByte);
    theChecksum = (theChecksum << 8u) ^ TABLE[anIndex];
  }
  return theChecksum;
}

//----------------------------------------------------------------------------
// Stream UTF8 data in a const char* to keep receiving wchar_ts
//----------------------------------------------------------------------------
int GetUTF8Char(const uint8_t **theBuffer, int theLen, wchar_t *theChar) {
  static constexpr auto MASKS = std::to_array<unsigned int>({
      0xC0, // 1 extra byte
      0xE0, // 2 extra bytes
      0xF0, // 3 extra bytes
      0xF8, // 4 extra bytes
      0xFC, // 5 extra bytes
  });

  if (theLen <= 0) {
    return 0;
  }

  const uint8_t *aBuffer = *theBuffer;

  unsigned int aTempChar = *aBuffer++;
  if ((aTempChar & 0x80u) != 0) {
    if ((aTempChar & 0xC0u) != 0xC0) {
      return 0; // sanity check: high bit should not be set without the next highest bit being set, too.
    }

    std::array<unsigned int, 6> aBytesRead{};
    aBytesRead.front() = aTempChar;
    size_t aByteIndex = 1;

    int aLen = 1;
    for (; aLen < static_cast<int>(MASKS.size()); ++aLen) {
      if ((aTempChar & MASKS[aLen]) == ((MASKS[aLen] << 1u) & MASKS[aLen])) {
        break;
      }
    }
    if (aLen >= static_cast<int>(MASKS.size())) {
      return 0;
    }

    aTempChar &= ~MASKS[aLen];
    int const aTotalLen = aLen + 1;

    if (aTotalLen < 2 || aTotalLen > 6) {
      return 0;
    }

    unsigned int anExtraChar = 0;
    while (aLen > 0 && (aBuffer - *theBuffer) < theLen) {
      anExtraChar = *aBuffer++;
      if ((anExtraChar & 0xC0u) != 0x80) {
        return 0; // sanity check: high bit set, and next highest bit NOT set.
      }

      aBytesRead[aByteIndex++] = anExtraChar;

      aTempChar = (aTempChar << 6u) | (anExtraChar & 0x3Fu);
      --aLen;
    }
    if (aLen > 0) {
      return 0; // ran out of data before ending sequence
    }

    // validate substrings
    bool aValid = true;
    switch (aTotalLen) {
    case 2:
      aValid = (aBytesRead[0] & 0x3Eu) != 0;
      break;
    case 3:
      aValid = (aBytesRead[0] & 0x1Fu) != 0 || (aBytesRead[1] & 0x20u) != 0;
      break;
    case 4:
      aValid = (aBytesRead[0] & 0x0Fu) != 0 || (aBytesRead[1] & 0x30u) != 0;
      break;
    case 5:
      aValid = (aBytesRead[0] & 0x07u) != 0 || (aBytesRead[1] & 0x38u) != 0;
      break;
    case 6:
      aValid = (aBytesRead[0] & 0x03u) != 0 || (aBytesRead[1] & 0x3Cu) != 0;
      break;
    default:
      return 0;
    }
    if (!aValid) {
      return 0;
    }
  }

  const auto aConsumedCount = static_cast<int>(aBuffer - *theBuffer);

  if ((aTempChar >= 0xD800 && aTempChar <= 0xDFFF) || (aTempChar >= 0xFFFE && aTempChar <= 0xFFFF)) {
    return 0;
  }

  *theChar = static_cast<wchar_t>(aTempChar);

  *theBuffer = aBuffer;
  return aConsumedCount;
}

} // namespace

std::string Buffer::ToWebString() const {
  std::string aString;
  int aSizeBits = mWriteBitPos;

  int const anOldReadBitPos = mReadBitPos;
  mReadBitPos = 0;

  std::string aStr;
  aStr = std::format("{:08X}", aSizeBits);
  aString += aStr;

  int const aNumChars = (aSizeBits + 5) / 6;
  for (int aCharNum = 0; aCharNum < aNumChars; aCharNum++) {
    aString += WEB_ENCODE_MAP[ReadNumBits(6, false)];
  }

  mReadBitPos = anOldReadBitPos;

  return aString;
}

bool Buffer::ToUTF8String(std::string *theString) const {
  if (!theString) {
    return false;
  }

  const uint8_t *aData = GetDataPtr();
  const int aLength = GetDataLen();
  if (aData == nullptr || aLength <= 0) {
    theString->clear();
    return true;
  }

  const bool aHasBom = aLength >= 3 && std::memcmp(aData, "\xEF\xBB\xBF", 3) == 0;
  theString->assign(aData + (aHasBom ? 3 : 0), aData + aLength);

  return true;
}

void Buffer::FromWebString(const std::string &theString) {
  Clear();

  if (theString.size() < 8) {
    return;
  }

  uint32_t aSizeBits = 0;

  for (unsigned int aDigitNum = 0; aDigitNum < 8; aDigitNum++) {
    char const aChar = theString[aDigitNum];
    int aVal = 0;

    if ((aChar >= '0') && (aChar <= '9')) {
      aVal = aChar - '0';
    } else if ((aChar >= 'A') && (aChar <= 'F')) {
      aVal = (aChar - 'A') + 10;
    } else if ((aChar >= 'a') && (aChar <= 'f')) {
      aVal = (aChar - 'a') + 10;
    }

    aSizeBits |= static_cast<uint32_t>(aVal) << ((7u - aDigitNum) * 4u);
  }

  if (aSizeBits > static_cast<uint32_t>(INT_MAX)) {
    return;
  }
  size_t aCharIdx = 8;
  int aNumBitsLeft = static_cast<int>(aSizeBits);
  while (aNumBitsLeft > 0 && aCharIdx < theString.size()) {
    auto const aChar = static_cast<uint8_t>(theString[aCharIdx++]);
    int const aVal = WEB_DECODE_MAP[aChar];
    int const aNumBits = std::min(aNumBitsLeft, 6);
    WriteNumBits(aVal, aNumBits);
    aNumBitsLeft -= aNumBits;
  }

  SeekFront();
}

void Buffer::SeekFront() const {
  mReadBitPos = 0;
}

void Buffer::Clear() {
  mReadBitPos = 0;
  mWriteBitPos = 0;
  mDataBitSize = 0;
  mData.clear();
}

void Buffer::WriteByte(uint8_t theByte) {
  if (mWriteBitPos % 8 == 0) {
    mData.push_back(theByte);
  } else {
    const auto anOffset = static_cast<unsigned int>(mWriteBitPos % 8);
    const unsigned int aValue = theByte;
    mData[mWriteBitPos / 8] |= static_cast<uint8_t>(aValue << anOffset);
    mData.push_back(static_cast<uint8_t>(aValue >> (8u - anOffset)));
  }

  mWriteBitPos += 8;
  mDataBitSize = std::max(mDataBitSize, mWriteBitPos);
}

void Buffer::WriteNumBits(int theNum, int theBits) {
  if (theBits <= 0) {
    return;
  }
  theBits = std::min(theBits, 32);
  for (unsigned int aBitNum = 0; aBitNum < static_cast<unsigned int>(theBits); ++aBitNum) {
    if (mWriteBitPos % 8 == 0) {
      mData.push_back(0);
    }
    if ((static_cast<uint32_t>(theNum) & (1U << aBitNum)) != 0) {
      mData[mWriteBitPos / 8] |= static_cast<uint8_t>(1u << static_cast<unsigned int>(mWriteBitPos % 8));
    }
    mWriteBitPos++;
  }

  mDataBitSize = std::max(mDataBitSize, mWriteBitPos);
}

int Buffer::GetBitsRequired(int theNum, bool theIsSigned) {
  uint32_t const aUNum = (theNum < 0) ? static_cast<uint32_t>(-(theNum + 1)) : static_cast<uint32_t>(theNum);

  int aNumBits = 0;
  while (aNumBits < 32 && aUNum >= (1u << static_cast<unsigned int>(aNumBits))) {
    aNumBits++;
  }

  if (theIsSigned) {
    aNumBits++;
  }

  return aNumBits;
}

void Buffer::WriteBoolean(bool theBool) {
  WriteByte(theBool ? 1 : 0);
}

void Buffer::WriteShort(short theShort) {
  WriteByte(static_cast<uint8_t>(theShort));
  WriteByte(static_cast<uint8_t>(static_cast<uint16_t>(theShort) >> 8u));
}

void Buffer::WriteLong(long theLong) {
  WriteByte(static_cast<uint8_t>(theLong));
  WriteByte(static_cast<uint8_t>(static_cast<uint32_t>(theLong) >> 8u));
  WriteByte(static_cast<uint8_t>(static_cast<uint32_t>(theLong) >> 16u));
  WriteByte(static_cast<uint8_t>(static_cast<uint32_t>(theLong) >> 24u));
}

void Buffer::WriteString(const std::string &theString) {
  WriteShort(static_cast<short>(theString.length()));
  for (const char aByte : theString) {
    WriteByte(static_cast<uint8_t>(static_cast<unsigned char>(aByte)));
  }
}

void Buffer::WriteUTF8String(const std::wstring &theString) {
  const int aWriteOffset = mWriteBitPos % 8;
  if (aWriteOffset != 0) {
    mWriteBitPos += 8 - aWriteOffset;
  }

  WriteShort(static_cast<short>(theString.length()));
  for (int i = 0; i < static_cast<int>(theString.length()); ++i) {
    const auto c =
        static_cast<unsigned int>(static_cast<std::make_unsigned_t<wchar_t>>(theString[i])); // just in case wchar_t is only 16 bits, and it generally is in visual studio
    if (c < 0x80) {
      WriteByte(static_cast<uint8_t>(c));
    } else if (c < 0x800) {
      WriteByte(static_cast<uint8_t>(0xC0u | (c >> 6u)));
      WriteByte(static_cast<uint8_t>(0x80u | (c & 0x3Fu)));
    } else if (c < 0x10000) {
      WriteByte(static_cast<uint8_t>(0xE0u | c >> 12u));
      WriteByte(static_cast<uint8_t>(0x80u | ((c >> 6u) & 0x3Fu)));
      WriteByte(static_cast<uint8_t>(0x80u | (c & 0x3Fu)));
    } else if (c < 0x110000) {
      WriteByte(static_cast<uint8_t>(0xF0u | (c >> 18u)));
      WriteByte(static_cast<uint8_t>(0x80u | ((c >> 12u) & 0x3Fu)));
      WriteByte(static_cast<uint8_t>(0x80u | ((c >> 6u) & 0x3Fu)));
      WriteByte(static_cast<uint8_t>(0x80u | (c & 0x3Fu)));
    } // are the remaining ranges really necessary? add if so!
  }
}

void Buffer::WriteLine(const std::string &theString) {
  for (const auto aChar : theString) {
    WriteByte(static_cast<uint8_t>(aChar));
  }
  WriteByte('\r');
  WriteByte('\n');
}

void Buffer::WriteBuffer(const ByteVector &theBuffer) {
  WriteLong(static_cast<long>(theBuffer.size()));
  for (unsigned char const aChar : theBuffer) {
    WriteByte(aChar);
  }
}

void Buffer::WriteBytes(const uint8_t *theByte, int theCount) {
  for (int i = 0; i < theCount; i++) {
    WriteByte(theByte[i]);
  }
}

void Buffer::SetData(const ByteVector &theBuffer) {
  if (theBuffer.size() > static_cast<size_t>(INT_MAX / 8)) {
    throw std::length_error("Buffer data exceeds the supported bit count");
  }
  mData = theBuffer;
  mDataBitSize = static_cast<int>(mData.size() * 8);
}

void Buffer::SetData(uint8_t *thePtr, int theCount) {
  if (theCount > INT_MAX / 8) {
    throw std::length_error("Buffer data exceeds the supported bit count");
  }
  mData.clear();
  if (thePtr != nullptr && theCount > 0) {
    mData.insert(mData.begin(), thePtr, thePtr + theCount);
  }
  mDataBitSize = static_cast<int>(mData.size() * 8);
}

uint8_t Buffer::ReadByte() const {
  if (mReadBitPos < 0 || (mReadBitPos + 7) / 8 >= static_cast<int>(mData.size())) {
    return 0; // Underflow
  }

  if (mReadBitPos % 8 == 0) {
    uint8_t const b = mData[mReadBitPos / 8];
    mReadBitPos += 8;
    return b;
  }
  const auto anOffset = static_cast<unsigned int>(mReadBitPos % 8);
  const unsigned int aFirst = mData[mReadBitPos / 8];
  const unsigned int aSecond = mData[(mReadBitPos / 8) + 1];
  mReadBitPos += 8;
  return static_cast<uint8_t>((aFirst >> anOffset) | (aSecond << (8u - anOffset)));
}

int Buffer::ReadNumBits(int theBits, bool theIsSigned) const {
  if (theBits <= 0 || mReadBitPos < 0) {
    return 0;
  }
  theBits = std::min(theBits, 32);
  int const aByteLength = static_cast<int>(mData.size());

  uint32_t aNum = 0;
  bool aBset = false;
  for (unsigned int aBitNum = 0; aBitNum < static_cast<unsigned int>(theBits); ++aBitNum) {
    int const aBytePos = mReadBitPos / 8;

    if (aBytePos >= aByteLength) {
      break;
    }

    aBset = (mData[aBytePos] & (1u << static_cast<unsigned int>(mReadBitPos % 8))) != 0;
    if (aBset) {
      aNum |= (1U << aBitNum);
    }

    mReadBitPos++;
  }

  if (theIsSigned && aBset) { // sign extend
    for (auto aBitNum = static_cast<unsigned int>(theBits); aBitNum < 32u; ++aBitNum) {
      aNum |= (1U << aBitNum);
    }
  }

  return static_cast<int>(aNum);
}

bool Buffer::ReadBoolean() const {
  return ReadByte() != 0;
}

short Buffer::ReadShort() const {
  unsigned int aShort = ReadByte();
  aShort |= static_cast<unsigned int>(ReadByte()) << 8u;
  return static_cast<short>(aShort);
}

long Buffer::ReadLong() const {
  uint32_t aLong = ReadByte();
  aLong |= static_cast<uint32_t>(ReadByte()) << 8u;
  aLong |= static_cast<uint32_t>(ReadByte()) << 16u;
  aLong |= static_cast<uint32_t>(ReadByte()) << 24u;

  return static_cast<long>(static_cast<int32_t>(aLong));
}

std::string Buffer::ReadString() const {
  std::string aString;
  int const aLen = ReadShort();
  if (aLen > 0) {
    aString.reserve(static_cast<size_t>(aLen));
    for (int i = 0; i < aLen; i++) {
      aString += static_cast<char>(ReadByte());
    }
  }

  return aString;
}

std::wstring Buffer::ReadUTF8String() const {
  const int aReadOffset = mReadBitPos % 8;
  if (aReadOffset != 0) {
    mReadBitPos += 8 - aReadOffset;
  }

  std::wstring aString;
  int const aLen = ReadShort();
  if (aLen <= 0 || (mReadBitPos / 8) >= static_cast<int>(mData.size())) {
    return aString;
  }

  const uint8_t *aStart = mData.data() + (mReadBitPos / 8);
  const uint8_t *aData = aStart;
  int aDataSizeBytes = (mDataBitSize - mReadBitPos) / 8;

  int i = 0;
  for (; aDataSizeBytes > 0 && i < aLen; ++i) {
    wchar_t aChar = 0;
    int const aConsumed = GetUTF8Char(&aData, aDataSizeBytes, &aChar);
    if (aConsumed == 0) {
      break;
    }
    aDataSizeBytes -= aConsumed;

    aString += aChar;
  }
  mReadBitPos += static_cast<int>((aData - aStart) * 8);
  DebugAssert([&] { return i == aLen; }); // if this fires, the UTF-8 data was malformed.

  return aString;
}

std::string Buffer::ReadLine() const {
  std::string aString;

  for (;;) {
    const auto c = static_cast<char>(ReadByte());

    if ((c == 0) || (c == '\n')) {
      break;
    }

    if (c != '\r') {
      aString += c;
    }
  }

  return aString;
}

void Buffer::ReadBytes(uint8_t *theData, int theLen) const {
  if (theData == nullptr || theLen <= 0) {
    return;
  }
  for (int i = 0; i < theLen; i++) {
    theData[i] = ReadByte();
  }
}

void Buffer::ReadBuffer(ByteVector *theByteVector) const {
  if (theByteVector == nullptr) {
    return;
  }
  theByteVector->clear();

  auto const aLength = static_cast<uint32_t>(ReadLong());
  size_t const aRemaining = (mReadBitPos >= 0 && static_cast<size_t>(mReadBitPos / 8) <= mData.size())
                                ? (mData.size() - static_cast<size_t>(mReadBitPos / 8))
                                : 0;
  if (aLength == 0 || aLength > aRemaining || aLength > static_cast<uint32_t>(INT_MAX)) {
    return;
  }
  theByteVector->resize(aLength);
  ReadBytes(theByteVector->data(), static_cast<int>(aLength));
}

const uint8_t *Buffer::GetDataPtr() const {
  if (mData.empty()) {
    return nullptr;
  }
  return mData.data();
}

int Buffer::GetDataLen() const {
  return (mDataBitSize + 7) / 8; // Round up
}

int Buffer::GetDataLenBits() const {
  return mDataBitSize;
}

uint32_t Buffer::GetCRC32(uint32_t theSeed) const {
  return UpdateCRC(theSeed, mData);
}

bool Buffer::AtEnd() const {
  return mReadBitPos >= mDataBitSize;
}

bool Buffer::PastEnd() const {
  return mReadBitPos > mDataBitSize;
}
