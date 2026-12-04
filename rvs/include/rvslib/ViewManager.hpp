
#ifndef _VIEW_MANAGER_HPP_
#define _VIEW_MANAGER_HPP_

#include <string>
#include <vector>
#include <memory>

#include "View.hpp"
#include "StreamView.hpp"

#if WITH_CUDA_VIDEO_DECODER
#include <cudadecoder/VideoGL.hpp>
#endif


namespace rvs {
	enum class LoadOption {
		at_start,
		blocks_n_views,
		on_demand
	};

	class ViewManager {
	public:
		ViewManager(std::vector<Profile> profiles_color, std::vector<Profile> profiles_depth, int number_of_frames, int start_frame, LoadOption option);
		~ViewManager();

		void resetProfiles(std::vector<Profile> profiles_color, std::vector<Profile> profiles_depth);
		std::shared_ptr<InputView> get_view(size_t idx, size_t frame);
		void set_numberViews(size_t n);

	private:
		void unloadAll();
		void unloadBlock(size_t start, size_t end);
		void loadBlock(size_t start, size_t end);
		void initProfiles(std::vector<Profile> profiles_color, std::vector<Profile> profiles_depth);

	private:
		//std::vector<Profile> m_profiles_color;
		std::vector<std::string> extensions;
		const LoadOption m_loadOption;
		int m_totalNumberFrames;
		int m_startFrame;
		int m_numberLoadedFrames = 1;
		int m_lastFrameLoaded = -1;
		int m_lastBlockLoaded = -1;
		int m_lastViewLoaded = -1;

		std::vector<std::shared_ptr<StreamView>> m_inputViews;
	};

}

#endif
