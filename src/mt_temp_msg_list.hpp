#ifndef MT_TEMP_MSG_LIST_H
#define MT_TEMP_MSG_LIST_H

#include "mt_midi_msg.hpp"
#include <godot_cpp/classes/node.hpp>

namespace godot {

class MTTempMsgList : public Node {
    GDCLASS(MTTempMsgList, Node)

private:
    List<MTMidiMsg*> msg_list;
    List<MTMidiMsg*>::Element *msg_iter;

protected:
	static void _bind_methods();

public:
    ~MTTempMsgList() { clear(); }
    int count();
    void push_back(MTMidiMsg* msg);

    int find_index(MTMidiMsg *msg);
    MTMidiMsg* get_at(int index);

    void reset_iterator();
    bool iterate_to(MTMidiMsg *msg);
    MTMidiMsg* current_msg();
    MTMidiMsg* next();
    void clear() { msg_list.clear(); }
};

}
#endif
