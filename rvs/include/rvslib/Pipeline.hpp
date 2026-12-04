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

#ifndef _PIPELINE_HPP_
#define _PIPELINE_HPP_

#include <filesystem>

#include "View.hpp"
#include "Config.hpp"
#include "ViewManager.hpp"

namespace rvs
{
	class BlendedView;
	class SynthesizedView;
	class SpaceTransformer;

	/**
	@file Pipeline.hpp
	\brief The file containing the pipeline functions
	*/

	/**
	\brief The pipeline of view synthesis

	The pipeline executes the following steps:
		- Parsing the configuration file (see Parser)
		- Loading the input reference views (see InputView, and load_images());
		- View synthesis of the target view once for each input reference view (see SynthesizedView);
		- Blending all the SynthesizedView together by assigning a per-pixel quality to each synthesized view (see BlendedView);
		- Inpainting to fill the remaining holes (see inpaint());
		- Writing the output (see write_color()).
	*/
	class Pipeline
	{
	public:
		/**
		\brief Constructor
		*/
		Pipeline();

		/**
		\brief Execution of the view synthesis

		Execution consists in parsing, image loading, view computation (warping, blending, inpainting), view writing
		*/
		void execute();
		void init();

		void loadNextProfile();
		void set_load_image_optimisation(bool l) {
			getConfig().load_images_optimization = l;
		};
		void set_postprocess_write(bool l) {
			getConfig().postprocess_write = l;
		};

#if WITH_OPENGL
		void recompile_shaders(bool recompile_shaders) {
			if (recompile_shaders) {
				auto shaders = opengl::ShadersList::getInstance();
				shaders.recompile();
			}
		}

		/**
		\brief Sets the filesystem path to the executable, so that it can find the shaders folders.
		*/
		void setExecutableBasePath(std::filesystem::path executable_base_path)
		{
			getConfig().m_executable_base_path = executable_base_path;
			auto shaders = opengl::ShadersList::getInstance();
			shaders.changePath(executable_base_path);
		}
#endif

		void compute_view(int frame, std::size_t virtual_idx);
		void set_position(cv::Vec3f R, cv::Vec3f t) {
			getConfig().params_virtual[0].setRotation(R);
			getConfig().params_virtual[0].setPosition(t);
		};
		void set_projection(cv::Matx33f P) {
			getConfig().params_virtual[0].setFocal(cv::Vec2f(P(0, 0), P(1, 1)));
			getConfig().params_virtual[0].setPrinciplePoint(cv::Vec2f(P(0, 2), P(1, 2)));
		};
		void set_input_focal(cv::Vec2f f) {
			for (size_t i = 0; i < getConfig().params_real.size(); ++i)
				getConfig().params_real[i].setFocal(f);
		};
		void set_slits(cv::Vec6f slit1, cv::Vec6f slit2) {
			getConfig().params_virtual[0].setSlit(slit1, 1);
			getConfig().params_virtual[0].setSlit(slit2, 2);
		};
		cv::Vec3f get_R() {
			return getConfig().params_virtual[0].getRotation();
		};
		cv::Vec3f get_t() {
			return getConfig().params_virtual[0].getPosition();
		};
		cv::Matx33f get_projection() {
			cv::Vec2f focal = getConfig().params_virtual[0].getFocal();
			cv::Vec2f principal_point = getConfig().params_virtual[0].getPrinciplePoint();
			return cv::Matx33f(focal[0], 0, principal_point[0], 0, focal[1], principal_point[1], 0, 0, 1);
		};
		float get_unit() {
			return getConfig().unit_virtual;
		};
		cv::Size get_outputSize() {
			return getConfig().profiles.getOutputColor().getSize();
		}
		size_t get_number_of_frames() {
			return getConfig().number_of_frames;
		}

	protected:
		/**
		\brief Interface to provide access to the configuration
		*/
		virtual Config & getConfig() = 0;
		virtual ViewManager & getViewManager() = 0;

		/**
		\brief Interface for loading a source view. Implemented by Application
		*/
		virtual std::shared_ptr<View> loadInputView(int inputFrame, int inputView) = 0;

		/**
		\brief Does the derived class want to save color?
		*/
		virtual bool wantColor();

		/**
		\brief Does the derived class want to save masked color?
		*/
		virtual bool wantMaskedColor();

		/**
		\brief Does the derived class want to save the validity mask itself?
		*/
		virtual bool wantMask();

		/**
		\brief does the derived class want to save the depth map?
		*/
		virtual bool wantDepth();

		/**
		\brief does the derived class want to save the masked depth map?
		*/
		virtual bool wantMaskedDepth();

		/**
		\brief Interface for saving a regular (inpainted) synthesis result. Implemented by Application
		*/
		virtual void saveColor(cv::Mat3f color, int virtualFrame, int virtualView, Parameters const& parameters);

		/**
		\brief Interface for saving a masked synthesis result. Implemented by Application
		*/
		virtual void saveMaskedColor(cv::Mat3f color, int virtualFrame, int virtualView, Parameters const& parameters);

		/**
		\brief Interface for saving the validity mask. Implemented by Application
		*/
		virtual void saveMask(cv::Mat1b mask, int virtualFrame, int virtualView, Parameters const& parameters);

		/**
		\brief Interface for saving the synthesized depth map. Implemented by Application
		*/
		virtual void saveDepth(cv::Mat1f depth, int virtualFrame, int virtualView, Parameters const& parameters);

		/**
		\brief Interface for saving the synthesized depth map. Implemented by Application
		*/
		virtual void saveMaskedDepth(cv::Mat1f depth, cv::Mat1b mask, int virtualFrame, int virtualView, Parameters const& parameters);

		/**
		\brief Interface for making intermediate result available for pruning or analysis

		Pipeline calls this function after synthesizing a single input view
		*/
		virtual void onIntermediateSynthesisResult(int inputFrame, int inputView, int virtualFrame, int virtualView, SynthesizedView const& synthesizedView);

		/**
		\brief Interface for making intermediate result available for pruning or analysis

		Pipeline calls this function after synthesizing a single input view
		*/
		virtual void onIntermediateBlendingResult(int inputFrame, int inputView, int virtualFrame, int virtualView, BlendedView const& blendedView);

		/**
		\brief Interface for making intermediate result available for pruning or analysis

		Pipeline calls this function after synthesizing a single input view
		With OpenGL the result is available through opengl::RFBO::getInstance()
		Otherwise the result is available through the blendedView parameter
		*/
		virtual void onFinalBlendingResult(int inputFrame, int virtualFrame, int virtualView, BlendedView const& blendedView);

		/**
		\brief Create a view blender to blend the warped input views to one virtual view
		*/
		virtual std::unique_ptr<BlendedView> createBlender(int virtualView);

		/**
		\brief Create a space transformer to reproject the input view to the virtual view
		*/
		virtual std::unique_ptr<SpaceTransformer> createSpaceTransformer(int virtualView);

		/**
		\brief Create a view synthesizer to warp one input view to one virtual view
		*/
		virtual std::unique_ptr<SynthesizedView> createSynthesizer(int inputView, int virtualView);

		/**
		\brief Select input views based on current virtual camera viewport
		*/
		virtual std::vector<bool> selectViews(Parameters const& virtualView, ProfileManager const& profiles);

		/**
		\brief Estimate viewport similarity

		The function (also when derived) shall have the following properties:
			f(a, b) in [0, 1]
			f(a, b) == f(b, a)
			f(a, a) == 1
			f(a, b) == 0 states that viewport a and b have no overlap.
		*/
		virtual double viewport_similarity(Parameters const& inputView, Parameters const& virtualView, ProfileManager const& profiles);

	private:
		std::unique_ptr<BlendedView> compute_view_warpblend(int frame, std::size_t virtual_idx);
		cv::Mat3f compute_view_postprocess(std::unique_ptr<BlendedView>& blender, int virtualView);
		void write_view(int virtualFrame, int virtualView, cv::Mat3f & color, std::unique_ptr<BlendedView>& blender);

#if WITH_OPENGL
		/**
		Executable path, to execute shaders always relative to the executable path and not to the current working directory.
		*/
		std::filesystem::path m_executable_path;
#endif

		/**
		\brief Computes all the virtual views

		Executes the view view computation (warping, blending, inpainting) and writing.
		@param frame Frame number of the frame being computed (for YUV image)
		*/
		void compute_views(int frame);

		/**
		\brief Computes one frame of a virtual view

		Executes the view view computation (warping, blending, inpainting) and writing.
		@param inputFrame Input frame number of the frame to compute
		@param virtualFrame Virtual (output) frame number of the frame to compute
		@param virtualView Index of the virtual view to compute
		*/
		void computeView(int inputFrame, int virtualFrame, int virtualView);
	};
}

#endif
