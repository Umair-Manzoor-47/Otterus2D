#include "ShaderLoader.h"
#include <fstream>
#include <logger/Logger.h>

namespace otterus_rendering {

    GLuint ShaderLoader::createProgramFromShaders(GLuint vertex, GLuint fragment, const char* errorContext)
    {
        if (vertex == 0 || fragment == 0)
        {
            if (vertex != 0) glDeleteShader(vertex);
            if (fragment != 0) glDeleteShader(fragment);
            return 0;
        }

        const GLuint program = glCreateProgram();
        if (!linkShaders(program, vertex, fragment))
        {
            OTTERUS_ERROR("Failed to link {}.", errorContext);
            return 0;
        }

        return program;
    }

    GLuint ShaderLoader::createProgram(const std::string& vertexShader, const std::string& fragmentShader)
    {
        const GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexShader);
        const GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentShader);
        return createProgramFromShaders(vertex, fragment, "shader");
    }

    GLuint ShaderLoader::createProgramFromSource(const char* vertexSource, const char* fragmentSource)
    {
        if (!vertexSource || !fragmentSource)
            return 0;

        const GLuint vertex = compileShaderSource(GL_VERTEX_SHADER, vertexSource, "<embedded vertex shader>");
        const GLuint fragment = compileShaderSource(GL_FRAGMENT_SHADER, fragmentSource, "<embedded fragment shader>");
        return createProgramFromShaders(vertex, fragment, "embedded shader");
    }

    GLuint ShaderLoader::compileShaderSource(GLuint shaderType, const char* source, const std::string& label)
    {
        const GLuint shaderID = glCreateShader(shaderType);
        glShaderSource(shaderID, 1, &source, nullptr);
        glCompileShader(shaderID);

        if (!compileSuccess(shaderID))
        {
            OTTERUS_ERROR("Failed to compile shader [{0}].", label);
            return 0;
        }

        return shaderID;
    }

    GLuint ShaderLoader::compileShader(GLuint shaderType, const std::string& filepath)
    {
        std::ifstream ifs(filepath);
        if (ifs.fail())
        {
            OTTERUS_ERROR("Failed to open shader file [{0}].", filepath);
            return 0;
        }

        std::string contents{};
        std::string line;
        while (std::getline(ifs, line))
        {
            contents += line + "\n";
        }
        ifs.close();

        return compileShaderSource(shaderType, contents.c_str(), filepath);
    }

    bool ShaderLoader::compileSuccess(GLuint shader)
    {
        GLint status;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &status);

        if (status != GL_TRUE)
        {
            GLint maxLength;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &maxLength);

            std::string errorLog(maxLength, ' ');
            glGetShaderInfoLog(shader, maxLength, &maxLength, errorLog.data());
            OTTERUS_ERROR("Failed to compile shader, {0}", errorLog);

            glDeleteShader(shader);
            return false;
        }

        return true;
    }

    bool ShaderLoader::isProgramValid(GLuint program)
    {
        GLint status;
        glGetProgramiv(program, GL_LINK_STATUS, &status);

        if (status != GL_TRUE)
        {
            GLint maxLength;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &maxLength);

            std::string errorLog(maxLength, ' ');
            glGetProgramInfoLog(program, maxLength, &maxLength, errorLog.data());
            OTTERUS_ERROR("Shader program failed to link, {0}", errorLog);

            return false;
        }

        return true;
    }

    bool ShaderLoader::linkShaders(GLuint program, GLuint vertexShader, GLuint fragmentShader)
    {
        glAttachShader(program, vertexShader);
        glAttachShader(program, fragmentShader);

        glLinkProgram(program);

        if (!isProgramValid(program))
        {
            glDeleteProgram(program);
            glDeleteShader(vertexShader);
            glDeleteShader(fragmentShader);
            return false;
        }

        glDetachShader(program, vertexShader);
        glDetachShader(program, fragmentShader);

        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        return true;
    }

    std::shared_ptr<Shader> ShaderLoader::Create(const std::string& vertexShaderPath, const std::string& fragmentShaderPath)
    {
        const GLuint program = createProgram(vertexShaderPath, fragmentShaderPath);
        if (program)
            return std::make_shared<Shader>(program, vertexShaderPath, fragmentShaderPath);

        return nullptr;
    }

    std::shared_ptr<Shader> ShaderLoader::CreateFromMemory(const char* vertexShaderSource, const char* fragmentShaderSource)
    {
        const GLuint program = createProgramFromSource(vertexShaderSource, fragmentShaderSource);
        if (program)
            return std::make_shared<Shader>(program, "", "");

        return nullptr;
    }
}
