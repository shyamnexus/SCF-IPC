#pragma once

namespace rs_dash
{
	void register_playback_video_service(bool is_internal, bool is_auth = true);
	void register_playback_audio_service(bool is_internal, bool is_auth = true);
	void register_playback_service(bool is_internal, bool is_auth = true);
}

