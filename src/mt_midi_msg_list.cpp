#include "mt_midi_msg_list.hpp"

using namespace godot;

/// @brief Deletes all MTMidiMsgs
/// Deletes all MTMidiMsgs from memory
/// then clears the List
MTMidiMsgList::~MTMidiMsgList()
{
	for (MTMidiMsg *msg : msg_list)
	{
		memdelete(msg);
	}
	msg_list.clear();
	msg_iter = nullptr;
}

/// @brief Returns the message count
/// @return int, message count
int MTMidiMsgList::count() { return msg_list.size(); }

/// @brief Appends a message to the list
/// Adds a MTMidiMsg at the end of the internal list
/// A protected method only useable by the MTMidiTrack friend class
/// @param msg Pointer to MTMidiMsg to add
void MTMidiMsgList::push_back(MTMidiMsg* msg){
	msg_list.push_back(msg);
}

/// @brief Adds a message in tick order, before any messages with the same tick
/// Adds a message in ascending order, using the MTMidiMsg 'tick' attribute
/// The message is inserted before any messages with the same 'tick' value
/// A protected method only useable by the MTMidiTrack friend class
/// @param msg  Pointer to MTMidiMsg to add
void MTMidiMsgList::insert_before_equal_tick(MTMidiMsg* msg){

	List<MTMidiMsg*>::Element *tmp_iter = msg_list.front();
	while((tmp_iter != nullptr) && (*tmp_iter->get() < *msg))
	{
		++tmp_iter;
	}

	if (tmp_iter == nullptr)
	{
		msg_list.push_back(msg);
	}
	else
	{
		msg_list.insert_before(tmp_iter, msg);
	}
}

/// @brief Adds a message in tick order, after any messages with the same tick
/// Adds a message in ascending order, using the MTMidiMsg 'tick' attribute
/// The message is inserted after any messages with the same 'tick' value
/// A protected method only useable by the MTMidiTrack friend class
/// @param msg  Pointer to MTMidiMsg to add
void MTMidiMsgList::insert_after_equal_tick(MTMidiMsg* msg){

	List<MTMidiMsg*>::Element *tmp_iter = msg_list.front();
	while((tmp_iter != nullptr) && (*tmp_iter->get() <= *msg))
	{
		++tmp_iter;
	}

	if (tmp_iter == nullptr)
	{
		msg_list.push_back(msg);
	}
	else
	{
		msg_list.insert_before(tmp_iter, msg);
	}
}

/// @brief Removes the message
/// Removes the given message, returning a pointer to the message on success
/// A protected method only useable by the MTMidiTrack friend class
/// @param msg Pointer to MTMidiMsg to remove
/// @return Pointer to removed MTMidiMsg on success, else a nullptr
MTMidiMsg* MTMidiMsgList::remove(MTMidiMsg *msg){

	List<MTMidiMsg*>::Element *tmp_iter = msg_list.front();
	while((tmp_iter != nullptr) && !msg->is_same(*tmp_iter->get()))
	{
		++tmp_iter;
	}

	if (tmp_iter == nullptr)
	{
		return nullptr;
	}

	MTMidiMsg *tmp = tmp_iter->get();
	tmp_iter->erase();
	return tmp;
}

/// @brief Returns the zero-based index of the given message
/// @param msg Pointer to MTMidiMsg to find
/// @return int, index of MTMidiMsg pointer if found, else -1
int MTMidiMsgList::find_index(MTMidiMsg *msg){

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
MTMidiMsg* MTMidiMsgList::get_at(int index){
	if ((index >= 0) && (index < msg_list.size()))
	{
		return msg_list.get(index);
	}
	return nullptr;
}

/// @brief Removes the message at the given zero-based index
/// @param index int, zero-based index of message to be removed
/// @return Pointer to MTMidiMsg if index in bounds, else a nullptr
MTMidiMsg* MTMidiMsgList::remove_at(int index){
	if ((index >= 0) && (index < msg_list.size()))
	{
		List<MTMidiMsg*>::Element *tmp_iter = msg_list.front();
		int counter = 0;
		while((tmp_iter != nullptr) && (counter < index))
		{
			++tmp_iter;
			++counter;
		}

		if (tmp_iter == nullptr)
		{
			return nullptr;
		}

		MTMidiMsg *tmp = tmp_iter->get();
		tmp_iter->erase();
		return tmp;
	}
	return nullptr;
}

/// @brief Resets the internal iterator to the beginning of the list
void MTMidiMsgList::reset_iterator()
{
	msg_iter = msg_list.front();
}

/// @brief Places the internal iterator at the given message
/// If the list contains the given message, the iterator will be
/// placed at the position of the message.
/// If the message is not found in the list, the iterator is unchanged.
/// @param msg Pointer to MTMidiMsg to find
/// @return True if the message was found and the iterator set
bool MTMidiMsgList::iterate_to(MTMidiMsg *msg)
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
MTMidiMsg* MTMidiMsgList::current_msg(){
	if (msg_iter != nullptr)
	{
		return msg_iter->get();
	}
	return nullptr;
}

/// @brief Advances the internal iterator and returns the message
/// @return Pointer to MTMidiMsg if the iterator is valid, else a nullptr
MTMidiMsg* MTMidiMsgList::next(){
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
