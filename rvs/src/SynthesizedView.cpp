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

#include <rvslib/SynthesizedView.hpp>
#include <rvslib/transform.hpp>

//#include <algorithm>
#include <iostream>

#include <opencv2/highgui.hpp>

#if WITH_OPENGL
#include <rvslib/opengl/helpersGL.hpp>
#include <rvslib/opengl/RFBO.hpp>
#endif

namespace rvs
{
	namespace
	{
		// Affine transformation: x -> Rx + t
		cv::Mat3f affine_transform(cv::Mat3f x, cv::Matx33f R, cv::Vec3f t)
		{
			auto y = cv::Mat3f(x.size());

			for (int i = 0; i != y.rows; ++i) {
				for (int j = 0; j != y.cols; ++j) {
					y(i, j) = R * x(i, j) + t;
				}
			}

			return y;
		}
	}

	SynthesizedView::SynthesizedView() {}

	SynthesizedView::~SynthesizedView() {}

	void SynthesizedView::compute(const char* quality_type, View& input, int pass_number)
	{
		assert(m_space_transformer);

		auto R = m_space_transformer->get_rotation();
		auto t = m_space_transformer->get_translation();
		distance_from_origin = cv::max(0.01,cv::norm(t));
		

#if WITH_OPENGL
		if (g_with_opengl) {
			auto ogl_transformer = static_cast<const OpenGLTransformer*>(m_space_transformer);
			//Here the images is already on the gpu and not to be converted from opencv
			GLuint image_texture = input.image_texture;
			GLuint depth_texture = input.depth_texture;
			GLuint alpha_texture = input.alpha_texture;

			auto FBO = opengl::RFBO::getInstance();

			float w = float(input.get_size().width);
			float h = float(input.get_size().height);
			float n_w = float(m_output_size.width);
			float n_h = float(m_output_size.height);

			glm::vec3 translation = glm::vec3(t[0], t[1], t[2]);
			glm::mat3x3 rotation(0);
			opengl::fromCV2GLM<3, 3>(cv::Mat(R), &rotation);

			const opengl::VAO_VBO_EBO &vve = static_cast<InputView&>(input).get_VAO_VBO_EBO();

			auto shaders = opengl::ShadersList::getInstance();
			GLuint program;// = shaders(quality_type).getProgramID();
			// TODO remove all of this I think, the displacement is encoded as a variable in the configuration file AND as the shader.
			// TODO remove all Displacement Method
			// TODO refactor Displacement Method as just a new shader inside the quality type.
			
			if (input.get_displacementMethod() == DisplacementMethod::polynomial) {
				program = shaders(std::string("synthesis_polynomial_") + std::string(quality_type)).getProgramID();
			}
			else {
				program = shaders(std::string("synthesis_") + std::string(quality_type)).getProgramID();
			}
			
			assert(program != 0);

			glEnable(GL_DEPTH_TEST);
			glDepthFunc(GL_LESS);
			if (ogl_transformer->getInputParameters().getProjectionType() == ProjectionType::plenoptic) {
				glDepthFunc(GL_LEQUAL);
				//glDisable(GL_DEPTH_TEST);
				//glEnable(GL_BLEND);
				glBlendColor(1.0f, 1.0f, 1.0f, 1.0f);
				//glClearColor(0.f, 0.f, 0.f, 0.f);
				//glBlendFunc(GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA);
				glBlendFunc(GL_CONSTANT_ALPHA,GL_ONE);
				//glBlendEquation(GL_MAX);//TODO hack parce le blending additif ne marche pas..
			}

			glBindFramebuffer(GL_FRAMEBUFFER, FBO->ID);
			glClear(GL_DEPTH_BUFFER_BIT);

			glUseProgram(program);

			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, image_texture);
			glUniform1i(glGetUniformLocation(program, "image_texture"), 0);

			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_2D, depth_texture);
			glUniform1i(glGetUniformLocation(program, "depth_texture"), 1);
			
			if (input.get_displacementMethod() == DisplacementMethod::depth) {
				glActiveTexture(GL_TEXTURE2);
				glBindTexture(GL_TEXTURE_2D, alpha_texture);
				glUniform1i(glGetUniformLocation(program, "alpha_texture"), 2);
			}
			
			if (input.get_displacementMethod() == DisplacementMethod::polynomial){

                glActiveTexture(GL_TEXTURE2);
                glBindTexture(GL_TEXTURE_2D, input.mask_texture);
                glUniform1i(glGetUniformLocation(program, "mask_texture"), 2);

                glActiveTexture(GL_TEXTURE3);
                glBindTexture(GL_TEXTURE_2D, input.polynomial1_texture);
                glUniform1i(glGetUniformLocation(program, "polynomial1_texture"), 3);

                glActiveTexture(GL_TEXTURE4);
                glBindTexture(GL_TEXTURE_2D, input.polynomial2_texture);
                glUniform1i(glGetUniformLocation(program, "polynomial2_texture"), 4);

                glActiveTexture(GL_TEXTURE5);
                glBindTexture(GL_TEXTURE_2D, input.polynomial3_texture);
                glUniform1i(glGetUniformLocation(program, "polynomial3_texture"), 5);

                glActiveTexture(GL_TEXTURE6);
                glBindTexture(GL_TEXTURE_2D, input.polynomial4_texture);
                glUniform1i(glGetUniformLocation(program, "polynomial4_texture"), 6);

				glActiveTexture(GL_TEXTURE7);
				glBindTexture(GL_TEXTURE_2D, input.polynomial5_texture);
				glUniform1i(glGetUniformLocation(program, "polynomial5_texture"), 7);
			}


			// parameters
			glUniformMatrix3fv(glGetUniformLocation(program, "R"), 1, GL_FALSE, glm::value_ptr(rotation));
			glUniform3fv(glGetUniformLocation(program, "t"), 1, glm::value_ptr(translation));
			glUniform1f(glGetUniformLocation(program, "w"), w);
			glUniform1f(glGetUniformLocation(program, "h"), h);
			glUniform1f(glGetUniformLocation(program, "n_w"), n_w);
			glUniform1f(glGetUniformLocation(program, "n_h"), n_h);
			glUniform1f(glGetUniformLocation(program, "max_depth"), static_cast<InputView&>(input).get_max_depth());

			auto input_projection_type = ogl_transformer->getInputParameters().getProjectionType();
			auto output_projection_type = ogl_transformer->getVirtualParameters().getProjectionType();
			glUniform1i(glGetUniformLocation(program, "projection_in"), ProjectionType::get_number(input_projection_type));
			glUniform1i(glGetUniformLocation(program, "projection_out"), ProjectionType::get_number(output_projection_type));


			if (input_projection_type == ProjectionType::perspective) {
				auto f = ogl_transformer->getInputParameters().getFocal();
				auto p = ogl_transformer->getInputParameters().getPrinciplePoint();
				glUniform2fv(glGetUniformLocation(program, "f"), 1, f.val);
				glUniform2fv(glGetUniformLocation(program, "p"), 1, p.val);
			}
			else if (input_projection_type == ProjectionType::equirectangular) {
				auto hor_range = ogl_transformer->getInputParameters().getHorRange();
				auto ver_range = ogl_transformer->getInputParameters().getVerRange();
				auto constexpr radperdeg = 0.01745329252f;
				glUniform1f(glGetUniformLocation(program, "phi0"), radperdeg * hor_range[1]);
				glUniform1f(glGetUniformLocation(program, "theta0"), radperdeg * ver_range[1]);
				glUniform1f(glGetUniformLocation(program, "dphi_du"), -radperdeg * (hor_range[1] - hor_range[0]) / w);
				glUniform1f(glGetUniformLocation(program, "dtheta_dv"), -radperdeg * (ver_range[1] - ver_range[0]) / h);
			}
			else if (input_projection_type == ProjectionType::plenoptic) {
				float plenoptic_diameter   = ogl_transformer->getInputParameters().getPlenoptic_diameter();
				auto plenoptic_center = ogl_transformer->getInputParameters().getPlenoptic_center();
				float plenoptic_pixelsize = ogl_transformer->getInputParameters().getPlenoptic_pixelsize();
				float plenoptic_s = ogl_transformer->getInputParameters().getPlenoptic_s();
				float plenoptic_D = ogl_transformer->getInputParameters().getPlenoptic_D();
				float plenoptic_F = ogl_transformer->getInputParameters().getPlenoptic_F();
				int   plenoptic_config = ogl_transformer->getInputParameters().getPlenoptic_config();
				auto p = ogl_transformer->getInputParameters().getPrinciplePoint();

				glUniform1f(glGetUniformLocation(program, "plenoptic_diameter" ), plenoptic_diameter);
				glUniform2fv(glGetUniformLocation(program, "plenoptic_center"), 1, plenoptic_center.val);
				glUniform1f(glGetUniformLocation(program, "plenoptic_pixelsize"), plenoptic_pixelsize);
				glUniform1f(glGetUniformLocation(program, "plenoptic_s"), plenoptic_s);
				glUniform1f(glGetUniformLocation(program, "plenoptic_D"), plenoptic_D);
				glUniform1f(glGetUniformLocation(program, "plenoptic_F"), plenoptic_F);
				glUniform1i(glGetUniformLocation(program, "plenoptic_config"), plenoptic_config);
				glUniform2fv(glGetUniformLocation(program, "p"), 1, p.val);
			}
			else if (input_projection_type == ProjectionType::Xslit) {
				auto img_plane = ogl_transformer->getInputParameters().getFocal();
				auto angles = ogl_transformer->getInputParameters().getAngles();
				auto slit_dist = ogl_transformer->getInputParameters().getSlitDist();
				glUniform2fv(glGetUniformLocation(program, "f"), 1, img_plane.val);
				glUniform2fv(glGetUniformLocation(program, "slit_angles"), 1, angles.val);
				glUniform1f(glGetUniformLocation(program, "slit_dist"), slit_dist);
			}
			else {
				throw std::logic_error("Unknown projection type (with OpenGL)");
			}

			if (output_projection_type == ProjectionType::perspective) {
				auto n_f = ogl_transformer->getVirtualParameters().getFocal();
				auto n_p = ogl_transformer->getVirtualParameters().getPrinciplePoint();
				glUniform2fv(glGetUniformLocation(program, "n_f"), 1, n_f.val);
				glUniform2fv(glGetUniformLocation(program, "n_p"), 1, n_p.val);
			}
			else if (output_projection_type == ProjectionType::equirectangular) {
				auto hor_range = ogl_transformer->getVirtualParameters().getHorRange();
				auto ver_range = ogl_transformer->getVirtualParameters().getVerRange();
				auto constexpr degperrad = 57.295779513f;
				glUniform1f(glGetUniformLocation(program, "u0"), (hor_range[0] + hor_range[1]) / (hor_range[1] - hor_range[0]));
				glUniform1f(glGetUniformLocation(program, "v0"), -(ver_range[0] + ver_range[1]) / (ver_range[1] - ver_range[0]));
				glUniform1f(glGetUniformLocation(program, "du_dphi"), -2.f * degperrad / (hor_range[1] - hor_range[0]));
				glUniform1f(glGetUniformLocation(program, "dv_dtheta"), +2.f * degperrad / (ver_range[1] - ver_range[0]));
			}
			else if (output_projection_type == ProjectionType::Xslit) {
				glm::mat4x4 P1(0);
				glm::mat4x4 P2(0);
				opengl::fromCV2GLM<4, 4>(cv::Mat(ogl_transformer->getVirtualParameters().getSlit1()), &P1);
				opengl::fromCV2GLM<4, 4>(cv::Mat(ogl_transformer->getVirtualParameters().getSlit2()), &P2);
				//S1, S2, S3: coordinate system of the image plane
				//infinity
				cv::Matx44f S3(
					0, 0, 0, 0,
					0, 0, -1, 0,
					0, 1, 0, 0,
					0, 0, 0, 0);
				//X axis
				cv::Matx44f S1(
					0, 0, 0, 0,
					0, 0, 0, 0,
					0, 0, 0, -1,
					0, 0, 1, 0);
				//Y axis
				cv::Matx44f S2(
					0, 0, 0, 0,
					0, 0, 0, 1,
					0, 0, 0, 0,
					0, -1, 0, 0);
				glm::mat4x4 M1(0);
				glm::mat4x4 M2(0);
				glm::mat4x4 M3(0);
				opengl::fromCV2GLM<4, 4>(cv::Mat(ogl_transformer->getVirtualParameters().getSlit1()*S1*ogl_transformer->getVirtualParameters().getSlit2()), &M1);
				opengl::fromCV2GLM<4, 4>(cv::Mat(ogl_transformer->getVirtualParameters().getSlit1()*S2*ogl_transformer->getVirtualParameters().getSlit2()), &M2);
				opengl::fromCV2GLM<4, 4>(cv::Mat(ogl_transformer->getVirtualParameters().getSlit1()*S3*ogl_transformer->getVirtualParameters().getSlit2()), &M3);

				glUniformMatrix4fv(glGetUniformLocation(program, "P1"), 1, GL_FALSE, glm::value_ptr(P1));
				glUniformMatrix4fv(glGetUniformLocation(program, "P2"), 1, GL_FALSE, glm::value_ptr(P2));
				glUniformMatrix4fv(glGetUniformLocation(program, "M1"), 1, GL_FALSE, glm::value_ptr(M1));
				glUniformMatrix4fv(glGetUniformLocation(program, "M2"), 1, GL_FALSE, glm::value_ptr(M2));
				glUniformMatrix4fv(glGetUniformLocation(program, "M3"), 1, GL_FALSE, glm::value_ptr(M3));
			}
			else if (output_projection_type == ProjectionType::orthographic) {
				float ratio = ogl_transformer->getVirtualParameters().getOrthographicRatio();
				glUniform1f(glGetUniformLocation(program, "orthoRatio"), ratio);
			}
			else if (output_projection_type == ProjectionType::plenoptic) {
				float plenoptic_diameter = ogl_transformer->getVirtualParameters().getPlenoptic_diameter();
				auto plenoptic_center = ogl_transformer->getVirtualParameters().getPlenoptic_center();
				float plenoptic_pixelsize = ogl_transformer->getVirtualParameters().getPlenoptic_pixelsize();
				float plenoptic_s = ogl_transformer->getVirtualParameters().getPlenoptic_s();
				float plenoptic_D = ogl_transformer->getVirtualParameters().getPlenoptic_D();
				float plenoptic_F = ogl_transformer->getVirtualParameters().getPlenoptic_F();
				int   plenoptic_config = ogl_transformer->getVirtualParameters().getPlenoptic_config();
				int   plenoptic_line_of_ml_seeing_obg = ogl_transformer->getVirtualParameters().getNumberOfMLSeeingObjLine();
				auto n_p = ogl_transformer->getVirtualParameters().getPrinciplePoint();

				glUniform1f(glGetUniformLocation(program, "n_plenoptic_diameter"), plenoptic_diameter);
				glUniform2fv(glGetUniformLocation(program, "n_plenoptic_center"), 1, plenoptic_center.val);
				glUniform1f(glGetUniformLocation(program, "n_plenoptic_pixelsize"), plenoptic_pixelsize);
				glUniform1f(glGetUniformLocation(program, "n_plenoptic_s"), plenoptic_s);
				glUniform1f(glGetUniformLocation(program, "n_plenoptic_D"), plenoptic_D);
				glUniform1f(glGetUniformLocation(program, "n_plenoptic_F"), plenoptic_F);
				glUniform1i(glGetUniformLocation(program, "n_plenoptic_config"), plenoptic_config);
				glUniform1i(glGetUniformLocation(program, "n_plenoptic_line"), plenoptic_line_of_ml_seeing_obg);
				glUniform1i(glGetUniformLocation(program, "n_plenoptic_shift"), pass_number);
				glUniform2fv(glGetUniformLocation(program, "n_p"), 1, n_p.val);
			}
			else {
				throw std::logic_error("Unknown projection type (with OpenGL)");
			}

			// end parameters

			glBindVertexArray(vve.VAO);
			glDrawElements(GL_TRIANGLES, int(vve.number_of_elements), GL_UNSIGNED_INT, nullptr);
			glUseProgram(0);
			glBindVertexArray(0);

			glBindFramebuffer(GL_FRAMEBUFFER, 0);

			glDisable(GL_DEPTH_TEST);

			if (ogl_transformer->getInputParameters().getProjectionType() == ProjectionType::plenoptic) {
				glDisable(GL_BLEND);
			}
		}
#endif
		if (!g_with_opengl) {
			auto const& pu_transformer = static_cast<const GenericTransformer*>(m_space_transformer);

			// Generate image coordinates
			auto input_uv = pu_transformer->generateImagePos(input.get_size());

			// Unproject: input view image to input view world coordinates
			auto input_xyz = pu_transformer->unproject(input_uv, input.get_depth());

			// Rotate and translate from input (real) to output (virtual) view
			auto virtual_xyz = affine_transform(input_xyz, R, t);

			// Project: output view world to output view image coordinates
			cv::Mat1f virtual_depth; // Depth
			WrappingMethod wrapping_method;
			auto virtual_uv = pu_transformer->project(virtual_xyz, /*out*/ virtual_depth, /*out*/ wrapping_method);

			// Resize: rasterize with oversampling
			auto virtual_size = m_output_size;
			auto output_size = cv::Size(
				int(0.5f + virtual_size.width * detail::g_rescale),
				int(0.5f + virtual_size.height * detail::g_rescale));
			cv::Mat2f scaled_uv;
			cv::transform(virtual_uv, scaled_uv, cv::Matx22f(
				float(output_size.width) / virtual_size.width, 0.f,
				0.f, float(output_size.height) / virtual_size.height));

			// Rasterization results in a color, depth and quality map
			transform(input.get_color(), scaled_uv, virtual_depth, output_size, wrapping_method);
		}
	}

	SynthetisedViewTriangle::SynthetisedViewTriangle() {}

	void SynthetisedViewTriangle::transform(cv::Mat3f input_color, cv::Mat2f input_positions, cv::Mat1f input_depth,
		cv::Size output_size, WrappingMethod wrapping_method)
	{
		cv::Mat1f depth;
		cv::Mat1f validity;

		bool wrapHorizontal = wrapping_method == WrappingMethod::horizontal ? true : false;

		auto color = detail::transform_trianglesMethod(input_color, input_depth, input_positions, output_size, /*out*/ depth, /*out*/ validity, wrapHorizontal);

		assign(color, depth, validity / depth, validity);
	}
}
