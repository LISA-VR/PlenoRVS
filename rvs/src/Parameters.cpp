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

#include <rvslib/Parameters.hpp>
#include <rvslib/PoseTraces.hpp>

#include <cassert>
#include <iostream>
#include <stdexcept>

namespace rvs
{
	namespace ProjectionType {
		int get_number(std::string proj) {
			if (proj == ProjectionType::perspective)
				return (int)ProjectionNumber::perspective;
			if (proj == ProjectionType::equirectangular)
				return (int)ProjectionNumber::equirectangular;
			if (proj == ProjectionType::plenoptic)
				return (int)ProjectionNumber::plenoptic;
			if (proj == ProjectionType::Xslit)
				return (int)ProjectionNumber::Xslit;
			if (proj == ProjectionType::orthographic)
				return (int)ProjectionNumber::orthographic;
			return -1;
		}
	}
	namespace
	{
		cv::Matx33f rotationMatrixFromRotationAroundX(float rx)
		{
			return cv::Matx33f(
				1.f, 0.f, 0.f,
				0.f, cos(rx), -sin(rx),
				0.f, sin(rx), cos(rx));
		}

		cv::Matx33f rotationMatrixFromRotationAroundY(float ry)
		{
			return cv::Matx33f(
				cos(ry), 0.f, sin(ry),
				0.f, 1.f, 0.f,
				-sin(ry), 0.f, cos(ry));
		}

		cv::Matx33f rotationMatrixFromRotationAroundZ(float rz)
		{
			return cv::Matx33f(
				cos(rz), -sin(rz), 0.f,
				sin(rz), cos(rz), 0.f,
				0.f, 0.f, 1.f);
		}

		cv::Matx33f EulerAnglesToRotationMatrix(cv::Vec3f rotation)
		{
			return
				rotationMatrixFromRotationAroundZ(rotation[0]) *
				rotationMatrixFromRotationAroundY(rotation[1]) *
				rotationMatrixFromRotationAroundX(rotation[2]);
		}
	}

	Parameters::Parameters(json::Node root)
		: m_root(root)
	{}

	Parameters Parameters::readFrom(json::Node root)
	{
		Parameters parameters(root);

		parameters.setProjectionFrom(root);
		parameters.setPositionFrom(root);
		parameters.setRotationFrom(root);
		parameters.setHorRangeFrom(root);
		parameters.setVerRangeFrom(root);
		parameters.setFocalFrom(root);
		parameters.setPrinciplePointFrom(root);
		parameters.setSlit1(root);
		parameters.setSlit2(root);
		parameters.setAngles(root);
		parameters.setSlitDist(root);
		parameters.setOrthographicRatio(root);

		parameters.setPlenoptic_diameterFrom(root);
		parameters.setPlenoptic_centerFrom(root);
		parameters.setPlenoptic_pixelsizeFrom(root);
		parameters.setPlenoptic_sFrom(root);
		parameters.setPlenoptic_DFrom(root);
		parameters.setPlenoptic_FFrom(root);
		parameters.setPlenoptic_configFrom(root);

		Parameters::validateUnused(root);


		return parameters;
	}

	json::Node const& Parameters::getRoot() const
	{
		return m_root;
	}

	std::string const& Parameters::getProjectionType() const
	{
		return m_projectionType;
	}

	cv::Vec3f Parameters::getRotation() const
	{
		return m_rotation;
	}

	void Parameters::setRotation(cv::Vec3f rotation)
	{
		m_rotation = rotation;
	}

	cv::Matx33f Parameters::getRotationMatrix() const
	{
		auto const radperdeg = 0.01745329252f;
		return EulerAnglesToRotationMatrix(radperdeg * m_rotation);
	}

	cv::Vec3f Parameters::getPosition() const
	{
		return m_position;
	}

	void Parameters::setPosition(cv::Vec3f position)
	{
		m_position = position;
	}

	std::string Parameters::getName() const
	{
		return m_name;
	}

	cv::Vec2f Parameters::getHorRange() const
	{
		assert(m_projectionType == ProjectionType::equirectangular);
		return m_horRange;
	}

	cv::Vec2f Parameters::getVerRange() const
	{
		assert(m_projectionType == ProjectionType::equirectangular);
		return m_verRange;
	}

	bool Parameters::isFullHorRange() const
	{
		return m_isFullHorRange;
	}

	cv::Vec2f Parameters::getFocal() const
	{
		assert(m_projectionType == ProjectionType::perspective || m_projectionType == ProjectionType::Xslit || m_projectionType == ProjectionType::plenoptic);
		return m_focal;
	}

	void Parameters::setFocal(cv::Vec2f f)
	{
		m_focal = f;
	}

	cv::Vec2f Parameters::getPrinciplePoint() const
	{
		assert(m_projectionType == ProjectionType::perspective || m_projectionType == ProjectionType::plenoptic);
		return m_principlePoint;// -cv::Vec2f(cv::Point2f(m_cropRegion.tl())); //TODO use crop region of the current profile
	}

	void Parameters::setPrinciplePoint(cv::Vec2f p)
	{
		m_principlePoint = p;
	}

	//dual plucker matrix
	cv::Matx44f Parameters::getSlit1() const {
		return cv::Matx44f(
			0, m_slit1[5], -m_slit1[4], m_slit1[3],
			-m_slit1[5], 0, m_slit1[2], -m_slit1[1],
			m_slit1[4], -m_slit1[2], 0, m_slit1[0],
			-m_slit1[3], m_slit1[1], -m_slit1[0], 0
		);
	}

	//dual plucker matrix
	cv::Matx44f Parameters::getSlit2() const {
		return cv::Matx44f(
			0, m_slit2[5], -m_slit2[4], m_slit2[3],
			-m_slit2[5], 0, m_slit2[2], -m_slit2[1],
			m_slit2[4], -m_slit2[2], 0, m_slit2[0],
			-m_slit2[3], m_slit2[1], -m_slit2[0], 0
		);
	}
	void Parameters::setSlit(cv::Vec6f slit, int i)
	{
		cv::Vec6f s (slit[0] * slit[4] - slit[3] * slit[1],
			slit[0] * slit[5] - slit[3] * slit[2],
			slit[0] - slit[3],
			slit[1] * slit[5] - slit[4] * slit[2],
			slit[1] - slit[4],
			slit[2] - slit[5]);
		if (i == 1)
			m_slit1 = s;
		else if (i == 2)
			m_slit2 = s;
	}

	cv::Vec2f Parameters::getAngles() const
	{
		assert(m_projectionType == ProjectionType::Xslit);
		return m_angles;
	}
	float Parameters::getSlitDist() const
	{
		assert(m_projectionType == ProjectionType::Xslit);
		return m_slit_dist;
	}

	float Parameters::getOrthographicRatio() const
	{
		return m_orthographicRatio;
	}

	float Parameters::getPlenoptic_diameter() const
	{
		return m_plenoptic_diameter;
	}

	cv::Vec2f Parameters::getPlenoptic_center() const
	{
		return m_plenoptic_center;
	}

	float Parameters::getPlenoptic_pixelsize() const
	{
		return m_plenoptic_pixelsize;
	}

	float Parameters::getPlenoptic_s() const
	{
		return m_plenoptic_s;
	}

	float Parameters::getPlenoptic_D() const
	{
		return m_plenoptic_D;
	}

	float Parameters::getPlenoptic_F() const
	{
		return m_plenoptic_F;
	}

	int Parameters::getPlenoptic_config() const
	{
		return m_plenoptic_config;
	}

	int Parameters::getNumberOfPasses() const
	{
		int r = getNumberOfMLSeeingObjLine();
		return (3 * r + 2) * (r + 1) - (2 * r + 1);
	}

	int Parameters::getNumberOfMLSeeingObjLine() const
	{
		if (m_projectionType != ProjectionType::plenoptic)
			return 0;
		float r_near = (m_plenoptic_D - m_plenoptic_F - m_plenoptic_F * m_plenoptic_F / (m_plenoptic_depthRange[0] - m_plenoptic_F)) / m_plenoptic_s;
		float r_far = (m_plenoptic_D - m_plenoptic_F - m_plenoptic_F * m_plenoptic_F / (m_plenoptic_depthRange[1] - m_plenoptic_F)) / m_plenoptic_s;
		int max_nb_of_micro_images_seeing_obj_line = ceil(cv::max(abs(r_near), abs(r_far)));
		return cv::min(10, max_nb_of_micro_images_seeing_obj_line);
	}

	void Parameters::printTo(std::ostream& stream) const
	{
		stream << ' ' << m_projectionType << ' ';
		if (m_projectionType == ProjectionType::equirectangular) {
			stream << m_horRange << ' ' << m_verRange;
		}
		if (m_projectionType == ProjectionType::perspective) {
			stream << m_focal << ' ' << m_principlePoint;
		}
		if (m_projectionType == ProjectionType::Xslit) {
			stream << m_slit1 << m_slit2;
		}
		if (m_projectionType == ProjectionType::orthographic){
			stream << m_orthographicRatio;
		}
		stream << ' ' << m_position << ' ' << m_rotation;
	}

	void Parameters::setProjectionFrom(json::Node root)
	{
		m_projectionType = root.require("Projection").asString();
	}

	void Parameters::validateUnused(json::Node root)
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

	void Parameters::setPositionFrom(json::Node root)
	{
		m_position = asFloatVec<3>(root.require("Position"));
	}

	void Parameters::setRotationFrom(json::Node root)
	{
		m_rotation = asFloatVec<3>(root.require("Rotation"));
	}

	void Parameters::setHorRangeFrom(json::Node root)
	{
		if (m_projectionType == ProjectionType::equirectangular) {
			m_horRange = asFloatVec<2>(root.require("Hor_range"));

			m_isFullHorRange = false;
			try {
				m_isFullHorRange = asIntVec<2>(root.require("Hor_range")) == cv::Vec2i(-180, 180);
			}
			catch (std::runtime_error&) {}
		}
	}

	void Parameters::setVerRangeFrom(json::Node root)
	{
		if (m_projectionType == ProjectionType::equirectangular) {
			m_verRange = asFloatVec<2>(root.require("Ver_range"));
		}
	}


	void Parameters::setFocalFrom(json::Node root)
	{
		if (m_projectionType == ProjectionType::perspective) {
			m_focal = asFloatVec<2>(root.require("Focal"));
		}
		if (m_projectionType == ProjectionType::Xslit) {
			m_focal = asFloatVec<2>(root.require("Focal"));
		}
		if (m_projectionType == ProjectionType::plenoptic) {
			m_focal = asFloatVec<2>(root.require("Focal"));
		}
	}

	void Parameters::setPrinciplePointFrom(json::Node root)
	{
		if (m_projectionType == ProjectionType::perspective || m_projectionType == ProjectionType::plenoptic) {
			m_principlePoint = asFloatVec<2>(root.require("Principle_point"));
		}
	}

	void Parameters::setAngles(json::Node root)
	{
		if (m_projectionType == ProjectionType::Xslit) {
			cv::Vec2f angles = asFloatVec<2>(root.require("Angles"));
			m_angles = CV_PI*angles/180.0f;
		}
	}
	void Parameters::setSlitDist(json::Node root)
	{
		if (m_projectionType == ProjectionType::Xslit) {
			m_slit_dist = root.require("SlitDist").asFloat();
		}
	}

	void Parameters::setSlit1(json::Node root)
	{
		if (m_projectionType == ProjectionType::Xslit) {
			cv::Vec6f pts = asFloatVec<6>(root.require("Slit1"));
			m_slit1 = cv::Vec6f(pts[0] * pts[4] - pts[3] * pts[1],
				pts[0] * pts[5] - pts[3] * pts[2],
				pts[0] - pts[3],
				pts[1] * pts[5] - pts[4] * pts[2],
				pts[1] - pts[4],
				pts[2] - pts[5]);
			m_point1 = cv::Vec4f(pts[0], pts[1], pts[2], 1.f);
			m_point2 = cv::Vec4f(pts[3], pts[4], pts[5], 1.f);
		}
	}

	void Parameters::setSlit2(json::Node root)
	{
		if (m_projectionType == ProjectionType::Xslit) {
			cv::Vec6f pts = asFloatVec<6>(root.require("Slit2"));
			m_slit2 = cv::Vec6f(pts[0] * pts[4] - pts[3] * pts[1],
				pts[0] * pts[5] - pts[3] * pts[2],
				pts[0] - pts[3],
				pts[1] * pts[5] - pts[4] * pts[2],
				pts[1] - pts[4],
				pts[2] - pts[5]);
		}
	}

	
	void Parameters::setOrthographicRatio(json::Node root)
	{
		if (m_projectionType == ProjectionType::orthographic) {
			m_orthographicRatio = root.require("Ratio").asFloat();
		}
	}

	void Parameters::setPlenoptic_diameterFrom(json::Node root)
	{
		if (m_projectionType == ProjectionType::plenoptic)
		m_plenoptic_diameter = root.require("plenopticDiameter").asFloat();
	}

	void Parameters::setPlenoptic_centerFrom(json::Node root)
	{
		if (m_projectionType == ProjectionType::plenoptic)
		m_plenoptic_center = cv::Vec2f(asFloatVec<2>(root.require("plenopticCenter")));
	}

	void Parameters::setPlenoptic_pixelsizeFrom(json::Node root)
	{
		if (m_projectionType == ProjectionType::plenoptic)
		m_plenoptic_pixelsize = root.require("plenopticPixelSize").asFloat();
	}

	void Parameters::setPlenoptic_sFrom(json::Node root)
	{
		if (m_projectionType == ProjectionType::plenoptic)
		m_plenoptic_s = root.require("plenopticS").asFloat();
	}

	void Parameters::setPlenoptic_DFrom(json::Node root)
	{
		if (m_projectionType == ProjectionType::plenoptic)
		m_plenoptic_D = root.require("plenopticD").asFloat();
	}

	void Parameters::setPlenoptic_FFrom(json::Node root)
	{
		if (m_projectionType == ProjectionType::plenoptic)
		m_plenoptic_F = root.require("plenopticF").asFloat();
	}

	void Parameters::setPlenoptic_configFrom(json::Node root)
	{
		if (m_projectionType == ProjectionType::plenoptic)
		m_plenoptic_config = root.require("plenopticConfig").asInt();
	}

	void Parameters::setPlenoptic_DepthRangeFrom(json::Node root)
	{
		m_plenoptic_depthRange = asFloatVec<2>(root.require("PlenopticDepthRange"));
		if (!(m_plenoptic_depthRange[0] < m_plenoptic_depthRange[1])) {
			throw std::runtime_error("Inverted depth range: [near, far] with near > far is not allowed");
		}
	}

}
