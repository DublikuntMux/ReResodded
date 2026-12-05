#include "Save/SaveGame.hpp"

#include <exception>
#include <format>
#include <fstream>
#include <ios>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>

#include <rapidjson/allocators.h>
#include <rapidjson/document.h>
#include <rapidjson/encodings.h>
#include <rapidjson/error/en.h>
#include <rapidjson/reader.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Save/SaveContext.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodStringFile.hpp"

using namespace Sexy;

static constexpr int SAVE_VERSION = 1004;

// A saved game is one JSON document: { version, board }.
bool LawnLoadGame(Board *theBoard, const std::string &theFilePath) {
  std::ifstream aReader(theFilePath + ".data", std::ios::binary);
  if (!aReader.is_open()) {
    return false;
  }

  try {
    const std::string aContent{std::istreambuf_iterator<char>(aReader), std::istreambuf_iterator<char>()};
    if (aContent.find('\0') != std::string::npos) {
      throw std::runtime_error("Invalid JSON save");
    }
    rapidjson::Document aRoot;
    aRoot.Parse<rapidjson::kParseValidateEncodingFlag | rapidjson::kParseIterativeFlag | rapidjson::kParseFullPrecisionFlag>(
        aContent.data(), aContent.size());
    if (aRoot.HasParseError()) {
      throw std::runtime_error(std::format("{} (byte {})", rapidjson::GetParseError_En(aRoot.GetParseError()), aRoot.GetErrorOffset()));
    }
    SaveContext aContext(*theBoard->mApp, std::move(aRoot));

    int aVersion = 0;
    aContext.Sync("version", aVersion);
    if (aVersion != SAVE_VERSION) {
      const std::string aMessage = TodReplaceNumberString("[SAVE_VERSION_ERROR]", "{EXPECTED}", SAVE_VERSION);
      TodErrorMessageBox(TodReplaceNumberString(aMessage, "{ACTUAL}", aVersion), TodStringTranslate("[SAVE_ERROR_HEADER]"));
      return false;
    }
    aContext.Sync("board", *theBoard);
  } catch (const std::exception &e) {
    TodErrorMessageBox(TodReplaceString("[SAVE_READ_ERROR]", "{ERROR}", e.what()), TodStringTranslate("[SAVE_ERROR_HEADER]"));
    return false;
  }

  theBoard->mApp->mGameScene = GameScenes::SCENE_PLAYING;
  return true;
}

bool LawnSaveGame(Board *theBoard, const std::string &theFilePath) {
  rapidjson::StringBuffer aContent;
  try {
    SaveContext aContext(*theBoard->mApp);
    int aVersion = SAVE_VERSION;
    aContext.Sync("version", aVersion);
    aContext.Sync("board", *theBoard);
    rapidjson::Writer<rapidjson::StringBuffer, rapidjson::UTF8<>, rapidjson::UTF8<>, rapidjson::CrtAllocator,
                      rapidjson::kWriteValidateEncodingFlag>
        aWriter(aContent);
    if (!aContext.GetRoot().Accept(aWriter)) {
      throw std::runtime_error("Invalid JSON value in save");
    }
  } catch (const std::exception &e) {
    TodErrorMessageBox(TodReplaceString("[SAVE_WRITE_ERROR]", "{ERROR}", e.what()), TodStringTranslate("[SAVE_ERROR_HEADER]"));
    return false;
  }

  std::ofstream aWriter(theFilePath + ".data", std::ios::binary);
  aWriter.write(aContent.GetString(), static_cast<std::streamsize>(aContent.GetSize()));
  aWriter.close();
  return aWriter.good();
}
