#pragma once

#include <set>
#include <string>

namespace Sexy {

class Image;

// Writes a web page with all images and the memory they use into a folder, which is cleared first.
void DumpImages(const std::set<Image *> &theImages, const std::string &theFolder);

} // namespace Sexy
