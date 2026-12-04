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

#include <rvslib/Profile.hpp>
#include <rvslib/PoseTraces.hpp>

#include <cassert>
#include <iostream>
#include <stdexcept>

namespace rvs
{
	
	Profile::Profile(json::Node root)
		: m_root(root)
	{}

	Profile Profile::readFrom(json::Node root,bool isDepth)
	{
		Profile profile(root);

		profile.setIsDepth(isDepth);
		profile.setDepthRangeFrom(root);
		profile.setHasInvalidDepth(root);
		profile.setBitDepthFrom(root);
		profile.setColorFormatFrom(root);
		profile.setFilepathFrom(root);
		profile.setDisplacementMethodFrom(root);
		profile.setResolutionFrom(root);
		profile.setCropRegionFrom(root);
	
		Profile::validateUnused(root);
		
		return profile;
	}

	json::Node const& Profile::getRoot() const
	{
		return m_root;
	}	

	cv::Vec2f Profile::getDepthRange() const
	{
		return m_depthRange;
	}

	bool Profile::hasInvalidDepth() const
	{
		return m_hasInvalidDepth;
	}

	int Profile::getBitDepth() const
	{
		return m_bitDepth;
	}

	void Profile::setBitDepth(int depth)
	{
		m_bitDepth = depth;
	}

	void Profile::setImageName(std::string filename)
	{
		m_filepath = filename;
	}

	ColorFormat Profile::getColorFormat() const
	{
		return m_colorFormat;
	}
	
	std::string Profile::getFileName() const
	{
		return m_filepath;
	}

	std::string Profile::getCameraName() const
	{
		return m_cameraname;
	}

	DisplacementMethod Profile::getDisplacementMethod() const
    {
        return m_displacementMethod;
    }

	void Profile::printTo(std::ostream& stream) const
	{
		stream << "Profile bit depth:" << m_bitDepth << "b " << m_depthRange;
		stream << m_resolution << ' ';
		if (m_cropRegion != cv::Rect(cv::Point(), m_resolution)) {
			stream << m_cropRegion;
		}
	}	

	void Profile::validateUnused(json::Node root)
	{
		//if (root.require("Depthmap").asInt() != 1) {
		//	throw std::runtime_error("This version of RVS only supports Depthmap 1");
		//}

		// NOTE: This field is not used consistently by the 3DoF+ test material.
		//       For RVS instead use the order of the camera names to determine the blending order.
		//root.require("Background").asInt();
	}

	namespace
	{
		template<int N> cv::Vec<float, N> asFloatVec(json::Node node)
		{
			if (node.size() != N) {
				throw std::runtime_error("JSON parser: Expected a vector of floats");
			}
			cv::Vec<float, N> v;
			for (int i = 0; i != N; ++i) {
				v[i] = node.at(i).asFloat();
			}
			return v;
		}

		template<int N> cv::Vec<int, N> asIntVec(json::Node node)
		{
			if (node.size() != N) {
				throw std::runtime_error("JSON parser: Expected a vector of floats");
			}
			cv::Vec<int, N> v;
			for (int i = 0; i != N; ++i) {
				v[i] = node.at(i).asInt();
			}
			return v;
		}
	}

	
	void Profile::setDepthRangeFrom(json::Node root)
	{
		if(m_isDepth){
			m_depthRange = asFloatVec<2>(root.require("Depth_range"));
			if (!(m_depthRange[0] < m_depthRange[1])) {
				throw std::runtime_error("Inverted depth range: [near, far] with near > far is not allowed");
			}
		}
		else { 
			m_depthRange = cv::Vec2f(0, 0);
		}

		/*if (m_depthRange[1] > 1000.f) {
			throw std::runtime_error("Invalid depth range: [near, far] with far > 1000 is not allowed because 1000 stands for infinity. Please restrict depth range or change world units.");
		}*/
	}

	void Profile::setHasInvalidDepth(json::Node root)
	{
		// Backwards compatible with RVS 2
		m_hasInvalidDepth = true;

		auto node = root.optional("HasInvalidDepth");
		if (node) {
			m_hasInvalidDepth = node.asBool();
		}
	}
	
	void Profile::setBitDepthFrom(json::Node root)
	{
		m_bitDepth = root.require("BitDepth").asInt();
	}

	void Profile::setColorFormatFrom(json::Node root)
	{
		auto colorFormat = root.require("ColorSpace").asString();

		if (colorFormat == "YUV420") {
			m_colorFormat = ColorFormat::YUV420;
		}
		else if (colorFormat == "YUV400") {
			m_colorFormat = ColorFormat::YUV400;
		}
		else
			throw std::runtime_error("This version of RVS only supports YUV420 and YUV400 color space");
	}

	void Profile::setDisplacementMethodFrom(json::Node root){
	    auto node = root.optional("DisplacementMethod");
		if (node) {
        //        std::cout << "DisplacementMethod: " << node.asString() << std::endl;
			if (node.asString()=="Depth")
                m_displacementMethod = DisplacementMethod::depth;
			if (node.asString()=="Polynomial")
                m_displacementMethod = DisplacementMethod::polynomial;
		}
		else {
        //        std::cout << "DisplacementMethod: " << "Depth (default)" << std::endl;
                m_displacementMethod = DisplacementMethod::depth;
		}
	}

	void Profile::setFilepathFrom(json::Node root)
	{
		m_filepath = root.require("FilePath").asString();

	}

	void Profile::setIsDepth(bool isDepth)
	{
		m_isDepth = isDepth;
	}

	cv::Vec2f Profile::getDepthRange()
	{
		return m_depthRange;
	}

	std::string Profile::getResolutionStr() const
	{
		return std::to_string(m_resolution.width) + "x" + std::to_string(m_resolution.height);
	}

	std::string Profile::getBitDepthStr() const
	{
		if (m_bitDepth == 8)
			return "yuv420p";
		if (m_bitDepth == 10)
			return "yuv420p10le";
		if (m_bitDepth == 16)
			return "yuv420p16le";
	}

	cv::Size Profile::getPaddedSize() const
	{
		return m_resolution;
	}

	cv::Size Profile::getSize() const
	{
		return m_cropRegion.size();
	}

	cv::Rect Profile::getCropRegion() const
	{
		return m_cropRegion;
	}

	void Profile::setResolutionFrom(json::Node root)
	{
		m_resolution = cv::Size(asIntVec<2>(root.require("Resolution")));
	}

	void Profile::setCropRegionFrom(json::Node root)
	{
		auto node = root.optional("Crop_region");
		if (node) {
			auto values = asIntVec<4>(node);
			m_cropRegion = cv::Rect(values[0], values[1], values[2], values[3]);
		}
		else {
			m_cropRegion = cv::Rect(cv::Point(), m_resolution);
		}
	}
}


rvs::Profile::Profile(const Profile& profile)
	: m_root              (profile.m_root), 
	  m_isDepth           (profile.m_isDepth), 
	  m_depthRange        (profile.m_depthRange), 
	  m_hasInvalidDepth   (profile.m_hasInvalidDepth), 
	  m_bitDepth          (profile.m_bitDepth), 
	  m_colorFormat       (profile.m_colorFormat), 
	  m_displacementMethod(profile.m_displacementMethod), 
	  m_filepath          (profile.m_filepath), 
	  m_cameraname        (profile.m_cameraname), 
	  m_resolution        (profile.m_resolution), 
	  m_cropRegion        (profile.m_cropRegion)
{
}

rvs::Profile::Profile(const json::Node& root, bool isDepth, const cv::Vec2f& depthRange, bool hasInvalidDepth, int bitDepth, const ColorFormat& colorFormat, const DisplacementMethod& displacementMethod, const std::string& filepath, const std::string& cameraname, const std::string& profilename, const cv::Size& resolution, const cv::Rect& cropRegion)
	: m_root              (root), 
	  m_isDepth           (isDepth), 
	  m_depthRange        (depthRange), 
	  m_hasInvalidDepth   (hasInvalidDepth), 
	  m_bitDepth          (bitDepth), 
	  m_colorFormat       (colorFormat), 
	  m_displacementMethod(displacementMethod), 
	  m_filepath          (filepath), 
	  m_cameraname        (cameraname), 
	  m_resolution        (resolution), 
	  m_cropRegion        (cropRegion)
{
}
