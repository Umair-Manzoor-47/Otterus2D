#pragma once

#include "Shader.h"
#include <memory>
#include <string>

namespace otterus_rendering {

	class ShaderLoader
	{
	private:
		static GLuint createProgram(const std::string& vertexShader, const std::string& fragmentShader);
		static GLuint createProgramFromSource(const char* vertexSource, const char* fragmentSource);
		static GLuint createProgramFromShaders(GLuint vertex, GLuint fragment, const char* errorContext);
		static GLuint compileShader(GLuint shaderType, const std::string& filepath);
		static GLuint compileShaderSource(GLuint shaderType, const char* source, const std::string& label);
		static bool compileSuccess(GLuint shader);
		static bool isProgramValid(GLuint program);
		static bool linkShaders(GLuint program, GLuint vertexShader, GLuint fragmentShader);

	public:
		ShaderLoader() = delete;
		static std::shared_ptr<Shader> Create(const std::string& vertexShaderPath, const std::string& fragmentShaderPath);
		static std::shared_ptr<Shader> CreateFromMemory(const char* vertexShaderSource, const char* fragmentShaderSource);
	};

}
