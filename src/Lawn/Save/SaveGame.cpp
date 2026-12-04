#include "Save/SaveGame.hpp"

#include <cstdint>
#include <exception>
#include <fstream>
#include <ios>
#include <iterator>
#include <string>
#include <vector>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Save/SaveContext.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodStringFile.hpp"

using namespace Sexy;

static constexpr int SAVE_VERSION = 1003;

// A saved game is one CBOR document: { version, board }.
bool LawnLoadGame(Board *theBoard, const std::string &theFilePath) {
  std::ifstream aReader(theFilePath + ".data", std::ios::binary);
  if (!aReader.is_open()) {
    return false;
  }

  try {
    std::vector<uint8_t> const aBytes{std::istreambuf_iterator<char>(aReader), std::istreambuf_iterator<char>()};
    SaveContext aContext(*theBoard->mApp, nlohmann::json::from_cbor(aBytes));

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
  std::vector<char> aBytes;
  try {
    SaveContext aContext(*theBoard->mApp);
    int aVersion = SAVE_VERSION;
    aContext.Sync("version", aVersion);
    aContext.Sync("board", *theBoard);
    nlohmann::json::to_cbor(aContext.GetRoot(), aBytes);
  } catch (const std::exception &e) {
    TodErrorMessageBox(TodReplaceString("[SAVE_WRITE_ERROR]", "{ERROR}", e.what()), TodStringTranslate("[SAVE_ERROR_HEADER]"));
    return false;
  }

  std::ofstream aWriter(theFilePath + ".data", std::ios::binary);
  aWriter.write(aBytes.data(), static_cast<std::streamsize>(aBytes.size()));
  return aWriter.good();
}
