#include "Shader.hpp"

#include <array>
#include <format>
#include <print>
#include <string>

#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

#include "SexyMatrix.hpp"

using namespace Sexy;

Shader::~Shader() {
  Unload();
}

void Shader::Unload() {
  if (mProgramID != 0u) {
    glDeleteProgram(mProgramID);
  }
  mProgramID = 0;
  mUniformCache.clear();
}

bool Shader::Reload() {
  return LoadFromSource(std::string(mVertSource), std::string(mFragSource));
}

bool Shader::LoadFromSource(const std::string &theVertShader, const std::string &theFragShader) {
  Unload();
  mVertSource = theVertShader;
  mFragSource = theFragShader;
  mLocProjection = -1;
  mLocUseTexture = -1;
  mLocBlendMode = -1;
  mLocTexture = -1;

  GLuint const aVertexShader = CompileShader(GL_VERTEX_SHADER, theVertShader);
  GLuint const aFragmentShader = CompileShader(GL_FRAGMENT_SHADER, theFragShader);

  if ((aVertexShader == 0u) || (aFragmentShader == 0u)) {
    if (aVertexShader == 0u) {
      std::print("[SexyAppFramework] - Failed to load Vertex Shader:\n{}\n", theVertShader);
    }
    if (aFragmentShader == 0u) {
      std::print("[SexyAppFramework] - Failed to load Fragment Shader:\n{}\n", theFragShader);
    }

    if (aVertexShader != 0u) {
      glDeleteShader(aVertexShader);
    }
    if (aFragmentShader != 0u) {
      glDeleteShader(aFragmentShader);
    }
    return false;
  }

  GLuint const aProgram = glCreateProgram();
  glAttachShader(aProgram, aVertexShader);
  glAttachShader(aProgram, aFragmentShader);
  glLinkProgram(aProgram);

  glDeleteShader(aVertexShader);
  glDeleteShader(aFragmentShader);

  GLint aSuccess = GL_FALSE;
  glGetProgramiv(aProgram, GL_LINK_STATUS, &aSuccess);
  if (aSuccess != GL_TRUE) {
    std::array<char, 512> aLog{};
    glGetProgramInfoLog(aProgram, static_cast<GLsizei>(aLog.size()), nullptr, aLog.data());
    std::print("[SexyAppFramework] - Failed to link OpenGL Shader: {}\n", aLog.data());
    glDeleteProgram(aProgram);
    return false;
  }

  mProgramID = aProgram;
  mLocProjection = glGetUniformLocation(mProgramID, "uProjection");
  mLocUseTexture = glGetUniformLocation(mProgramID, "uUseTexture");
  mLocBlendMode = glGetUniformLocation(mProgramID, "uBlendMode");
  mLocTexture = glGetUniformLocation(mProgramID, "uTexture");
  return true;
}

void Shader::Use() const {
  glUseProgram(mProgramID);
}

GLuint Shader::CompileShader(GLenum theType, const std::string &theSource) {
  GLuint const aShader = glCreateShader(theType);
  const char *src = theSource.c_str();
  glShaderSource(aShader, 1, &src, nullptr);
  glCompileShader(aShader);

  GLint aSuccess = GL_FALSE;
  glGetShaderiv(aShader, GL_COMPILE_STATUS, &aSuccess);
  if (aSuccess != GL_TRUE) {
    std::array<char, 512> aLog{};
    glGetShaderInfoLog(aShader, static_cast<GLsizei>(aLog.size()), nullptr, aLog.data());
    std::print("[SexyAppFramework] - Shader compile error: {}\n", aLog.data());
    glDeleteShader(aShader);
    return 0;
  }

  return aShader;
}

GLint Shader::GetUniformLocation(const std::string &theName) const {
  auto const it = mUniformCache.find(theName);
  if (it != mUniformCache.end()) {
    return it->second;
  }

  GLint pos = glGetUniformLocation(mProgramID, theName.c_str());
  mUniformCache.emplace(theName, pos);
  return pos;
}

void Shader::SetUniform(const std::string &theName, int theValue) const {
  GLint const loc = GetUniformLocation(theName);
  if (loc != -1) {
    glUniform1i(loc, theValue);
  }
}

void Shader::SetUniform(const std::string &theName, unsigned int theValue) const {
  GLint const loc = GetUniformLocation(theName);
  if (loc != -1) {
    glUniform1ui(loc, theValue);
  }
}

void Shader::SetUniform(const std::string &theName, float theValue) const {
  GLint const loc = GetUniformLocation(theName);
  if (loc != -1) {
    glUniform1f(loc, theValue);
  }
}

void Shader::SetUniform(const std::string &theName, const float &x, const float &y) const {
  GLint const loc = GetUniformLocation(theName);
  if (loc != -1) {
    glUniform2f(loc, x, y);
  }
}

void Shader::SetUniform(const std::string &theName, const float &x, const float &y, const float &z, const float &w) const {
  GLint const loc = GetUniformLocation(theName);
  if (loc != -1) {
    glUniform4f(loc, x, y, z, w);
  }
}

void Shader::SetUniform(const std::string &theName, const SexyMatrix4 &theMatrix) const {
  GLint const loc = GetUniformLocation(theName);
  if (loc != -1) {
    glUniformMatrix4fv(loc, 1, GL_TRUE, theMatrix.m[0].data());
  }
}

void Shader::SetUniform(const std::string &theName, const glm::mat4 &theMatrix) const {
  GLint const loc = GetUniformLocation(theName);
  if (loc != -1) {
    glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(theMatrix));
  }
}
