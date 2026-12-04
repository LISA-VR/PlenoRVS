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

#include <rvslib/image_writing.hpp>

#include "Application.hpp"

namespace rvs
{
	Application::Application(std::string const& filepath, std::string const& sourcepath )
		: m_config(Config::loadFromFile(filepath)),
		m_view_manager(m_config.profiles.getTextures(), m_config.profiles.getDepths(), m_config.number_of_frames, m_config.start_frame, LoadOption::blocks_n_views)
	{
        
        if( !sourcepath.empty() )
        {
            for( auto& name : m_config.profiles.getTextureNames())
                name = sourcepath + "/"+ name;
                
            for( auto& name : m_config.profiles.getDepthNames())
                name = sourcepath + "/" + name;
        }
    }

	Config & Application::getConfig() 	{
		return m_config;
	}

	ViewManager & Application::getViewManager()
	{
		return m_view_manager;
	}

	std::shared_ptr<View> Application::loadInputView(int inputFrame, int inputView)
	{
		return std::make_shared<InputView>(
			getConfig().profiles.getTextures()[inputView],
			getConfig().profiles.getDepths()[inputView],
			inputFrame);
	}

	bool Application::wantColor()
	{
		return getConfig().profiles.saveColor();
	}

	bool Application::wantMaskedColor()
	{
		return getConfig().profiles.saveMaskedColor();
	}

	bool Application::wantMask()
	{
		return getConfig().profiles.saveMask();
	}

	bool Application::wantDepth()
	{
		return getConfig().profiles.saveDepth();
	}

	bool Application::wantMaskedDepth()
	{
		return getConfig().profiles.saveMaskedDepth();
	}

	void Application::saveColor(cv::Mat3f color, int virtualFrame, int virtualView, Parameters const& parameters)
	{
		write_color(getConfig().profiles.getOutputColor(getConfig().VirtualCameraNames[virtualView]), color, virtualFrame);
	}

	void Application::saveMaskedColor(cv::Mat3f color, int virtualFrame, int virtualView, Parameters const& parameters)
	{
		write_color(getConfig().profiles.getOutputMaskedColor(virtualView), color, virtualFrame);
	}

	void Application::saveMask(cv::Mat1b mask, int virtualFrame, int virtualView, Parameters const& parameters)
	{
		write_mask(getConfig().profiles.getOutputMask(virtualView), mask, virtualFrame);
	}

	void Application::saveDepth(cv::Mat1f depth, int virtualFrame, int virtualView, Parameters const& parameters)
	{
		write_depth(getConfig().profiles.getOutputDepth(virtualView), depth, virtualFrame);
	}

	void Application::saveMaskedDepth(cv::Mat1f depth, cv::Mat1b mask, int virtualFrame, int virtualView, Parameters const& parameters)
	{
		write_maskedDepth(getConfig().profiles.getOutputMaskedDepth(virtualView), depth, mask, virtualFrame);
	}
}
