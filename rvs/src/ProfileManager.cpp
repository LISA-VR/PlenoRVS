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
#include <rvslib/ProfileManager.hpp>

namespace rvs
{
	void ProfileManager::addColorProfiles(ProfileList profile_list)
	{
		m_profiles_color.push_back(profile_list);
	}
	void ProfileManager::addDepthProfiles(ProfileList profile_list)
	{
		m_profiles_depth.push_back(profile_list);
	}
	std::string ProfileManager::getOutputName(std::string cameraName, std::string outputfiletype) const
	{
		std::string output_fullname = m_profile_color_output->getFileName();
		std::string output_basename = output_fullname.substr(0, output_fullname.size() - 4);
		std::string output_ext      = output_fullname.substr(output_fullname.size() - 4,4);

		std::string colorProfileName = m_profiles_color[getCurrentProfileColor()].m_name;
		std::string depthProfileName = m_profiles_depth[getCurrentProfileDepth()].m_name;
		return output_basename	+ outputfiletype + "_"
								+ cameraName + "_" 
								+ colorProfileName + "_"
								+ depthProfileName
								+ ((output_ext == ".yuv")?"_" + m_profile_color_output->getResolutionStr() + "_" + m_profile_color_output->getBitDepthStr() : "")
								+ output_ext;
			
	}
	std::string ProfileManager::getOutputNameColor(std::string cameraName)  const
	{
		return getOutputName(cameraName, OutputFileType::color);
	}
	std::string ProfileManager::getOutputNameDepth(std::string cameraName) const
	{
		return getOutputName(cameraName, OutputFileType::depth);
	}
	std::string ProfileManager::getOutputNameMask(std::string cameraName) const
	{
		return getOutputName(cameraName, OutputFileType::mask);
	}
	std::string ProfileManager::getOutputNameMaskedColor(std::string cameraName) const
	{
		return getOutputName(cameraName, OutputFileType::maskedColor);
	}
	std::string ProfileManager::getOutputNameMaskedDepth(std::string cameraName) const
	{
		return getOutputName(cameraName, OutputFileType::maskedDepth);
	}
	Profile ProfileManager::getOutputColor() const
	{
		return *m_profile_color_output;
	}
	Profile ProfileManager::getOutputDepth() const
	{
		return *m_profile_depth_output;
	}
	Profile ProfileManager::getOutputMask() const
	{
		return *m_profile_mask_output;
	}
	Profile ProfileManager::getOutputMaskedColor() const
	{
		return *m_profile_masked_color_output;
	}
	Profile ProfileManager::getOutputMaskedDepth() const
	{
		return *m_profile_masked_depth_output;
	}
	Profile ProfileManager::getOutputColor(std::string cameraName) const
	{
		Profile p = Profile(*m_profile_color_output);
		p.setImageName(getOutputNameColor(cameraName));
		return p;
	}
	Profile ProfileManager::getOutputDepth(int virtualView) const
	{
		return *m_profile_depth_output;
	}
	Profile ProfileManager::getOutputMask(int virtualView) const
	{
		return *m_profile_mask_output;
	}
	Profile ProfileManager::getOutputMaskedColor(int virtualView) const
	{
		return *m_profile_masked_color_output;
	}
	Profile ProfileManager::getOutputMaskedDepth(int virtualView) const
	{
		return *m_profile_masked_depth_output;
	}
	void ProfileManager::setOutputColor(Profile profile)
	{
		m_profile_color_output = std::make_shared<Profile>(profile);
		m_saveColor = true;
	}
	void ProfileManager::setOutputDepth(Profile profile)
	{
		m_profile_depth_output = std::make_shared<Profile>(profile);
		m_saveDepth = true;
	}
	void ProfileManager::setOutputMask(Profile profile)
	{
		m_profile_mask_output = std::make_shared<Profile>(profile);
		m_saveMask = true;
	}
	void ProfileManager::setOutputMaskedColor(Profile profile)
	{
		m_profile_masked_color_output = std::make_shared<Profile>(profile);
		m_saveMaskedColor = true;
	}
	void ProfileManager::setOutputMaskedDepth(Profile profile)
	{
		m_profile_masked_depth_output = std::make_shared<Profile>(profile);
		m_saveMaskedDepth = true;
	}
	size_t ProfileManager::size() const
	{
		return m_profiles_color.size()*m_profiles_depth.size();
	}
	void ProfileManager::incrementCurrentProfile()
	{
		m_currentProfile++;
		m_currentProfile = m_currentProfile % size();
	}
	cv::Vec2f ProfileManager::getDepthRange(std::string name)
	{
		int idx_name = searchDepthWithName(name);
		return m_profiles_depth[getCurrentProfileDepth()][idx_name].getDepthRange();
	}
	cv::Size ProfileManager::getSize(std::string name)
	{
		int idx_name = searchDepthWithName(name);
		return m_profiles_color[getCurrentProfileColor()][idx_name].getSize();
	}
	int ProfileManager::getCurrentProfileDepth() const
	{
		return m_currentProfile % m_profiles_depth.size();
	}
	int ProfileManager::getCurrentProfileColor() const
	{
		return int(m_currentProfile / m_profiles_depth.size());
	}
	size_t ProfileManager::searchDepthWithName(std::string name)
	{
		for (auto p = 0; p< m_profiles_depth[getCurrentProfileDepth()].size();p++)
			if (m_profiles_depth[getCurrentProfileDepth()][p].getCameraName() == name)
				return p;
		std::ostringstream what;
		what << "Camera \"" << name << "\" does not have any depth profile in profile " << m_profiles_depth[getCurrentProfileDepth()].m_name;
		throw std::runtime_error(what.str());

	}
	size_t ProfileManager::searchColorWithName(std::string name)
	{
		for (auto p = 0; p < m_profiles_color[getCurrentProfileColor()].size(); p++)
			if (m_profiles_color[getCurrentProfileColor()][p].getCameraName() == name)
				return p;
		std::ostringstream what;
		what << "Camera \"" << name << "\" does not have any color profile in profile " << m_profiles_color[getCurrentProfileColor()].m_name;
		throw std::runtime_error(what.str());
	}
	std::vector<std::string> ProfileManager::getTextureNames()
	{
		int cur = getCurrentProfileColor();
		std::vector<std::string> listfiles(m_profiles_color[cur].size());
		for (auto i = 0; i < listfiles.size(); i++) {
			listfiles[i] = m_profiles_color[cur][i].getFileName();
		}
		return listfiles;
	}
	std::vector<std::string> ProfileManager::getDepthNames()
	{
		int cur = getCurrentProfileDepth();
		std::vector<std::string> listfiles(m_profiles_depth[cur].size());
		for (auto i = 0; i < listfiles.size(); i++) {
			listfiles[i] = m_profiles_depth[cur][i].getFileName();
		}
		return listfiles;
	}
	std::vector<Profile> ProfileManager::getTextures()
	{
		int cur = getCurrentProfileColor();
		return m_profiles_color[cur].m_profiles;
	}
	std::vector<Profile> ProfileManager::getDepths()
	{
		int cur = getCurrentProfileDepth();
		return m_profiles_depth[cur].m_profiles;
	}

	bool ProfileManager::saveColor()
	{
		return m_saveColor;
	}

	bool ProfileManager::saveDepth()
	{
		return m_saveDepth;
	}

	bool ProfileManager::saveMask()
	{
		return m_saveMask;
	}

	bool ProfileManager::saveMaskedColor()
	{
		return m_saveMaskedColor;
	}

	bool ProfileManager::saveMaskedDepth()
	{
		return m_saveMaskedDepth;
	}

}
