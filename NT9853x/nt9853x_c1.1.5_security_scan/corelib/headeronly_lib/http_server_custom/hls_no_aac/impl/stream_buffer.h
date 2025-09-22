#ifndef __stream_buffer_h__
#define __stream_buffer_h__

#include <vector>

namespace stream_buffer
{
	void init(unsigned long long max_used_mem);


	enum stream_type
	{
		main_stream,
		sub_stream,
		mobile_stream,
		dualtalk_stream,
		mixed_channels_stream,
	};

	struct stream_id
	{
		unsigned int _ch;
		stream_type _type;

		stream_id(unsigned int ch, stream_type type) : _ch(ch), _type(type) {}
		bool operator<(const stream_id& sid) const
		{
			return _ch < sid._ch || (_ch == sid._ch && _type < sid._type);
		}
	};

	typedef struct __stream_writter *stream_writter;

	stream_writter get_stream_writter(const stream_id& sid);

	struct frame_pack
	{
		void *_data;
		size_t _size;

		frame_pack(void *data, size_t size) : _data(data), _size(size) {}
	};

	void write_frame(stream_writter w, const std::vector<frame_pack>& packs);


	typedef struct __preview_reader *preview_reader;

	typedef void (*preview_notify_fun)(void *user_parm);

	struct preview_notify_parm
	{
		preview_notify_fun _notify_fun;
		void *_user_parm;

		preview_notify_parm(preview_notify_fun notify_fun, void *user_parm)
			: _notify_fun(notify_fun), _user_parm(user_parm) {}
	};

	preview_reader start_preview(const stream_id& sid, const preview_notify_parm& notify_parm);

	struct preview_guard
	{
		preview_reader _preview;
		preview_guard(preview_reader pr);
		bool is_overwritten();
		const void *get_frame();
		const void *get_latest_frame();
		~preview_guard();
	};

	void stop_preview(preview_reader& pr);


	typedef struct __record_reader *record_reader;

	record_reader start_record(const stream_id& sid);

	struct record_block
	{
		const void *_data;
		size_t _size;

		const void *const *_iframes;
		size_t _num;
	};

	struct record_guard
	{
		record_reader _record;
		record_guard(record_reader pr);
		bool get_block(record_block& rb, bool switch_to_last_iframe);
		void write_failed();
		~record_guard();
	};

	void stop_record(record_reader& rr);

	void set_pre_record(const stream_id& sid, bool enable);

	struct capture_guard
	{
		void *_stream;
		capture_guard(const stream_id& sid);
		const void *get_frame();
		~capture_guard();
	};
}

#endif // __stream_buffer_h__
