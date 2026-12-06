#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>

#include "ImageLib.hpp"

namespace ImageLib::Detail {

bool ValidateDimensions(int theWidth, int theHeight, int theChannels);
bool WriteBinaryFile(const std::filesystem::path &thePath, std::span<const uint8_t> theBytes);

std::optional<DecodedPixels> DecodePng(std::span<const uint8_t> theData);
bool EncodePng(const std::filesystem::path &thePath,
               int theWidth,
               int theHeight,
               int theChannels,
               std::span<const uint8_t> thePixels);

std::optional<DecodedPixels> DecodeJpeg(std::span<const uint8_t> theData);
bool EncodeJpeg(const std::filesystem::path &thePath,
                int theWidth,
                int theHeight,
                std::span<const uint8_t> theRgb);

std::optional<DecodedPixels> DecodeGif(std::span<const uint8_t> theData);

std::optional<DecodedPixels> DecodeBmp(std::span<const uint8_t> theData);
bool EncodeBmp(const std::filesystem::path &thePath,
               int theWidth,
               int theHeight,
               int theChannels,
               std::span<const uint8_t> thePixels);

std::optional<DecodedPixels> DecodeTga(std::span<const uint8_t> theData);
bool EncodeTga(const std::filesystem::path &thePath,
               int theWidth,
               int theHeight,
               int theChannels,
               std::span<const uint8_t> thePixels);

} // namespace ImageLib::Detail
