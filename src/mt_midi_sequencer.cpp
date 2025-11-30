#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/time.hpp>
#include "mt_midi_sequencer.hpp"

using namespace godot;

void MTMidiSequencer::_bind_methods()
{
    ADD_SIGNAL(MethodInfo("end_play_event"));
	ClassDB::bind_method(D_METHOD("load_file", "file_path"), &MTMidiSequencer::load_file);
	ClassDB::bind_method(D_METHOD("get_current_file"), &MTMidiSequencer::get_current_file);
	ClassDB::bind_method(D_METHOD("current_file_as_msg_list"), &MTMidiSequencer::current_file_as_msg_list);
	ClassDB::bind_method(D_METHOD("load_soundfont", "file_path"), &MTMidiSequencer::load_soundfont);
	ClassDB::bind_method(D_METHOD("play"), &MTMidiSequencer::play);
	ClassDB::bind_method(D_METHOD("stop"), &MTMidiSequencer::stop);
	ClassDB::bind_method(D_METHOD("pause"), &MTMidiSequencer::pause);
	ClassDB::bind_method(D_METHOD("panic"), &MTMidiSequencer::panic);
	ClassDB::bind_method(D_METHOD("reset_play_position"), &MTMidiSequencer::reset_play_position);
	ClassDB::bind_method(D_METHOD("get_current_tick"), &MTMidiSequencer::get_current_tick);
	ClassDB::bind_method(D_METHOD("get_synth_created"), &MTMidiSequencer::get_synth_created);
	ClassDB::bind_method(D_METHOD("get_status"), &MTMidiSequencer::get_status);
}


void MTMidiSequencer::_ready()
{
	status = Stopped;
	thread_status = ThreadStopped;
	msgs_bytes.resize(MSG_BUFFER_SIZE);
	indices.resize(MSG_BUFFER_INDICES);
	synth = memnew(MTFluidSynthNode);
	synth->settings_create();
	/*if ((soundfont_path.length() > 0) && FileAccess::file_exists(soundfont_path))
	{
		if (OS::get_singleton()->get_name() == "Windows")
		{
			synth->settings_change_int("audio.period-size", 64);
			synth->settings_change_int("audio.periods", 16);
		}
		soundfont_id = synth->synth_create(soundfont_path, false);
		if (soundfont_id > -1)
		{
			synthCreated = true;
		}
	}*/
}


void MTMidiSequencer::_process(double delta)
{
	if (thread_status >= ThreadEndPlay)
	{
		handle_end_thread();
		switch (status)
		{
			case PauseScheduled:
				status = Paused;
				break;
			default:
				status = Stopped;
				break;
		}
		thread_status = ThreadStopped;
		emit_signal("end_play_event");
	}
}


void MTMidiSequencer::_exit_tree()
{
	if (msg_play_list != nullptr)
	{
		memdelete(msg_play_list);
		msg_play_list = nullptr;
	}

	if (current_file != nullptr)
	{
		memdelete(current_file);
		current_file = nullptr;
	}

	if (synth != nullptr)
	{
		synth->synth_delete();
		memdelete(synth);
		synth = nullptr;
	}
}


void MTMidiSequencer::handle_end_thread()
{
	if (current_thread != nullptr)
	{
		current_thread->join();
		memdelete(current_thread);
		current_thread = nullptr;
	}
}


void MTMidiSequencer::clear()
{
	if (msg_play_list != nullptr)
	{
		memdelete(msg_play_list);
		msg_play_list = nullptr;
	}

	if (current_file != nullptr)
	{
		memdelete(current_file);
		current_file = nullptr;
	}
}

bool MTMidiSequencer::load_file(String file_path)
{
	bool success = false;
	clear();
	current_file = memnew(MTMidiFile);
	if (current_file->read_file(file_path))
	{
		file_resolution = current_file->ticks_per_quarter;
		usecs_per_tick = current_file->usecs_per_tick;
		if (msg_play_list != nullptr)
		{
			memdelete(msg_play_list);
		}
		msg_play_list = current_file->build_playable_msg_list();
		if (msg_play_list->count() > 0)
		{
			success = true;
		}
	}

	return success;
}


MTMidiFile *MTMidiSequencer::get_current_file()
{
	return current_file;
}


MTTempMsgList *MTMidiSequencer::current_file_as_msg_list()
{
	if (current_file != nullptr)
	{
		return current_file->build_playable_msg_list();
	}
	return nullptr;
}


int64_t MTMidiSequencer::load_soundfont(String file_path)
{ 
	if (FileAccess::file_exists(file_path))
	{
		soundfont_path = file_path;
		if (synthCreated)
		{
			if (soundfont_id > -1)				
			{
				synth->synth_soundfont_unload(soundfont_id);
				soundfont_id = synth->synth_soundfont_load(soundfont_path, true);
			}
		}
		else
		{
			if (OS::get_singleton()->get_name() == "Windows")
			{
				synth->settings_change_int("audio.period-size", 64);
				synth->settings_change_int("audio.periods", 16);
			}
			soundfont_id = synth->synth_create(soundfont_path, false);
			synthCreated = soundfont_id > -1;
		}
		if (soundfont_id > -1)
		{
			return soundfont_id;
		}
	}

	return -1;
}


void MTMidiSequencer::play()
{
	if ((current_thread == nullptr) && (thread_status == ThreadStopped) && (msg_play_list != nullptr))
	{
		execute = true;
		if ((status == Paused) && (msg_play_list->count() > 0))
		{
			current_tick = pause_tick;
			reset_play_position();
		}
		else
		{
			current_tick = 0;
			msg_play_list->reset_iterator();
		}

		current_thread = memnew(std::thread(&MTMidiSequencer::play_thread, this));
		status = Playing;
	}
}


void MTMidiSequencer::stop()
{
	if (thread_status == ThreadPlaying)
	{
		execute = false;
		status = StopScheduled;
	}
}


void MTMidiSequencer::pause()
{
	if (thread_status == ThreadPlaying)
	{
		pause_tick = current_tick;
		execute = false;
		status = PauseScheduled;
	}
}


void MTMidiSequencer::panic()
{
	if (synth != nullptr)
	{
		synth->synth_system_reset();

		if (thread_status == ThreadPlaying)
		{
			execute = false;
		}
		status = StopScheduled;
	}
}


void MTMidiSequencer::reset_play_position()
{
	if ((msg_play_list == nullptr) || (msg_play_list->count() < 1))
	{
		return;
	}

	int index = 0;
	int msgCount = 0;
	int playOffset = 0;
	msg_play_list->reset_iterator();
	while ((msg_play_list->current_msg() != nullptr) && (msg_play_list->current_msg()->tick < current_tick))
	{
		MTMidiMsg *msg = msg_play_list->current_msg();
		switch (msg->get_channel_msg_type())
		{
			case MTMidiMsg::ChannelMsgType::ProgramChange:
			case MTMidiMsg::ChannelMsgType::ControlChange:
				if ((msgCount >= MSG_BUFFER_INDICES) || (playOffset + msg->get_msg_as_bytes().size() >= MSG_BUFFER_SIZE))
				{
					synth->synth_play_messages(msgCount, indices, msgs_bytes);
					msgCount = 0;
					playOffset = 0;
				}
				indices[msgCount] = playOffset;
				for (u_int8_t b : msg->get_msg_as_bytes())
				{
					msgs_bytes[playOffset++] = b;
				}
				++msgCount;
				break;
			case MTMidiMsg::ChannelMsgType::NonChannel:
				if ((msg->get_status_byte() == MTMidiMsg::NonChMsgType::Meta) &&
					(msg->get_meta_msg_type() == MTMidiMsg::MetaMsgType::SetTempo))
				{
					usecs_per_tick = msg->read_tempo() / file_resolution;
				}
				break;
		}
		index++;
		msg_play_list->next();
	}

	if (msgCount > 0)
	{
		synth->synth_play_messages(msgCount, indices, msgs_bytes);
	}
}


void MTMidiSequencer::play_thread()
{
	if ((msg_play_list != nullptr) && (msg_play_list->current_msg() != nullptr))
	{
		int msgCount = 0;
		int curIndex = 0;
		double tick_fractional = current_tick;
		previous_time = Time::get_singleton()->get_ticks_usec();
		startTime = previous_time;
		thread_status = ThreadPlaying;
		while (execute)
		{
			ulong currentTime = Time::get_singleton()->get_ticks_usec();
			tick_fractional += (currentTime - previous_time) / usecs_per_tick;
			current_tick = tick_fractional;
			previous_time = currentTime;
			
			msgCount = 0;
			curIndex = 0;
			while (execute && (msg_play_list->current_msg()->tick <= current_tick))
			{
				MTMidiMsg *msg = msg_play_list->current_msg();
				if (msg->get_status_byte() == MTMidiMsg::NonChMsgType::Meta)
				{
					if (msg->get_meta_msg_type() == MTMidiMsg::MetaMsgType::SetTempo)
					{
						usecs_per_tick = msg->read_tempo() / file_resolution;
					}
				}
				else
				{
					if (msg->get_msg_as_bytes().size() > MSG_BUFFER_SIZE)
					{
						WARN_PRINT_ED("MTMidiSequencer - Message buffer overrun on a single message - Skipping message");
					}
					else
					{
						if ((msgCount >= MSG_BUFFER_INDICES) || (curIndex + msg->get_msg_as_bytes().size() >= MSG_BUFFER_SIZE))
						{
							WARN_PRINT_ED("MTMidiSequencer - Message buffer overrun handled");
							synth->synth_play_messages(msgCount, indices, msgs_bytes);
							msgCount = 0;
							curIndex = 0;
						}
						indices[msgCount] = curIndex;
						for (u_int8_t b : msg->get_msg_as_bytes())
						{
							msgs_bytes[curIndex++] = b;
						}
						++msgCount;
					}
				}

				if (msg_play_list->next() == nullptr)
				{
					execute = false;
				}
			}

			if (msgCount > 0)
			{
				synth->synth_play_messages( msgCount, indices, msgs_bytes );
			}

			std::this_thread::sleep_for(std::chrono::milliseconds(2));
		}
	}
	synth->synth_system_reset();
	thread_status = ThreadEndPlay;
}
