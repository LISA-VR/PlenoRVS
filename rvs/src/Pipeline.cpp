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

#include <rvslib/Pipeline.hpp>
#include <rvslib/BlendedView.hpp>
#include <rvslib/SynthesizedView.hpp>
#include <rvslib/inpainting.hpp>

#include <algorithm>
#include <iostream>
#include <vector>
#include <memory>
#include <random>

#include <opencv2/imgproc.hpp>

#if WITH_OPENGL
#include <rvslib/opengl/helpersGL.hpp>
#include <rvslib/opengl/RFBO.hpp>
#endif

namespace rvs
{
	Pipeline::Pipeline()
	{
#ifndef NDEBUG
		cv::setBreakOnError(true);
#endif
	}

	void Pipeline::execute()
	{
		for (auto profile = 0; profile < getConfig().profiles.size(); ++profile) {
			if (profile > 0)
			{
				loadNextProfile();
			}
			for (auto virtualFrame = 0; virtualFrame < getConfig().number_of_frames; ++virtualFrame) {
				auto inputFrame = getConfig().start_frame + virtualFrame;
				if (getConfig().number_of_frames > 1) {
					std::cout << std::string(5, '=') << " FRAME " << inputFrame << ' ' << std::string(80, '=') << std::endl;
				}
				compute_views(inputFrame);
			}
		}
	}
	void Pipeline::loadNextProfile() {
		getConfig().profiles.incrementCurrentProfile();
		std::cout << "Now computing profile: " << getConfig().profiles.getOutputName("camXX", "") << std::endl;
		getViewManager().resetProfiles(getConfig().profiles.getTextures(), getConfig().profiles.getDepths());
	}

	bool Pipeline::wantColor()
	{
		return false;
	}

	bool Pipeline::wantMaskedColor()
	{
		return false;
	}

	bool Pipeline::wantMask()
	{
		return false;
	}

	bool Pipeline::wantDepth()
	{
		return false;
	}

	bool Pipeline::wantMaskedDepth()
	{
		return false;
	}

	void Pipeline::saveColor(cv::Mat3f, int, int, Parameters const&)
	{
		throw std::logic_error(std::string(__func__) + "not implemented");
	}

	void Pipeline::saveMaskedColor(cv::Mat3f, int, int, Parameters const&)
	{
		throw std::logic_error(std::string(__func__) + "not implemented");
	}

	void Pipeline::saveMask(cv::Mat1b, int, int, Parameters const&)
	{
		throw std::logic_error(std::string(__func__) + " not implemented");
	}

	void Pipeline::saveDepth(cv::Mat1f, int, int, Parameters const&)
	{
		throw std::logic_error(std::string(__func__) + " not implemented");
	}

	void Pipeline::saveMaskedDepth(cv::Mat1f, cv::Mat1b, int, int, Parameters const&)
	{
		throw std::logic_error(std::string(__func__) + " not implemented");
	}

	void Pipeline::onIntermediateSynthesisResult(int, int, int, int, SynthesizedView const&) {}

	void Pipeline::onIntermediateBlendingResult(int, int, int, int, BlendedView const&) {}

	void Pipeline::onFinalBlendingResult(int, int, int, BlendedView const&) {}

	void Pipeline::init() {
#if WITH_OPENGL
		if (g_with_opengl) {
			auto FBO = opengl::RFBO::getInstance();
			auto profile_virtual = getConfig().profiles.getOutputColor();
			FBO->init(cv::Size(
				int(detail::g_rescale* profile_virtual.getSize().width),
				int(detail::g_rescale* profile_virtual.getSize().height)));
		}
#endif
	}

	std::unique_ptr<BlendedView> Pipeline::compute_view_warpblend(int inputFrame, std::size_t virtualView) {
		auto params_virtual = getConfig().params_virtual[virtualView];
		if (!getConfig().pose_trace.empty()) {
			auto pose = getConfig().pose_trace[inputFrame];
			params_virtual.setPosition(params_virtual.getPosition() + pose.position);
			params_virtual.setRotation(pose.rotation);
		}

#if WITH_OPENGL
		auto profile_virtual = getConfig().profiles.getOutputColor();
		auto intermediateSize = cv::Size(
			int(detail::g_rescale*profile_virtual.getSize().width),
			int(detail::g_rescale*profile_virtual.getSize().height));
		if (g_with_opengl) {
			auto FBO = opengl::RFBO::getInstance();
			FBO->clear_buffers();
		}
#endif

		// Setup a view blender
		auto blender = createBlender(0);

		// Partial setup of a space transformer
		auto spaceTransformer = createSpaceTransformer(0);
		spaceTransformer->set_targetPosition(&params_virtual);

		auto selection = selectViews(params_virtual, getConfig().profiles);

		// For each input view
		for (auto inputView = 0u; inputView != getConfig().InputCameraNames.size(); ++inputView) {
			if (!selection[inputView]) {
				continue;
			}
			auto const& params_real = getConfig().params_real[inputView];

			// Memory optimization: Load the input image
			/*if (m_config.load_images_optimization || !input_images[inputView]->is_loaded())
			{
				//TODO check if image are loaded
				PROF_START("loading");
				load_image_texture(inputView);
				PROF_END("loading");
			}*/ // TODO DANY

			// Complete setup of space transformer
			spaceTransformer->set_inputPosition(&params_real);

			// Setup a view synthesizer
			auto synthesizer = createSynthesizer(inputView, virtualView);
			synthesizer->setSpaceTransformer(spaceTransformer.get());
			synthesizer->setOutputSize(getConfig().profiles.getOutputColor().getSize());

		
			std::shared_ptr<InputView> iv = getViewManager().get_view(inputView, inputFrame);
			
			for (int pl = 0; pl < params_virtual.getNumberOfPasses(); pl++) {
#if WITH_OPENGL
				if (g_with_opengl) {
					opengl::rd_start_capture_frame();
				}
#endif
				// Synthesize view
				if (iv == nullptr)
					continue;
					synthesizer->compute(getConfig().quality_type.c_str(), /**input_images[inputView]*/ *iv, pl);

#if WITH_OPENGL
				if (g_with_opengl) {
					opengl::rd_end_capture_frame();
				}
#endif
				// Blend with previous results
				//synthesizer->g_filename = m_config.outfilenames[virtual_idx] + "_depth.exr";
				blender->blend(*synthesizer);
			}
			// End OpenGL instrumentation (if any)
#if WITH_OPENGL
			if (g_with_opengl) {
			//	opengl::rd_end_capture_frame();
			}
#endif
	}
		return blender;
	}

	cv::Mat3f Pipeline::compute_view_postprocess(std::unique_ptr<BlendedView>& blender, int virtualView)
	{
#if WITH_OPENGL
		auto profile_virtual = getConfig().profiles.getOutputColor();
		auto intermediateSize = cv::Size(
			int(detail::g_rescale*profile_virtual.getSize().width),
			int(detail::g_rescale*profile_virtual.getSize().height));
		if (g_with_opengl) {
			blender->assignFromGL2CV(intermediateSize);
		}
#endif

		// Perform inpainting
		cv::Mat3f color;
		if (getConfig().inpainting)
			/*cv::Mat3f*/ color = detail::inpaint(blender->get_color(), blender->get_inpaint_mask(), true);
		else
			color = blender->get_color();

		// Downscale (when g_Precision != 1)
		resize(color, color, profile_virtual.getSize());

		return color;
	}

	void Pipeline::write_view(int virtualFrame, int virtualView, cv::Mat3f& color, std::unique_ptr<BlendedView>& blender)
	{
		auto params_virtual = getConfig().params_virtual[virtualView];
		auto profile_virtual = getConfig().profiles.getOutputColor();
		if (getConfig().profiles.saveColor()) {
			saveColor(color, virtualFrame, virtualView, params_virtual);
		}

		// Compute mask (activated by OutputMasks or MaskedOutputFiles)
		cv::Mat1b mask;
		if (getConfig().profiles.saveMask() || getConfig().profiles.saveMaskedColor()) {
			mask = blender->get_validity_mask(getConfig().validity_threshold);
			resize(mask, mask, getConfig().profiles.getOutputColor().getSize(), cv::INTER_NEAREST);
		}

		// Write mask (activated by OutputMasks)
		if (getConfig().profiles.saveMask()) {
			saveMask(mask, virtualFrame, virtualView, params_virtual);
		}

		// Write masked output (activated by MaskedOutputFiles)
		if (getConfig().profiles.saveMaskedColor()) {
			color.setTo(cv::Vec3f::all(0.5f), mask);
			saveColor(color, virtualFrame, virtualView, params_virtual);
		}

		// Write depth maps (activated by DepthOutputFiles)
		if (getConfig().profiles.saveDepth()) {
			auto depth = blender->get_depth();
			resize(depth, depth, getConfig().profiles.getOutputDepth().getSize());
			saveDepth(depth, virtualFrame, virtualView, params_virtual);
		}
	}

	void Pipeline::compute_view(int inputFrame, std::size_t virtualView) {

		std::unique_ptr<BlendedView> blender = compute_view_warpblend(inputFrame, virtualView);
		if (getConfig().postprocess_write) {
			cv::Mat3f color = compute_view_postprocess(blender, virtualView);
			write_view(inputFrame - getConfig().start_frame/*TODO replace with actual virtual frame*/, virtualView, color, blender);
			//cv::Mat depth = blender->get_validity();
		}
	}
	void Pipeline::compute_views(int inputFrame) {
	#if WITH_OPENGL
		auto profile_virtual = getConfig().profiles.getOutputColor();
		auto intermediateSize = cv::Size(
			int(detail::g_rescale*profile_virtual.getSize().width),
			int(detail::g_rescale*profile_virtual.getSize().height));
		if (g_with_opengl) {
			auto FBO = opengl::RFBO::getInstance();
			FBO->init(intermediateSize);
		}
	#endif
//TODO use Bart's view selection ?
		for (auto virtualView = 0u; virtualView != getConfig().VirtualCameraNames.size(); ++virtualView) {
			std::cout << "=> " << getConfig().VirtualCameraNames[virtualView] << std::endl;
			auto params_virtual = getConfig().params_virtual[virtualView];
			if (g_with_opengl) {
				auto FBO = opengl::RFBO::getInstance();
				FBO->resize(cv::Size(int(detail::g_rescale * profile_virtual.getSize().width),
					int(detail::g_rescale * profile_virtual.getSize().height)));
			}
			compute_view(inputFrame, virtualView);
		}
	}

	/*void Pipeline::computeView(int inputFrame, int virtualFrame, int virtualView)
	{
		// Virtual view parameters for this frame and view
		auto params_virtual = getConfig().params_virtual[virtualView];
		if (!getConfig().pose_trace.empty()) {
			auto pose = getConfig().pose_trace[inputFrame];
			params_virtual.setPosition(params_virtual.getPosition() + pose.position);
			params_virtual.setRotation(pose.rotation);
			std::cout << "Pose: " << params_virtual.getPosition() << ' ' << params_virtual.getRotation() << std::endl;
		}

		// Initialize OpenGL frame buffer objects
#if WITH_OPENGL
		auto intermediateSize = cv::Size(
			int(detail::g_rescale*params_virtual.getSize().width),
			int(detail::g_rescale*params_virtual.getSize().height));
		if (g_with_opengl) {
			auto FBO = opengl::RFBO::getInstance();
			FBO->init(intermediateSize);
		}
#endif

		// View selection
		auto selection = selectViews(params_virtual);

		// Setup a view blender
		auto blender = createBlender(virtualView);

		// Partial setup of a space transformer
		auto spaceTransformer = createSpaceTransformer(virtualView);
		spaceTransformer->set_targetPosition(&params_virtual);

		// For each input view
		for (auto inputView = 0u; inputView != getConfig().InputCameraNames.size(); ++inputView) {
			if (!selection[inputView]) {
				continue;
			}
			std::cout << getConfig().InputCameraNames[inputView] << " => " << getConfig().VirtualCameraNames[virtualView] << std::endl;
			auto const& params_real = getConfig().params_real[inputView];

			// Complete setup of space transformer
			spaceTransformer->set_inputPosition(&params_real);

			// Setup a view synthesizer
			auto synthesizer = createSynthesizer(inputView, virtualView);
			synthesizer->setSpaceTransformer(spaceTransformer.get());

			// Load the input image
			auto inputImage = loadInputView(inputFrame, inputView, params_real);

			// Start OpenGL instrumentation (if any)
#if WITH_OPENGL
			if (g_with_opengl) {
				opengl::rd_start_capture_frame();
			}
#endif
			// Synthesize view
			synthesizer->compute(getConfig().quality_type.c_str(), *inputImage);
			onIntermediateSynthesisResult(inputFrame, inputView, virtualFrame, virtualView, *synthesizer);

			// Blend with previous results
			blender->blend(*synthesizer);
			onIntermediateBlendingResult(inputFrame, inputView, virtualFrame, virtualView, *blender);

			// End OpenGL instrumentation (if any)
#if WITH_OPENGL
			if (g_with_opengl) {
				opengl::rd_end_capture_frame();
			}
#endif
		}

		onFinalBlendingResult(inputFrame, virtualFrame, virtualView, *blender);

		// Download maps from GPU
#if WITH_OPENGL
		if (g_with_opengl) {
			blender->assignFromGL2CV(intermediateSize);
		}
#endif

		// Perform inpainting
		cv::Mat3f color = detail::inpaint(blender->get_color(), blender->get_inpaint_mask(), true);

		// Downscale (when g_Precision != 1)
		resize(color, color, params_virtual.getSize());

		// Write regular output (activated by OutputFiles)
		if (wantColor()) {
			saveColor(color, virtualFrame, virtualView, params_virtual);
		}

		// Compute mask (activated by OutputMasks or MaskedOutputFiles or MaskedDepthOutputFiles)
		cv::Mat1b mask;
		if (wantMask() || wantMaskedColor() || wantMaskedDepth()) {
			mask = blender->get_validity_mask(getConfig().validity_threshold);
			resize(mask, mask, params_virtual.getSize(), cv::INTER_NEAREST);
		}

		// Write mask (activated by OutputMasks)
		if (wantMask()) {
			saveMask(mask, virtualFrame, virtualView, params_virtual);
		}

		// Write masked output (activated by MaskedOutputFiles)
		if (wantMaskedColor()) {
			color.setTo(cv::Vec3f::all(0.5f), mask);
			saveMaskedColor(color, virtualFrame, virtualView, params_virtual);
		}

		// Write depth maps (activated by DepthOutputFiles)
		if (wantDepth()) {
			auto depth = blender->get_depth();
			resize(depth, depth, params_virtual.getSize());
			saveDepth(depth, virtualFrame, virtualView, params_virtual);
		}

		// Write masked depth maps (activated by MaskedDepthOutputFiles)
		if (wantMaskedDepth()) {
			auto depth = blender->get_depth();
			resize(depth, depth, params_virtual.getSize());
			saveMaskedDepth(depth, mask, virtualFrame, virtualView, params_virtual);
		}

#if WITH_OPENGL
		if (g_with_opengl) {
			auto FBO = opengl::RFBO::getInstance();
			FBO->free();
		}
#endif
	}
	*/

	std::unique_ptr<BlendedView> Pipeline::createBlender(int)
	{
		if (getConfig().blending_method == BlendingMethod::simple) {
			return std::unique_ptr<BlendedView>(new BlendedViewSimple(getConfig().blending_factor));
		}

		if (getConfig().blending_method == BlendingMethod::multispectral) {
			return std::unique_ptr<BlendedView>(new BlendedViewMultiSpec(getConfig().blending_low_freq_factor, getConfig().blending_high_freq_factor));
		}

		std::ostringstream what;
		what << "Unknown view blending method \"" << getConfig().blending_method << "\"";
		throw std::runtime_error(what.str());
	}

	std::unique_ptr<SynthesizedView> Pipeline::createSynthesizer(int, int)
	{
		if (getConfig().vs_method == ViewSynthesisMethod::triangles) {
			return std::unique_ptr<SynthesizedView>(new SynthetisedViewTriangle);
		}

		std::ostringstream what;
		what << "Unknown view synthesis method \"" << getConfig().vs_method << "\"";
		throw std::runtime_error(what.str());
	}

	std::unique_ptr<SpaceTransformer> Pipeline::createSpaceTransformer(int)
	{
#if WITH_OPENGL
		if (g_with_opengl) {
			return std::unique_ptr<SpaceTransformer>(new OpenGLTransformer);
		}
#endif
		return std::unique_ptr<SpaceTransformer>(new GenericTransformer);
	}

	std::vector<bool> Pipeline::selectViews(Parameters const& virtualView, ProfileManager const& profiles)
	{
		auto& params = getConfig().params_real;
		auto num_input_views = params.size();
		
		// View selection disabled: select all (RVS 2.x and 3.0 behavior)
		auto select_views = getConfig().select_views;
		if (select_views == 0) {
			return std::vector<bool>(num_input_views, true);
		}
		
		// Not too many views: select all
		if (select_views >= num_input_views) {
			std::cout << "Selecting all views because there are not too many." << std::endl;
			return std::vector<bool>(num_input_views, true);
		}

		// Find nearest views
		std::vector<std::pair<double, std::size_t>> index;
		for (auto input_view = 0u; input_view != num_input_views; ++input_view) {
			auto distance = 1. - viewport_similarity(params[input_view], virtualView, profiles);
			index.emplace_back(distance, input_view);
		}
		std::sort(std::begin(index), std::end(index));

		// Extend the selection to include equidistant views
		auto threshold = index[select_views - 1].first;// *1.005;
		//std::cout << "Selecting all views closer than " << (1. - threshold) << "% viewport similarity." << std::endl;
		std::vector<bool> selection(num_input_views, false);
		for (auto i = 0u; i < num_input_views; ++i) {
			if (index[i].first < threshold) {
				selection[index[i].second] = true;
			}
		}
		return selection;
	}

	namespace view_selection {
		void updateMinMax(Parameters const& p, cv::Vec3f& ptMin, cv::Vec3f& ptMax, ProfileManager profiles) {
			if (p.getProjectionType() == ProjectionType::equirectangular) {
				for (int i = 0; i < 3; i++) {
					ptMin[i] = std::min(p.getPosition()[i] - profiles.getDepthRange(p.getName())[1], ptMin[i]);
					ptMax[i] = std::max(p.getPosition()[i] + profiles.getDepthRange(p.getName())[1], ptMax[i]);
				}
			}
			if (p.getProjectionType() == ProjectionType::perspective) {
				auto R = p.getRotationMatrix();
				auto t = p.getPosition();
				for (int x = 0; x < 2; x++) {
					for (int y = 0; y < 2; y++) {
						for (int z = 0; z < 2; z++) {
							cv::Vec2f uv(x*profiles.getSize(p.getName()).width, y *profiles.getSize(p.getName()).height);
							auto d = profiles.getDepthRange(p.getName())[z];
							auto f = p.getFocal();
							auto pp = p.getPrinciplePoint();
							cv::Vec3f world_pos(d, -(d / f[0]) * (uv[0] - pp[0]), -(d / f[1]) * (uv[1] - pp[1]));
							cv::Vec3f ptF = R * world_pos + t;

							for (int i = 0; i < 3; i++) {
								ptMin[i] = std::min(ptF[i], ptMin[i]);
								ptMax[i] = std::max(ptF[i], ptMax[i]);
							}
						}
					}
				}
			}
		}
		bool belongs(cv::Vec3f pt, Parameters p, ProfileManager profiles) {
			if (p.getProjectionType() == ProjectionType::equirectangular) {
				if (p.getHorRange() == cv::Vec2f(-180, 180) && p.getVerRange() == cv::Vec2f(-90, 90)) {
					for (int i = 0; i < 3; i++) {
						auto d = cv::norm(p.getPosition() - pt); //distance between point and optical center
						return (d > profiles.getDepthRange(p.getName())[0] && d < profiles.getDepthRange(p.getName())[1]);
					}
				}
				else
				{
					auto R = p.getRotationMatrix();
					auto t = p.getPosition();
					auto ptLocal = R.t()*(pt - t);
					auto d = cv::norm(ptLocal);
					if (d<profiles.getDepthRange(p.getName())[0] || d>profiles.getDepthRange(p.getName())[1])
						return false;
					auto hor_range = p.getHorRange();
					auto ver_range = p.getVerRange();
					auto const degperrad = 57.295779513f;
					auto u0 = profiles.getSize(p.getName()).width * hor_range[1] / (hor_range[1] - hor_range[0]);
					auto v0 = profiles.getSize(p.getName()).height * ver_range[1] / (ver_range[1] - ver_range[0]);
					auto du_dphi = -degperrad * profiles.getSize(p.getName()).width / (hor_range[1] - hor_range[0]);
					auto dv_dtheta = -degperrad * profiles.getSize(p.getName()).height / (ver_range[1] - ver_range[0]);

					// Spherical coordinates
					auto phi = std::atan2(ptLocal[1], ptLocal[0]);
					auto theta = std::asin(ptLocal[2] / d);

					// Image coordinates
					auto image_pos = cv::Vec2f(
						u0 + du_dphi * phi,
						v0 + dv_dtheta * theta);

					return (image_pos[0] > 0 && image_pos[1] > 0 && image_pos[0] < profiles.getSize(p.getName()).width && image_pos[1] < profiles.getSize(p.getName()).height);
				}
			}
			else
				if (p.getProjectionType() == ProjectionType::perspective) {
					auto R = p.getRotationMatrix();
					auto t = p.getPosition();
					auto ptLocal = R.t()*(pt - t);
					auto d = ptLocal[0];
					if (d<profiles.getDepthRange(p.getName())[0] || d>profiles.getDepthRange(p.getName())[1])
						return false;
					cv::Vec2f uvmin(profiles.getSize(p.getName()).width, profiles.getSize(p.getName()).height);
					cv::Vec2f uvmax(0.f, 0.f);
					auto f = p.getFocal();
					auto pp = p.getPrinciplePoint();
					cv::Vec3f ptFmax(d, -(d / f[0]) * (uvmax[0] - pp[0]), -(d / f[1]) * (uvmax[1] - pp[1]));
					cv::Vec3f ptFmin(d, -(d / f[0]) * (uvmin[0] - pp[0]), -(d / f[1]) * (uvmin[1] - pp[1]));
					return (ptLocal[1] > ptFmin[1] && ptLocal[2] > ptFmin[2] && ptLocal[1] < ptFmax[1] && ptLocal[2] < ptFmax[2]);
				}
			return false;
		}

		float volume(Parameters const& p, ProfileManager const& profiles) {//compute volume (monte carlo) TODO compute the volume only once per view
			float volume;
			cv::Vec3f ptMin = p.getPosition();
			cv::Vec3f ptMax = p.getPosition();
			updateMinMax(p, ptMin, ptMax, profiles);
			std::default_random_engine generator;
			std::uniform_real_distribution<float> distributionX(ptMin[0], ptMax[0]);
			std::uniform_real_distribution<float> distributionY(ptMin[1], ptMax[1]);
			std::uniform_real_distribution<float> distributionZ(ptMin[2], ptMax[2]);
			int count = 0;
			int total = 1000;
			for (int i = 0; i < total; i++)
			{
				cv::Vec3f pt(distributionX(generator), distributionY(generator), distributionZ(generator));
				if (belongs(pt, p, profiles))
					count++;
			}
			float frac = (float)count / (float)total;
			volume = frac * (ptMax[0] - ptMin[0])*(ptMax[1] - ptMin[1])*(ptMax[2] - ptMin[2]);
			return volume;
		}

		float computeIntersection(Parameters p1, Parameters p2, ProfileManager profiles) {
			float common_angle = (p1.getRotationMatrix()*cv::Vec3f(1.f, 0.f, 0.f)).dot(p2.getRotationMatrix()*cv::Vec3f(1.f, 0.f, 0.f));
			if ((p1.getProjectionType() == ProjectionType::equirectangular && p1.getHorRange() == cv::Vec2f(-180, 180) && p1.getVerRange() == cv::Vec2f(-90, 90))
				|| (p2.getProjectionType() == ProjectionType::equirectangular && p2.getHorRange() == cv::Vec2f(-180, 180) && p2.getVerRange() == cv::Vec2f(-90, 90)))
				common_angle = 1.f;
			float volume = 1.f;
			auto d = cv::norm(p1.getPosition() - p2.getPosition()); //distance between two optical centers
			if (p1.getProjectionType() == ProjectionType::equirectangular
				&& p2.getProjectionType() == ProjectionType::equirectangular
				&& (p1.getHorRange() == cv::Vec2f(-180, 180) && p1.getVerRange() == cv::Vec2f(-90, 90))
				&& (p2.getHorRange() == cv::Vec2f(-180, 180) && p2.getVerRange() == cv::Vec2f(-90, 90))) {
				float R1 = profiles.getDepthRange(p2.getName())[1];
				float R2 = profiles.getDepthRange(p2.getName())[1];
				float r1 = profiles.getDepthRange(p1.getName())[0];
				float r2 = profiles.getDepthRange(p1.getName())[0];
				float Vff = (3.1415926*(R1 + R2 - d)*(R1 + R2 - d)*(d*d + 2.f*d*R2 - 3.f*R2*R2 + 2.f*d*R1 - 3.f*R1*R1 + 6.f*R1*R2)) / (12.f*d);
				float Vnf = (3.1415926*(r1 + R2 - d)*(r1 + R2 - d)*(d*d + 2.f*d*R2 - 3.f*R2*R2 + 2.f*d*r1 - 3.f*r1*r1 + 6.f*r1*R2)) / (12.f*d);
				float Vfn = (3.1415926*(R1 + r2 - d)*(R1 + r2 - d)*(d*d + 2.f*d*r2 - 3.f*r2*r2 + 2.f*d*R1 - 3.f*R1*R1 + 6.f*R1*r2)) / (12.f*d);
				float Vnn = (3.1415926*(r1 + r2 - d)*(r1 + r2 - d)*(d*d + 2.f*d*r2 - 3.f*r2*r2 + 2.f*d*r1 - 3.f*r1*r1 + 6.f*r1*r2)) / (12.f*d);
				volume = Vff + Vnn - Vnf - Vfn;
			}
			else //monte carlo
			{
				cv::Vec3f ptMin = p1.getPosition();
				cv::Vec3f ptMax = p1.getPosition();
				updateMinMax(p1, ptMin, ptMax, profiles);
				updateMinMax(p2, ptMin, ptMax, profiles);
				std::default_random_engine generator;
				std::uniform_real_distribution<float> distributionX(ptMin[0], ptMax[0]);
				std::uniform_real_distribution<float> distributionY(ptMin[1], ptMax[1]);
				std::uniform_real_distribution<float> distributionZ(ptMin[2], ptMax[2]);
				int count = 0;
				int total = 1000;
				for (int i = 0; i < total; i++)
				{
					cv::Vec3f pt(distributionX(generator), distributionY(generator), distributionZ(generator));
					if (belongs(pt, p1, profiles) && belongs(pt, p2, profiles))
						count++;
				}
				float frac = (float)count / (float)total;
				volume = frac * (ptMax[0] - ptMin[0])*(ptMax[1] - ptMin[1])*(ptMax[2] - ptMin[2]);
			}

			return common_angle * volume;
		}
	}
	/**
	\brief Estimate viewport similarity

	The function (also when derived) shall have the following properties:
		f(a, b) in [0, 1]
		f(a, b) == f(b, a)
		f(a, a) == 1
		f(a, b) == 0 states that viewport a and b have no overlap.		
	*/
	double Pipeline::viewport_similarity(Parameters const& inputView, Parameters const& virtualView, ProfileManager const& profiles)
	{
		//Vol(intersection(input,virtual)) <= Vol(virtual)
		return std::max(0.f, view_selection::computeIntersection(inputView, virtualView,profiles) / view_selection::volume(virtualView,profiles));
	}
}
