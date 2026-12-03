#pragma once

#include <string>
#include <unordered_map>

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "SexyMatrix.hpp"

namespace Sexy {
class Shader {
private:
  GLuint mProgramID = 0;
  std::string mVertSource;
  std::string mFragSource;
  mutable std::unordered_map<std::string, GLint> mUniformCache;

  static GLuint CompileShader(GLenum theType, const std::string &theSource);
  GLint GetUniformLocation(const std::string &theName) const;

public:
  GLint mLocProjection = -1;
  GLint mLocUseTexture = -1;
  GLint mLocBlendMode = -1;
  GLint mLocTexture = -1;

  Shader() = default;
  Shader(const Shader &) = delete;
  Shader &operator=(const Shader &) = delete;
  ~Shader();

  bool LoadFromSource(const std::string &theVertShader, const std::string &theFragShader);
  // Deletes the program, as the OpenGL context is going to be. Reload makes it again.
  void Unload();
  bool Reload();

  void Use() const;
  GLuint GetID() const {
    return mProgramID;
  }

  void SetUniform(const std::string &theName, int theValue) const;
  void SetUniform(const std::string &theName, unsigned int theValue) const;
  void SetUniform(const std::string &theName, float theValue) const;
  void SetUniform(const std::string &theName, const float &x, const float &y) const;
  void SetUniform(const std::string &theName, const float &x, const float &y, const float &z, const float &w) const;
  void SetUniform(const std::string &theName, const SexyMatrix4 &theMatrix) const;
  void SetUniform(const std::string &theName, const glm::mat4 &theMatrix) const;
};

} // namespace Sexy
