#ifndef _STREAM_VIEW_HPP_
#define _STREAM_VIEW_HPP_

#include <rvslib/View.hpp>

#include <vector>

#if WITH_CUDA_VIDEO_DECODER
#include <cudadecoder/VideoGL.hpp>
#endif

#if WITH_OPENGL
#include <rvslib/opengl/Shader.hpp> // TODO needed ????
#endif

namespace rvs {
	class StreamView {
	public:
		StreamView(Profile const& profile_color, Profile const& profile_depth, int number_of_frames, int start_frame = 0);
		virtual std::shared_ptr<InputView> get(size_t n) = 0;
		virtual size_t size() const = 0;
		virtual void loadAll() = 0;
		virtual void loadAll(size_t start, size_t end) = 0;
		virtual void unloadAll(size_t start, size_t end) = 0;
		virtual void unloadAll() = 0;
		virtual void load(size_t frame) = 0;
		virtual void unload(size_t frame) = 0;
		const Profile profile_color;
		const Profile profile_depth;
		const int number_of_frames;
		const int start_frame;
		bool is_multiframe = true;
	};

	class VectorInputView : public StreamView, private std::vector<std::shared_ptr<InputView>> {
	public:
		VectorInputView(Profile const& profile_color, Profile const& profile_depth, int number_of_frames, int start_frame = 0);
		std::shared_ptr<InputView> get(size_t n);
		size_t size() const;
		void loadAll(size_t start, size_t end);
		void loadAll();
		void unloadAll(size_t start, size_t end);
		void unloadAll();
		void load(size_t frame);
		void unload(size_t frame);
	};

#if WITH_CUDA_VIDEO_DECODER
	class DecoderNvVid : public StreamView, private std::vector<std::shared_ptr<InputView>> {
	public:
		DecoderNvVid(Profile const& profile_color, Profile const& profile_depth, int number_of_frames, int start_frame = 0);
		std::shared_ptr<InputView> get(size_t n);
		size_t size() const;
		void loadAll(size_t start, size_t end);
		void loadAll();
		void unloadAll(size_t start, size_t end);
		void unloadAll();
		void load(size_t frame);
		void unload(size_t frame);

	private:
		VideoGL* videoGLColor;
		VideoGL* videoGLDepth;
	};
#endif

}
#endif
