
#include "rvslib/StreamView.hpp"

#if WITH_CUDA_VIDEO_DECODER
#include <cudadecoder/VideoGLFactory.hpp>
#endif

namespace rvs {
	StreamView::StreamView(Profile const& profile_color, Profile const& profile_depth, int number_of_frames, int start_frame)
		:
		profile_color(profile_color),
		profile_depth(profile_depth),
		number_of_frames(number_of_frames),
		start_frame(start_frame)
	{};

	VectorInputView::VectorInputView(Profile const& profile_color, Profile const& profile_depth, int number_of_frames, int start_frame)
		: StreamView(profile_color, profile_depth, number_of_frames, start_frame)
	{
		auto filename = profile_color.getFileName();
		auto depthname = profile_depth.getFileName();
		if (filename.substr(filename.size() - 4, 4) == ".yuv") {
			resize(number_of_frames);
		}
		else {
			resize(1);
			is_multiframe = false;
		}
		for (size_t i = 0; i < size(); ++i)
			operator[](i) = std::shared_ptr<InputView>(new InputView(profile_color, profile_depth, i + start_frame));
	};
	std::shared_ptr<InputView> VectorInputView::get(size_t n) {
		if (is_multiframe)
			return operator[](n - start_frame);
		else if (n + 1 == number_of_frames)
			return operator[](0);
		else
			return std::shared_ptr<InputView>(nullptr);
	}
	size_t VectorInputView::size() const { return std::vector<std::shared_ptr<InputView>>::size(); }
	void VectorInputView::loadAll(size_t start, size_t end) {
		for (size_t i = start; i < end; i++) {
			load(i);
		}
	};
	void VectorInputView::loadAll() {
		for (size_t i = 0; i < size(); i++) {
			load(i);
		}
	}
	void VectorInputView::unloadAll(size_t start, size_t end) {
		for (size_t i = start; i < end; i++)
			unload(i);
	}
	void VectorInputView::unloadAll() {
		for (size_t i = 0; i < size(); i++)
			unload(i);
	}
	void VectorInputView::load(size_t frame) {
		operator[](frame - start_frame)->load();
#if WITH_OPENGL
		if (g_with_opengl) {
			operator[](frame - start_frame)->image_texture = opengl::cvMat2glTexture(operator[](frame - start_frame)->get_color());
			;
			if (operator[](frame - start_frame)->get_displacementMethod() == DisplacementMethod::depth) {
				operator[](frame - start_frame)->depth_texture = opengl::cvMat2glTexture(operator[](frame - start_frame)->get_depth() / profile_depth.getDepthRange()[1]);
				operator[](frame - start_frame)->alpha_texture = opengl::cvMat2glTexture(cv::Mat1f::zeros(profile_depth.getSize()));
			}
			if (operator[](frame - start_frame)->get_displacementMethod() == DisplacementMethod::polynomial) {
				std::array<cv::Mat1f, 20> polynomial = operator[](frame - start_frame)->get_polynomial_depth().m_polynomial;
				operator[](frame - start_frame)->depth_texture = opengl::cvMat2glTexture(polynomial[9]);
				operator[](frame - start_frame)->mask_texture = opengl::cvMat2glTexture(polynomial[19]);
				
				std::vector<cv::Mat1f> pol1 = { polynomial[0],polynomial[1],polynomial[2],polynomial[3] };
				std::vector<cv::Mat1f> pol2 = { polynomial[4],polynomial[5],polynomial[6],polynomial[7] };
				std::vector<cv::Mat1f> pol3 = { polynomial[8],polynomial[9],polynomial[10],polynomial[11] };
				std::vector<cv::Mat1f> pol4 = { polynomial[12],polynomial[13],polynomial[14],polynomial[15] };
				std::vector<cv::Mat1f> pol5 = { polynomial[16],polynomial[17],polynomial[18],polynomial[19] };
				cv::Mat4f p1, p2, p3, p4, p5;
				cv::merge(pol1, p1);
				cv::merge(pol2, p2);
				cv::merge(pol3, p3);
				cv::merge(pol4, p4);
				cv::merge(pol5, p5);
				operator[](frame - start_frame)->polynomial1_texture = opengl::cvMat2glTexture(p1);
				operator[](frame - start_frame)->polynomial2_texture = opengl::cvMat2glTexture(p2);
				operator[](frame - start_frame)->polynomial3_texture = opengl::cvMat2glTexture(p3);
				operator[](frame - start_frame)->polynomial4_texture = opengl::cvMat2glTexture(p4);
				operator[](frame - start_frame)->polynomial5_texture = opengl::cvMat2glTexture(p5);
 			}
		}
#endif
	}
	void VectorInputView::unload(size_t frame) {
		operator[](frame - start_frame)->unload();
#if WITH_OPENGL
		if (g_with_opengl) {
			glDeleteTextures(GLsizei(1), &(GLuint&)(operator[](frame - start_frame)->image_texture));
			glDeleteTextures(GLsizei(1), &(GLuint&)(operator[](frame - start_frame)->depth_texture));
			glDeleteTextures(GLsizei(1), &(GLuint&)(operator[](frame - start_frame)->alpha_texture));
		}
#endif
	}

#if WITH_CUDA_VIDEO_DECODER
	DecoderNvVid::DecoderNvVid(Profile const& profile_color, Profile const& profile_depth, int number_of_frames, int start_frame)
		// TODO start_frame not used..
			: StreamView(profile_color, profile_depth, number_of_frames, start_frame)
	{
		auto filename = profile_color.getFileName();
		auto depthname = profile_depth.getFileName();
		// Display is set to internal as we do not need to display the depth maps on screen.
		videoGLColor = VideoGLFactory::get_instance(LoadOptions::LOAD_BY_BLOCK_OF_N_VIEWS, filename, MAP_KIND::COLOR, DISPLAY::SCREEN, 0); // Last param gpu number
		videoGLDepth = VideoGLFactory::get_instance(LoadOptions::LOAD_BY_BLOCK_OF_N_VIEWS, depthname, MAP_KIND::DEPTH, DISPLAY::INTERNAL, 0); // TODOD
		videoGLDepth->set_znear(profile_depth.getDepthRange()[0]);
		videoGLDepth->set_zfar(profile_depth.getDepthRange()[1]);
		resize(number_of_frames);
		for (int i = 0; i < number_of_frames; ++i)
			operator[](i) = std::shared_ptr<InputView>(new InputView(profile_color, profile_depth, i));
	}

	std::shared_ptr<InputView> DecoderNvVid::get(size_t n) {
		return operator[](n);
	}

	size_t DecoderNvVid::size() const { return std::vector<std::shared_ptr<InputView>>::size(); }
	
	void DecoderNvVid::loadAll(size_t start, size_t end) {
		for (size_t i = start; i < end; i++) {
			load(i);
		}
	}
	
	void DecoderNvVid::loadAll() {
		//for (int i = 0; i < size(); i++) {
		//	load(i);
		//}
		load(0);
		// We only need to load the first frame, depending on the decoder it will load all the frames or a block of N frames, or on demand.
	}

	void DecoderNvVid::unloadAll(size_t start, size_t end) {
		for (int i = start; i < end; i++)
			unload(i);
	}

	void DecoderNvVid::unloadAll() {
		// No need, we load all by the destructor
	}
	void DecoderNvVid::load(size_t frame) {
		//frame = frame % (operator[](frame)->image_texture)->get_number_of_frames(); // restart the video from beginning.
		// TODO better.. redemarrer la video si jamais elle est finie // QUICK AND?DIRTY
		/*
		if (videoGLColor->video_ended() || videoGLDepth->video_ended()) {
			videoGLColor->reinit();
			videoGLDepth->reinit();
		}
		//*/

		rvs::opengl::rd_start_capture_frame();
		operator[](frame)->image_texture = videoGLColor->getFrame(frame); //TODO: return the requiered frame even after playing the video once 
		rvs::opengl::rd_end_capture_frame();
		GLuint depthtexture = videoGLDepth->getFrame(frame);
		operator[](frame)->set_VAO_VBO_EBO(depthtexture);
		operator[](frame)->depth_texture = depthtexture; //TODO: return the requiered frame even after playing the video once 
	}
	void DecoderNvVid::unload(size_t frame) {}
#endif

}
