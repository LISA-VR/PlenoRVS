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

#ifndef _PARAMETERS_HPP_
#define _PARAMETERS_HPP_

#include <rvslib/JsonParser.hpp>
#include <rvslib/Profile.hpp>
#include <opencv2/core.hpp>

/**
@file Parameters.hpp
\brief Definition of extrinsic and intrinsic camera parameters as well as video parameters
*/

namespace rvs
{
	/**\brief Projection type

	\see Projector*/
	enum class ProjectionNumber {
		perspective,
		equirectangular,
		plenoptic,
		Xslit,
		orthographic,
	};

	namespace ProjectionType {
		auto const perspective = "Perspective";
		auto const equirectangular = "Equirectangular";
		auto const plenoptic = "Plenoptic";
		auto const Xslit = "XSlit";
		auto const orthographic = "Orthographic";
		int get_number(std::string proj);
	}

	/** Camera and video parameters */
	class Parameters {
	public:
		/** Camera parameters
		@param parameters The camera and video parameters of this camera
		*/
		static Parameters readFrom(json::Node parameters);

		/** Direct access to the parameter set for the software platform and proposals */
		json::Node const& getRoot() const;

		/** The projection type */
		std::string const& getProjectionType() const;

		/** Extrinsic parameter of rotation (Euler angles, degrees) */
		cv::Vec3f getRotation() const;

		/** Set rotation (Euler angles, degrees) */
		void setRotation(cv::Vec3f);

		/** Get rotation as a matrix */
		cv::Matx33f getRotationMatrix() const;

		/** Extrinsic parameter of translation */
		cv::Vec3f getPosition() const;

		/** Set a new translation */
		void setPosition(cv::Vec3f);

		std::string getName() const;
		
		/** Horizontal angular range (degrees) */
		cv::Vec2f getHorRange() const;

		/** Vertical angular range (degrees) */
		cv::Vec2f getVerRange() const;

		/** Is full horizontal angular range? */
		bool isFullHorRange() const;

		/** Intrinsic parameter of focal length (perspective) */
		cv::Vec2f getFocal() const;
		void setFocal(cv::Vec2f f);

		/** Intrinsic parameter of principle point (perspective)

		The value returned is already adjusted to refer to the cropped region. */
		cv::Vec2f getPrinciplePoint() const;
		void setPrinciplePoint(cv::Vec2f p);

		/** Print a description */
		void printTo(std::ostream& stream) const;

		cv::Matx44f getSlit1() const;
		cv::Matx44f getSlit2() const;
		cv::Vec2f getAngles() const;
		float getSlitDist() const;
		void setSlit(cv::Vec6f slit, int i);

		float getOrthographicRatio() const;

		float getPlenoptic_diameter()  const;
		cv::Vec2f getPlenoptic_center()const;
		float getPlenoptic_pixelsize() const;
		float getPlenoptic_s() const;
		float getPlenoptic_D() const;
		float getPlenoptic_F() const;
		int   getPlenoptic_config() const;
		int	  getNumberOfPasses() const;
		int	  getNumberOfMLSeeingObjLine() const;


	private:
		Parameters(json::Node root);

		void setProjectionFrom(json::Node root);
		void setPositionFrom(json::Node root);
		void setRotationFrom(json::Node root);
		void setHorRangeFrom(json::Node root);
		void setVerRangeFrom(json::Node root);
		void setFocalFrom(json::Node root);
		void setPrinciplePointFrom(json::Node root);
		void setAngles(json::Node root);
		void setSlitDist(json::Node root);
		void setSlit1(json::Node root);
		void setSlit2(json::Node root);
		void setOrthographicRatio(json::Node root);

		void setPlenoptic_diameterFrom  (json::Node root)  ;
		void setPlenoptic_centerFrom  (json::Node root);
		void setPlenoptic_pixelsizeFrom  (json::Node root) ;
		void setPlenoptic_sFrom  (json::Node root);
		void setPlenoptic_DFrom  (json::Node root);
		void setPlenoptic_FFrom  (json::Node root);
		void setPlenoptic_configFrom  (json::Node root);
		void setPlenoptic_DepthRangeFrom(json::Node root);

		/** Validate some fields of the JSON format that RVS is not effectively using */
		static void validateUnused(json::Node root);

		json::Node m_root;
		std::string m_name;
		std::string m_projectionType;
		cv::Vec3f m_position;
		cv::Vec3f m_rotation;
		cv::Vec2f m_horRange;
		cv::Vec2f m_verRange;
		bool m_isFullHorRange;
		cv::Vec2f m_focal;
		cv::Vec2f m_principlePoint;
		cv::Vec6f m_slit1;
		cv::Vec6f m_slit2;
		cv::Vec2f m_angles;
		float m_slit_dist;
		cv::Vec4f m_point1;
		cv::Vec4f m_point2;
		float m_orthographicRatio;

		float m_plenoptic_diameter;
		cv::Vec2f m_plenoptic_center;
		float m_plenoptic_pixelsize;
		float m_plenoptic_s;
		float m_plenoptic_D;
		float m_plenoptic_F;
		int   m_plenoptic_config;
		cv::Vec2f m_plenoptic_depthRange;
	};
}

#endif
