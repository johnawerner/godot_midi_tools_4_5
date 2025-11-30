#include "mt_temp_msg_list.hpp"

using namespace godot;

void MTTempMsgList::_bind_methods()
{
	ClassDB::bind_method(D_METHOD("count"), &MTTempMsgList::count);
	ClassDB::bind_method(D_METHOD("reset_iterator"), &MTTempMsgList::reset_iterator);
	ClassDB::bind_method(D_METHOD("current_msg"), &MTTempMsgList::current_msg);
	ClassDB::bind_method(D_METHOD("next"), &MTTempMsgList::next);
	ClassDB::bind_method(D_METHOD("clear"), &MTTempMsgList::clear);
}

/// @brief Returns the message count
/// @return int, message count
int MTTempMsgList::count() { return msg_list.size(); }

/// @brief Appends a message to the list
/// Adds a MTMidiMsg at the end of the internal list
/// A protected method only useable by the MTMidiTrack friend class
/// @param msg Pointer to MTMidiMsg to add
void MTTempMsgList::push_back(MTMidiMsg* msg){
	msg_list.push_back(msg);
}

/// @brief Returns the zero-based index of the given message
/// @param msg Pointer to MTMidiMsg to find
/// @return int, index of MTMidiMsg pointer if found, else -1
int MTTempMsgList::find_index(MTMidiMsg *msg){

	List<MTMidiMsg*>::Element *tmp_iter = msg_list.front();
	int counter = 0;
	while((tmp_iter != nullptr) && !msg->is_same(*tmp_iter->get()))
	{
		++tmp_iter;
		++counter;
	}

	if (tmp_iter == nullptr)
	{
		return -1;
	}

	return counter;
}

/// @brief Returns the message at the given zero-based index
/// @param index int, zero-based index of desired message
/// @return Pointer to MTMidiMsg if index in bounds, else a nullptr
MTMidiMsg* MTTempMsgList::get_at(int index){
	if ((index >= 0) && (index < msg_list.size()))
	{
		return msg_list.get(index);
	}
	return nullptr;
}

/// @brief Resets the internal iterator to the beginning of the list
void MTTempMsgList::reset_iterator()
{
	msg_iter = msg_list.front();
}

/// @brief Places the internal iterator at the given message
/// If the list contains the given message, the iterator will be
/// placed at the position of the message.
/// If the message is not found in the list, the iterator is unchanged.
/// @param msg Pointer to MTMidiMsg to find
/// @return True if the message was found and the iterator set
bool MTTempMsgList::iterate_to(MTMidiMsg *msg)
{
	List<MTMidiMsg*>::Element *tmp_iter = msg_list.front();
	while((tmp_iter != nullptr) && !msg->is_same(*tmp_iter->get()))
	{
		++tmp_iter;
	}

	if (tmp_iter != nullptr)
	{
		msg_iter = tmp_iter;
		return true;
	}
	return false;
}

/// @brief Returns the message at the current position of the internal iterator
/// @return Pointer to MTMidiMsg if the iterator is valid, else a nullptr
MTMidiMsg* MTTempMsgList::current_msg(){
	if (msg_iter != nullptr)
	{
		return msg_iter->get();
	}
	return nullptr;
}

/// @brief Advances the internal iterator and returns the message
/// @return Pointer to MTMidiMsg if the iterator is valid, else a nullptr
MTMidiMsg* MTTempMsgList::next(){
	if (msg_iter != nullptr)
	{
		msg_iter = msg_iter->next();
		if (msg_iter != nullptr)
		{
			return msg_iter->get();
		}
	}
	return nullptr;
}
