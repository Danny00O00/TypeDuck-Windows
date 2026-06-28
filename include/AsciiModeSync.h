#pragma once

#include <mutex>
#include <set>
#include <vector>

namespace weasel {

class AsciiModeSync {
public:
	using SessionId = unsigned int;

	bool AddSession(SessionId session_id)
	{
		std::lock_guard<std::mutex> lock(mutex_);
		sessions_.insert(session_id);
		return ascii_mode_;
	}

	void RemoveSession(SessionId session_id)
	{
		std::lock_guard<std::mutex> lock(mutex_);
		sessions_.erase(session_id);
	}

	bool GetMode() const
	{
		std::lock_guard<std::mutex> lock(mutex_);
		return ascii_mode_;
	}

	std::vector<SessionId> SetMode(SessionId source_session, bool ascii_mode)
	{
		std::lock_guard<std::mutex> lock(mutex_);
		if (ascii_mode_ == ascii_mode)
			return {};

		ascii_mode_ = ascii_mode;
		std::vector<SessionId> targets;
		for (SessionId session_id : sessions_) {
			if (session_id != source_session)
				targets.push_back(session_id);
		}
		return targets;
	}

	void Clear()
	{
		std::lock_guard<std::mutex> lock(mutex_);
		sessions_.clear();
	}

private:
	mutable std::mutex mutex_;
	bool ascii_mode_ = false;
	std::set<SessionId> sessions_;
};

}  // namespace weasel
