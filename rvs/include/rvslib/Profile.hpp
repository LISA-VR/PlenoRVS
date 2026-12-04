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

#ifndef _PROFILE_HPP_
#define _PROFILE_HPP_

#include <rvslib/JsonParser.hpp>
#include <opencv2/core.hpp>

/**
@file Profile.hpp
\brief Definition of video profile
*/

namespace rvs
{
	enum class ColorFormat {
		YUV420,
		YUV400
	};

	enum class DisplacementMethod {
		depth,
		polynomial
	};

	/** Camera and video profile */
	class Profile {
	public:
		/** Camera profile
		@param profile The camera and video profile of this camera
		*/
		static Profile readFrom(json::Node profile, bool isDepth);

		/** Direct access to the parameter set for the software platform and proposals */
		json::Node const& getRoot() const;

		/** Texture bit depth */
		int getBitDepth() const;

		void setBitDepth(int depth);
		void setImageName(std::string filename);

		/** Color space */
		ColorFormat getColorFormat() const;

		std::string getFileName() const;
		std::string getCameraName() const;
		DisplacementMethod getDisplacementMethod() const;
		/** Padded image size (before cropping) */
		cv::Size getPaddedSize() const;

		/** Image size after cropping */
		cv::Size getSize() const;

		/** Image parameter of crop region:

		perspective: principle point relates to uncropped region
		equirectangular: angular ranges relate to cropped region */
		cv::Rect getCropRegion() const;

		/** Depth range

		perspective: [znear, zfar]
		equirectangular: [Rmin, Rmax] */
		cv::Vec2f getDepthRange() const;

		/** Has invalid depth flag */
		bool hasInvalidDepth() const;

		void printTo(std::ostream& stream) const;
		cv::Vec2f getDepthRange();

		std::string getResolutionStr() const;
		std::string getBitDepthStr() const;

	private:
		Profile(json::Node root);

		void setDepthRangeFrom(json::Node root);
		void setHasInvalidDepth(json::Node root);
		void setBitDepthFrom(json::Node root);
		void setColorFormatFrom(json::Node root);
		void setDisplacementMethodFrom(json::Node root);
		void setFilepathFrom(json::Node root);
		void setResolutionFrom(json::Node root);
		void setCropRegionFrom(json::Node root);

		void setIsDepth(bool isDepth);

		/** Validate some fields of the JSON format that RVS is not effectively using */
		static void validateUnused(json::Node root);

		json::Node m_root;
		bool m_isDepth;
		cv::Vec2f m_depthRange;
		bool m_hasInvalidDepth;
		int m_bitDepth;
		ColorFormat m_colorFormat;
		DisplacementMethod m_displacementMethod;
		std::string m_filepath;
		std::string m_cameraname;
		cv::Size m_resolution;
		cv::Rect m_cropRegion;
	public:

		Profile() = default;
		Profile(const Profile& profile);
		Profile(const json::Node& m_root, bool m_isDepth, const cv::Vec2f& m_depthRange, bool m_hasInvalidDepth, int m_bitDepth, const ColorFormat& m_colorFormat, const DisplacementMethod& m_displacementMethod, const std::string& m_filepath, const std::string& m_cameraname, const std::string& m_profilename, const cv::Size& m_resolution, const cv::Rect& m_cropRegion);
	};
}

#endif
