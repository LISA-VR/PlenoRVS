#include <rvslib/ViewManager.hpp>

#if WITH_CUDA_VIDEO_DECODER
#include <cudadecoder/VideoGLFactory.hpp>
#endif

namespace rvs {
	ViewManager::ViewManager(std::vector<Profile> profiles_color, std::vector<Profile> profiles_depth, int number_of_frames, int start_frame, LoadOption option)
		: m_loadOption(option), m_totalNumberFrames(number_of_frames), m_startFrame(start_frame)
	{
		initProfiles(profiles_color, profiles_depth);
	}

	ViewManager::~ViewManager()
	{
		if (m_loadOption == LoadOption::at_start) {
			for (size_t i = 0; i < m_inputViews.size(); ++i) {
				m_inputViews[i]->unloadAll();
			}
		}
	}
	void ViewManager::resetProfiles(std::vector<Profile> profiles_color, std::vector<Profile> profiles_depth) {
		for (size_t i = 0; i < m_inputViews.size(); ++i) {
			m_inputViews[i]->unloadAll();
			m_lastBlockLoaded = -1;
		}
		initProfiles(profiles_color, profiles_depth);
	}
	void ViewManager::initProfiles(std::vector<Profile> profiles_color, std::vector<Profile> profiles_depth) {
		m_inputViews.resize(profiles_color.size());
		extensions.resize(profiles_color.size());

		for (size_t i = 0; i < m_inputViews.size(); ++i) {
			extensions[i] = profiles_color[i].getFileName().substr(profiles_color[i].getFileName().size() - 4, 4);

			if (extensions[i] == ".yuv")
				m_inputViews[i] = std::shared_ptr<VectorInputView>(new VectorInputView(profiles_color[i], profiles_depth[i], m_totalNumberFrames, m_startFrame));
			else if (extensions[i] == ".png" || extensions[i] == ".jpg" || extensions[i] == ".JPG" || extensions[i] == ".HDR" || extensions[i] == ".exr")
				m_inputViews[i] = std::shared_ptr<VectorInputView>(new VectorInputView(profiles_color[i], profiles_depth[i], MIN(i + 1, m_totalNumberFrames)));
#if WITH_CUDA_VIDEO_DECODER
			else if (extensions[i] == ".mp4") {

				/*
				auto cuda_load_options = LoadOptions::LOAD_AT_START;
				if (m_loadOption == LoadOption::blocks_n_views)
					cuda_load_options = LoadOptions::LOAD_BY_BLOCK_OF_N_VIEWS;
				else
					cuda_load_options = LoadOptions::LOAD_ON_DEMAND;
				*/
				m_inputViews[i] = std::shared_ptr<DecoderNvVid>(new DecoderNvVid(profiles_color[i], profiles_depth[i], m_totalNumberFrames));
			}
#endif
			else {
				if (extensions[i] == ".mp4") {
					throw std::runtime_error("RVS ViewManager: You have an mp4 file in the configuration file, but the software was compiled without WITH_CUDA_VIDEO_DECODER.");
				}
				throw std::runtime_error("RVS ViewManager: Unknown file format " + extensions[i] + ".");
			}

			if (m_loadOption == LoadOption::at_start) {
				m_inputViews[i]->loadAll();
			}
		}
	}
	

	std::shared_ptr<InputView> ViewManager::get_view(size_t idx, size_t frame) {
//#if WITH_CUDA_VIDEO_DECODER
//		if (extensions[idx] == ".mp4") // let the decoder handle
//			return m_inputViews[idx]->get(frame);
//#endif
		if (m_loadOption == LoadOption::at_start) {
			return m_inputViews[idx]->get(frame);
		}
		else if (m_loadOption == LoadOption::on_demand) {
			if (m_lastFrameLoaded != frame || m_lastViewLoaded != idx) {
				if (m_lastFrameLoaded > -1 && m_lastViewLoaded > -1) {
					m_inputViews[m_lastViewLoaded]->unload(m_lastFrameLoaded);
				}
				m_inputViews[idx]->load(frame);
				m_lastFrameLoaded = frame;
				m_lastViewLoaded = idx;
			}
			return m_inputViews[idx]->get(frame);

		}
		else { // (m_loadOption == LoadOption::blocks_n_views) {
			if (m_lastBlockLoaded != (int)(frame / m_numberLoadedFrames)) {
				if (m_lastBlockLoaded > -1) {
					unloadBlock(m_lastBlockLoaded * m_numberLoadedFrames, m_startFrame + MIN(m_lastBlockLoaded * m_numberLoadedFrames + m_numberLoadedFrames, m_totalNumberFrames));
				}
				loadBlock((int)(frame / m_numberLoadedFrames) * m_numberLoadedFrames, m_startFrame + MIN((int)(frame / m_numberLoadedFrames) * m_numberLoadedFrames + m_numberLoadedFrames, m_totalNumberFrames));
				m_lastBlockLoaded = (int)(frame / m_numberLoadedFrames);
			}
			return m_inputViews[idx]->get(frame);
		}
	}


	void ViewManager::set_numberViews(size_t n) {
		assert(n > 0);
		m_numberLoadedFrames = n;
	}

	void ViewManager::unloadAll() {
		for (size_t i = 0; i < m_inputViews.size(); ++i) {
			m_inputViews[i]->unloadAll();
		}
	}
	void ViewManager::unloadBlock(size_t start, size_t end) {
		for (size_t i = 0; i < m_inputViews.size(); ++i) {
			m_inputViews[i]->unloadAll(start, end);
		}
	}
	void ViewManager::loadBlock(size_t start, size_t end) {
		for (size_t i = 0; i < m_inputViews.size(); ++i) {
			m_inputViews[i]->loadAll(start, end);
		}
	}
}


