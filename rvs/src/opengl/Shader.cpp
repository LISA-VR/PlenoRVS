/* The copyright in this software is being made available under the BSD
* License, included below. This software may be subject to other third party
* and contributor rights, including patent rights, and no such rights are
* granted under this license.
*
* Copyright (c) 2010-2018, ITU/ISO/IEC
* All rights reserved.
*
* Redistribution and use in source and binary forms, with or without
* modification, are permitted provided that the following conditions are met:
*
*  * Redistributions of source code must retain the above copyright notice,
*    this list of conditions and the following disclaimer.
*  * Redistributions in binary form must reproduce the above copyright notice,
*    this list of conditions and the following disclaimer in the documentation
*    and/or other materials provided with the distribution.
*  * Neither the name of the ITU/ISO/IEC nor the names of its contributors may
*    be used to endorse or promote products derived from this software without
*    specific prior written permission.
*
* THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
* AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
* IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
* ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS
* BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
* CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
* SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
* INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
* CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
* ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
* THE POSSIBILITY OF SUCH DAMAGE.
*/

/*
Original authors:

Universite Libre de Bruxelles, Brussels, Belgium:
  Sarah Fachada, Sarah.Fernandes.Pinto.Fachada@ulb.ac.be
  Daniele Bonatto, Daniele.Bonatto@ulb.ac.be

Koninklijke Philips N.V., Eindhoven, The Netherlands:
  Bart Kroon, bart.kroon@philips.com
  Bart Sonneveldt, bart.sonneveldt@philips.com
*/

#include <rvslib/opengl/Shader.hpp>

#include <iostream>
#include <cassert>

#include <rvslib/Pipeline.hpp>

#include <fstream>

namespace rvs
{
	namespace opengl
	{
		void Shader::shader_compile_errors(const GLuint & object, GLenum shader_type, std::filesystem::path shader_name) {
			GLint success;
			GLchar infoLog[1024];

			if (shader_type == GL_PROGRAM) {
				glGetProgramiv(object, GL_LINK_STATUS, &success);
				if (!success) {
					std::cerr << "------------------------ OpenGL --------------------------" << std::endl;
					glGetProgramInfoLog(object, 1024, NULL, infoLog);
					std::cerr << "[SHADER ERROR] Link-time error for the shader program ID " << object;
					std::cerr << " for files " << shader_name << "." << std::endl;
					std::cerr << infoLog << std::endl;
					std::cerr << "----------------------------------------------------------" << std::endl;
				}
			}
			else {
				glGetShaderiv(object, GL_COMPILE_STATUS, &success);
				if (!success) {
					std::cerr << "------------------------ OpenGL --------------------------" << std::endl;
					glGetShaderInfoLog(object, 1024, NULL, infoLog);
					std::cerr << "[SHADER ERROR] Compile-time error for " << shader_type2string(shader_type) << "shader";
					std::cerr << " in file " << shader_name << "." << std::endl;
					std::cerr << infoLog << std::endl;
					std::cerr << "----------------------------------------------------------" << std::endl;
				}
			}
		}

		std::string Shader::shader_type2string(GLenum shaderType) {
			std::string ret;

			switch (shaderType) {
			case GL_COMPUTE_SHADER:
				ret = "Compute";
				break;
			case GL_VERTEX_SHADER:
				ret = "Vertex";
				break;
			case GL_TESS_CONTROL_SHADER:
				ret = "Tessellation Control";
				break;
			case GL_TESS_EVALUATION_SHADER:
				ret = "Tessellation Evaluation";
				break;
			case GL_GEOMETRY_SHADER:
				ret = "Geometry";
				break;
			case GL_FRAGMENT_SHADER:
				ret = "Fragment";
				break;
			case GL_PROGRAM:
				ret = "Program";
				break;
			default:
				ret = "unknown";
				break;
			}
			return ret;
		}

		GLuint Shader::compile_shader(const std::filesystem::path shader_path, GLenum shaderType)
		{
			// Read shader from disk
			std::ifstream shader_file(shader_path);
			if (!shader_file.is_open()) {
				return GLuint(0);
			}

			// Read the whole file into a string 

			std::string shader((std::istreambuf_iterator<char>(shader_file)),
				std::istreambuf_iterator<char>());
			//shader_file >> shader;

			const GLchar * ccode = shader.c_str();

			const GLuint id = glCreateShader(shaderType);
			glShaderSource(id, 1, &ccode, NULL);
			glCompileShader(id);
			shader_compile_errors(id, shaderType, shader_path);

			return id;
		}

		Shader::Shader(std::filesystem::path vertex_filename, std::filesystem::path fragment_filename, std::filesystem::path geometry_filename)
			: m_ID(0)
		{
			// Compile shaders
			assert(!vertex_filename.empty() && !fragment_filename.empty());
			auto vertexShader = compile_shader(vertex_filename, GL_VERTEX_SHADER);
			auto fragmentShader = compile_shader(fragment_filename, GL_FRAGMENT_SHADER);
			auto geometryShader = geometry_filename.empty() ? GLuint(0) : compile_shader(geometry_filename, GL_GEOMETRY_SHADER);

			// Attach shaders to a new program
			auto ID = glCreateProgram();
			glAttachShader(ID, vertexShader);
			glAttachShader(ID, fragmentShader);
			if (geometryShader) {
				glAttachShader(ID, geometryShader);
			}
			glLinkProgram(ID);
			
			std::string shaders_names = vertex_filename.string() + "; "
				+ fragment_filename.string() + "; " + geometry_filename.string();
			shader_compile_errors(ID, GL_PROGRAM, shaders_names);
			m_ID = ID;
			printf("NEW PROGRAM WITH ID: %i\n", m_ID);

			// Delete the shaders as they're linked into our ID now and no longer necessery
			glDeleteShader(vertexShader);
			glDeleteShader(fragmentShader);
			if (geometryShader) {
				glDeleteShader(geometryShader);
			}
		}

		GLuint Shader::getProgramID() const
		{
			return m_ID;
		}

		ShadersList::ShadersList()
		{
			//recompile();
		}

		ShadersList const& ShadersList::getInstance()
		{
			static ShadersList singleton;
			return singleton;
		}

		Shader const& ShadersList::operator()(std::string shader_name) const
		{
			if (!m_shaders.count(shader_name)) {
				throw std::runtime_error("No shader named " + shader_name);
			}

			return m_shaders.at(shader_name);
		}

		void ShadersList::changePath(std::filesystem::path shaders_path)
		{
			m_shaders_path = shaders_path;
			recompile();
		}

		void ShadersList::recompile()
		{
			
			for (auto program : m_programs) {
				auto program_name = program.first;
				auto program_shaders = program.second;

				using path = std::filesystem::path;

				path folder = "shaders";

				path vertex = m_shaders_path;
				vertex /= path("shaders") /= path(program_shaders[0]);

				path fragment = m_shaders_path;
				fragment /= path("shaders") /= path(program_shaders[1]);

				path geometry = program_shaders[2] == "" ? "" : m_shaders_path;

				geometry == ""? "" : geometry /= path("shaders") /= path(program_shaders[2]);

				m_shaders[program_name] = Shader(vertex, fragment, geometry);
			}
		}
	}
}

std::map<std::string, std::vector<std::string>> rvs::opengl::ShadersList::m_programs = {
				{"synthesis_Depth", {"synthesis.vert", "synthesis.frag", "synthesis_triangle_depth.geom"}},
				{"synthesis_Normal", {"synthesis.vert", "synthesis.frag", "synthesis_triangle_normal.geom"}},
				{"synthesis_TriangleShape", {"synthesis.vert", "synthesis.frag", "synthesis_triangle_shape.geom"}},
				{"synthesis_TriangleSide", {"synthesis.vert", "synthesis.frag", "synthesis_triangle_side.geom"}},

				{"synthesis_polynomial_Depth",  {"synthesis_polynomial.vert", "synthesis.frag", "synthesis_triangle_depth.geom"}},
				{"synthesis_polynomial_Normal", {"synthesis_polynomial.vert", "synthesis.frag", "synthesis_triangle_normal.geom"}},
				{"synthesis_polynomial_TriangleShape",  {"synthesis_polynomial.vert", "synthesis.frag", "synthesis_triangle_shape.geom"}},
				{"synthesis_polynomial_TriangleSide",   {"synthesis_polynomial.vert", "synthesis.frag", "synthesis_triangle_side.geom"}},

				{"blending1",  {"blending.vert", "blending1.frag", ""}},
				{"blending2",  {"blending.vert", "blending2.frag", ""}},
};

std::map<std::string, rvs::opengl::Shader> rvs::opengl::ShadersList::m_shaders = {};
std::filesystem::path rvs::opengl::ShadersList::m_shaders_path = {};
