#include "Shader.h"

Core::Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath)
{
    std::string vertexCode, fragmentCode;

    if (std::filesystem::exists(vertexPath) && std::filesystem::exists(fragmentPath))
    {
        vertexCode = Utility::ReadFile(vertexPath);
        fragmentCode = Utility::ReadFile(fragmentPath);
    }
    else
    {
#ifndef NDEBUG
        Log::Warn("Core", "Shader", "Trying to read the string directly because the given string could not be found as shader file path");
#endif

        vertexCode = vertexPath;
        fragmentCode = fragmentPath;
    }

    const char* vertexSource = vertexCode.c_str();
    const char* fragmentSource = fragmentCode.c_str();

    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexSource, NULL);
    glCompileShader(vertexShader);
    Error(vertexShader, "Vertex Shader");

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentSource, NULL);
    glCompileShader(fragmentShader);
    Error(fragmentShader, "Fragment Shader");

    programID = glCreateProgram();
    glAttachShader(programID, vertexShader);
    glAttachShader(programID, fragmentShader);
    glLinkProgram(programID);
    Error(programID, "Shader Program");

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

Core::Shader::~Shader()
{
    Delete();
}

void Core::Shader::Activate()
{
    glUseProgram(programID);
}

void Core::Shader::Delete()
{
    glDeleteProgram(programID);
    programID = 0;
}

void Core::Shader::Error(GLuint shader, const std::string& type)
{
    GLint completed;
    char infoLog[1024];

    if (type == "Shader Program")
    {
        glGetProgramiv(shader, GL_LINK_STATUS, &completed);

        if (completed == GL_FALSE)
        {
            glGetProgramInfoLog(shader, 1024, NULL, infoLog);
            Log::Error("Core", "Shader", std::format("{}", infoLog));
        }
    }
    else
    {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &completed);

        if (completed == GL_FALSE)
        {
            glGetShaderInfoLog(shader, 1024, NULL, infoLog);
            Log::Error("Core", "Shader", std::format("{}", infoLog));
        }
    }
}
