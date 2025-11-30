#ifndef MT_MIDI_SEQUENCER_HPP
#define MT_MIDI_SEQUENCER_HPP

#include <atomic>
#include <thread>
#include <chrono>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include "mt_midi_file.hpp"
#include "mt_temp_msg_list.hpp"
#include "mt_fluid_synth_node.hpp"
#include "RtMidi.h"

namespace godot {

class MTMidiSequencer : public Node {
	GDCLASS(MTMidiSequencer, Node)

private:
	MTMidiFile *current_file = nullptr;
	MTTempMsgList *msg_play_list = nullptr;
	double usecs_per_tick = 500000.0 / 96.0;
	double file_resolution = 96.0;
	double current_fractional_tick = 0.0;
	uint64_t pause_tick = 0;
	uint64_t previous_time = 0;
	std::thread *current_thread = nullptr;
	static const uint64_t MSG_BUFFER_SIZE = 2048;
	static const uint64_t MSG_BUFFER_INDICES = 512;
	PackedByteArray msgs_bytes;
	PackedInt32Array indices;
	RtMidiIn *midi_input = nullptr;


protected:
	static void _bind_methods();
	std::atomic_bool execute = false;
	std::atomic_uint64_t current_tick = 0;
	enum ThreadState { ThreadStopped = 0, ThreadPlaying = 1, ThreadEndPlay = 2, ThreadEndOnError = 3 };
	std::atomic<ThreadState> thread_status = ThreadState::ThreadStopped;

public:
	enum State { Stopped = 0, Playing = 1, Paused = 2, StopScheduled = 3, PauseScheduled = 4 };
	std::atomic<State> status;
	MTFluidSynthNode *synth;
	String soundfont_path;
	int64_t soundfont_id;
	bool synthCreated = false;
	uint64_t startTime;
	
	void _ready() override;
	void _process(double delta) override;
	void _exit_tree() override;
	void handle_end_thread();
	bool load_file(String file_path);
	int64_t load_soundfont(String file_path);
	MTTempMsgList *current_file_as_msg_list();
	MTMidiFile *get_current_file();
	uint64_t get_current_tick() { return current_tick; }
	bool get_synth_created() { return synthCreated; }
	int get_status() { return status; }
	void play();
	void stop();
	void pause();
	void panic();
	void reset_play_position();
	void play_thread();
	void clear();
};
}
#endif
