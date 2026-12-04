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

#ifndef _PROFILEMANAGER_HPP_
#define _PROFILEMANAGER_HPP_

#include "JsonParser.hpp"

#include <string>
#include <vector>

/**
@file ProfileManager.hpp
\brief The file containing the profile management
*/

namespace rvs
{
	namespace OutputFileType
	{
		std::string const color = "";
		std::string const depth = "depth";
		std::string const mask = "mask";
		std::string const maskedColor = "maskedColor";
		std::string const maskedDepth = "maskedDepth";
	}

	struct ProfileList {
		std::vector<Profile> m_profiles;
		std::string m_name;
		Profile operator[](size_t idx) { return m_profiles[idx]; };
		size_t size() const { return m_profiles.size(); };
	};

	class ProfileManager {
	public:
		
		void addColorProfiles(ProfileList profile_list);
		void addDepthProfiles(ProfileList profile_list);
		std::string getOutputName(std::string cameraName, std::string outputfiletype) const;
		std::string getOutputNameColor(std::string cameraName) const;
		std::string getOutputNameDepth(std::string cameraName) const;
		std::string getOutputNameMask (std::string cameraName) const;
		std::string getOutputNameMaskedDepth(std::string cameraName) const;
		std::string getOutputNameMaskedColor(std::string cameraName) const;
		Profile getOutputColor(std::string cameraName) const;
		Profile getOutputDepth(int virtualView) const;
		Profile getOutputMask (int virtualView) const;
		Profile getOutputMaskedDepth(int virtualView) const;
		Profile getOutputMaskedColor(int virtualView) const;
		Profile getOutputColor() const;
		Profile getOutputDepth() const;
		Profile getOutputMask () const;
		Profile getOutputMaskedDepth() const;
		Profile getOutputMaskedColor() const;
		void setOutputColor(Profile profile);
		void setOutputDepth(Profile profile);
		void setOutputMask (Profile profile);
		void setOutputMaskedDepth(Profile profile);
		void setOutputMaskedColor(Profile profile);
		size_t size() const;
		void incrementCurrentProfile();
		cv::Vec2f getDepthRange(std::string name);
		cv::Size getSize(std::string name);
		int getCurrentProfileDepth() const;
		int getCurrentProfileColor() const;
		size_t searchDepthWithName(std::string name);
		size_t searchColorWithName(std::string name);
		std::vector<std::string> getTextureNames();
		std::vector<std::string> getDepthNames();
		std::vector<Profile> getTextures();
		std::vector<Profile> getDepths();
		bool saveColor();
		bool saveDepth();
		bool saveMask();
		bool saveMaskedColor();
		bool saveMaskedDepth();

	private:
		int m_currentProfile = 0;
		//input profiles
		std::vector<ProfileList> m_profiles_color;
		std::vector<ProfileList> m_profiles_depth;

		//output profiles TODO maybe make two classes, one for input and one for output
		std::shared_ptr<Profile> m_profile_color_output;
		std::shared_ptr<Profile> m_profile_depth_output;
		std::shared_ptr<Profile> m_profile_mask_output;
		std::shared_ptr<Profile> m_profile_masked_color_output;
		std::shared_ptr<Profile> m_profile_masked_depth_output;
		bool m_saveColor = false;
		bool m_saveDepth = false;
		bool m_saveMask = false;
		bool m_saveMaskedColor = false;
		bool m_saveMaskedDepth = false; //todo read all that from profile
	};

}

#endif
