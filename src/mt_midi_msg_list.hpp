#ifndef MT_MIDI_MSG_LIST_H
#define MT_MIDI_MSG_LIST_H

#include "mt_midi_msg.hpp"
#include <godot_cpp/classes/node.hpp>

namespace godot {

class MTMidiMsgList {

private:
    List<MTMidiMsg*> msg_list;
    List<MTMidiMsg*>::Element *msg_iter;

protected:
    void insert_before_equal_tick(MTMidiMsg* msg);
    void insert_after_equal_tick(MTMidiMsg* msg);
    MTMidiMsg* remove(MTMidiMsg* msg);
    MTMidiMsg* remove_at(int index);

public:
    ~MTMidiMsgList();
    int count();
    void push_back(MTMidiMsg* msg);

    int find_index(MTMidiMsg *msg);
    MTMidiMsg* get_at(int index);

    void reset_iterator();
    bool iterate_to(MTMidiMsg *msg);
    MTMidiMsg* current_msg();
    MTMidiMsg* next();
};

}
#endif
