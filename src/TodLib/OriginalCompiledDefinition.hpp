#pragma once

#if SEXY_IS_X86

#include <string>

class DefMap;

namespace LegacyDefinition {
bool DefinitionReadCompiledFile(const std::string &theCompiledFilePath, const DefMap *theDefMap, void *theDefinition);
}

#endif
