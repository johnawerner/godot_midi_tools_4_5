#include "mt_midi_file.hpp"
#include <godot_cpp/core/error_macros.hpp>
#include <godot_cpp/core/memory.hpp>

using namespace godot;

void MTMidiFile::_bind_methods() {
	ClassDB::bind_method(D_METHOD("read_file", "file_path"), &MTMidiFile::read_file);
	ClassDB::bind_method(D_METHOD("write_file", "file_path", "overwrite"), &MTMidiFile::write_file);
	ClassDB::bind_method(D_METHOD("update_file_name", "file_path"), &MTMidiFile::update_file_name);
	ClassDB::bind_method(D_METHOD("get_last_error"), &MTMidiFile::get_last_error);
	ClassDB::bind_method(D_METHOD("get_ticks_per_quarter"), &MTMidiFile::get_ticks_per_quarter);
	ClassDB::bind_method(D_METHOD("get_ordered_track_ids"), &MTMidiFile::get_ordered_track_ids);
	ClassDB::bind_method(D_METHOD("set_track_order", "ids"), &MTMidiFile::set_track_order);
	ClassDB::bind_method(D_METHOD("get_track_msgs", "id"), &MTMidiFile::get_track_msgs);
	ClassDB::bind_method(D_METHOD("update_track_meta_data", "id"), &MTMidiFile::update_track_meta_data);
	ClassDB::bind_method(D_METHOD("get_track_type", "id"), &MTMidiFile::get_track_type);
	ClassDB::bind_method(D_METHOD("get_track_notes", "id"), &MTMidiFile::get_track_notes);
	ClassDB::bind_method(D_METHOD("get_track_min_note", "id"), &MTMidiFile::get_track_min_note);
	ClassDB::bind_method(D_METHOD("get_track_max_note", "id"), &MTMidiFile::get_track_max_note);
}

MTMidiFile::MTMidiFile(){}

MTMidiFile::~MTMidiFile()
{
    for (KeyValue<uint32_t, MTMidiTrack*> element : tracks)
    {
        memdelete(element.value);
    }
}

bool MTMidiFile::read_file(String file_path)
{
    bool success = true;
    MTMidiFileStream* fileStream = memnew(MTMidiFileStream());
    last_error = fileStream->open_to_read(file_path);
    if (last_error == Error::OK)
    {
        // Set file name
        update_file_name(file_path);

        if (process_file_header(fileStream))
        {
            ordered_track_ids.clear();
            for (int curTrack = 0; curTrack < track_count && (last_error == Error::OK); ++curTrack)
            {
                MTMidiTrack *track = MTMidiTrack::read_track(fileStream, curTrack, last_error);

                if (last_error == Error::OK)
                {
                    if (track->get_msg_list()->count() > 0)
                    {
                        tracks.insert(curTrack, track);
                        ordered_track_ids.push_back(curTrack);
                    }
                }
                else
                {
                    success = false;
                    WARN_PRINT_ED("Error reading track: " + fileStream->ErrorMsgs[last_error]);
                }
            }
        }
        else
        {
            success = false;
            WARN_PRINT_ED("Error reading file header: " + fileStream->ErrorMsgs[last_error]);
        }

        fileStream->close_file();
    }
    else
    {
        // Error, could not open file
        WARN_PRINT_ED("Could not open file: " + file_path + " : Error - " + fileStream->ErrorMsgs[last_error]);
        success = false;
    }

    memdelete(fileStream);

    return success;
}

bool MTMidiFile::write_file(String file_path, bool overwrite)
{
    bool success = false;

    MTMidiFileStream file_stream;
    last_error = file_stream.open_to_write(file_path, overwrite);
    if (last_error == Error::OK)
    {
        MIDIChunkHeader header(MIDIChunkHeader::HeaderType::File, 6);
        success = header.set_format(file_format) &&
                  header.set_track_count(track_count) &&
                  header.set_division(ticks_per_quarter);

        if (success)
        {
            last_error = file_stream.write_chunk_header(header);
        }

        if (success && (last_error == Error::OK))
        {
            for (int key : ordered_track_ids)
            {
                MTMidiTrack *track = tracks.get(key);
                MIDIChunkHeader track_header(MIDIChunkHeader::HeaderType::Track, track->get_length_in_bytes());

                last_error = file_stream.write_chunk_header(track_header);

                if (last_error == Error::OK)
                {
                    last_error = track->write_events_to_stream(file_stream);
                    success = last_error == Error::OK;
                }

                if (!success)
                {
                    break;
                }
            }
        }

        file_stream.close_file();

        if (success)
        {
            mark_all_tracks_saved();
        }
    }

    if (!success)
    {
        if (last_error == Error::OK)
        {
            WARN_PRINT_ED("Error setting file header data.");
        }
        else
        {
            WARN_PRINT_ED("Error writing file: " + file_stream.ErrorMsgs[last_error]);
        }
    }

    return success;
}

bool MTMidiFile::process_file_header(MTMidiFileStream* fileStream)
{
    bool success = true;
    MIDIChunkHeader* chunkHdr = memnew(MIDIChunkHeader(MIDIChunkHeader::HeaderType::Unknown, 0));
    last_error = fileStream->read_chunk_header(chunkHdr);
    if ((last_error == Error::OK) && (chunkHdr->chunk_type == MIDIChunkHeader::HeaderType::File))
    {
        if (chunkHdr->chunk_length != 6)
        {
            WARN_PRINT_ED("Unexpected file header length: " + chunkHdr->chunk_length);
            success = false;
        }

        if (success)
        {
            track_count = chunkHdr->get_track_count();
            uint16_t format = chunkHdr->get_format();
            uint16_t division = chunkHdr->get_division();

            if ((format != 0) && (format != 1))
            {
                WARN_PRINT_ED("Unexpected file format: " + file_format);
                success = false;
            }

            // Read division type and values
            if (((division >> 8) & 0x80) == 0)
            {
                // Division is Ticks per Quarter Note
                ticks_per_quarter = division;
                // Set tick length to the default tempo 120 bpm
                usecs_per_tick = 500000.0 / ticks_per_quarter;
            }
            else
            {
                // Division is SMPTE time code
                WARN_PRINT_ED("File uses SMPTE time code.");
                smpte_format = (division >> 8) & 0xFF;
                ticks_per_frame = division & 0xFF;
                usecs_per_tick = 1000000.0 / abs(smpte_format) / ticks_per_frame;
            }
        }
    }
    else
    {
        // Error, unrecognized file header
        WARN_PRINT_ED("Error reading MIDI file header: " + fileStream->ErrorMsgs[last_error]);
        success = false;
    }

    memdelete(chunkHdr);
    
    return success;
}

void MTMidiFile::update_file_name(String file_path)
{
    file_path_full = file_path;
    file_name = file_path.get_file();
}

void MTMidiFile::mark_all_tracks_saved()
{
    for (KeyValue<uint32_t, MTMidiTrack*> element : tracks)
    {
        MTMidiTrack* track = element.value;
        track->contains_unsaved_edits = false;
    }
}

MTTempMsgList* MTMidiFile::build_playable_msg_list()
{
    bool success = true;
    MTTempMsgList *msgList = memnew(MTTempMsgList());

    if (tracks.size() > 0)
    {
        float totalMsgCount = 0;
        float processedMsgCount = 0;

        List<MTMidiTrack*> track_list;
        for (KeyValue<uint32_t, MTMidiTrack*> element : tracks)
        {
            MTMidiTrack* track = element.value;
            if (track->get_msg_list()->count() > 0)
            {
                totalMsgCount += track->get_msg_list()->count();
                track->get_msg_list()->reset_iterator();
                track_list.push_back(track);
            }
        }

        while ((processedMsgCount < totalMsgCount) && (track_list.size() > 0))
        {
            ++processedMsgCount;

            uint32_t current_track = 0;
            for (int x = 1; x < track_list.size(); ++x)
            {
                MTMidiMsg* current = track_list.get(current_track)->get_msg_list()->current_msg();
                MTMidiMsg* check = track_list.get(x)->get_msg_list()->current_msg();
                if (check->tick < current->tick)
                {
                    current_track = x;
                }
            }

            MTMidiMsg* currentMsg = track_list.get(current_track)->get_msg_list()->current_msg();
            msgList->push_back(currentMsg);

            if (track_list.get(current_track)->get_msg_list()->next() == nullptr)
            {
                track_list.erase(track_list.get(current_track));

                // Check that the last event in the track was an EndOfTrack event
                if (currentMsg->get_status_byte() == MTMidiMsg::NonChMsgType::Meta)
                {
                    if (currentMsg->get_meta_msg_type() != MTMidiMsg::MetaMsgType::EndOfTrack)
                    {
                        WARN_PRINT_ED("Track ended with Meta event that was not EndOfTrack: Type: " + currentMsg->get_meta_msg_type());
                        success = false;
                    }
                }
                else
                {
                    WARN_PRINT_ED("Track ended without Meta EndOfTrack event - Last event type: " + currentMsg->get_status_byte());
                    success = false;
                }
            }
        }
    }
    else
    {
        success = false;
        WARN_PRINT_ED("No tracks in file");
    }

    if (!success)
    {
        memdelete(msgList);
        msgList = nullptr;
    }

    return msgList;
}

void MTMidiFile::set_track_order(PackedInt32Array ids)
{
    if (ids.size() == ordered_track_ids.size())
    {
        bool has_all_ids = true;
        for (u_int32_t id : ids)
        {
            if (!tracks.has(id))
            {
                has_all_ids = false;
                break;
            }
        }

        if (has_all_ids)
        {
            ordered_track_ids.clear();
            for (u_int32_t id : ids)
            {
                ordered_track_ids.push_back(id);
            }
        }
    }
}

MTTempMsgList* MTMidiFile::get_track_msgs(int id)
{
    if (tracks.has(id))
    {
        MTMidiTrack* track = tracks.get(id);
        if ((track->get_msg_list() != nullptr) && (track->get_msg_list()->count() > 0))
        {
            return track->get_temp_msg_list();
        }
    }
    return nullptr;
}

void MTMidiFile::update_track_meta_data(int id)
{
    if (tracks.has(id))
    {
        tracks.get(id)->update_meta_data();
    }
}

int MTMidiFile::get_track_type(int id)
{
    if (tracks.has(id))
    {
        return tracks.get(id)->track_type;
    }
    return -1;
}

PackedByteArray MTMidiFile::get_track_notes(int id)
{
    if (tracks.has(id))
    {
        return tracks.get(id)->get_note_values();
    }
    PackedByteArray vals;
    return vals;
}

int MTMidiFile::get_track_min_note(int id)
{
    if (tracks.has(id))
    {
        return tracks.get(id)->min_note_value;
    }
    return 128;
}

int MTMidiFile::get_track_max_note(int id)
{
    if (tracks.has(id))
    {
        return tracks.get(id)->max_note_value;
    }
    return -1;
}
