**Itch stat**:

In the class (Itch_Stat_JSON):
- using unsigned int for total_messages since value can be pretty high and min 4 bytes is required
- using std::array with capacity = 6 and each index storing a uint8_t element for timestamps since in NASDAQ ITCH, they require 6 bytes and timestamp value = nanoseconds since midnight
- first opening the binary file and getting the file descriptor and using that descriptor to mmap the binary file
- since every message is preceded by a 2-byte big-endian length, extracting the first 2 bytes of every message and converting / decoding it to little endian format. If the 
little endian format length matches with that of any message type (stored in the unordered_set), then the message is valid. Else, its an anomaly and anomaly count is incremented by 1
- for storing the frequency of each acceptable message type, using a fixed_size array (26) and mapping each index to the character number in English (like A = 0, B = 1 and so on.. )
The following character codes represent unacceptable message_types:'G', 'M', 'T' and 'Z' - so, in the array, initializing their value with a sentinel = -1 and the remaining indexes are initialized to 0 
 
- if the length of the message is valid, we would have to check whether this particular message type exists in the array (condition: the message's first byte character mapped index in the array should be >= 0). 
If it does, increment the value of that particular index. Else, increment the anomaly count, total message count, total bytes etc. and move to the next message's length.

- fixed the timestamps issue in ITCH Stat JSON - in all message types, the fourth element in message body is timestamp. Timstamp is encoded in Big-endian format and each timestamp consumes 6 bytes. The bytes are 
stored in a fixed size array inside the class by member variables as uint8_t types. Once the bytes are selected, they are sent to the decode_big_endian_message_timestamp function which reconstructs a 48-bit timstamp 
as a uint64_t value and returns it. There is no need to mask the upper bits exclusively since the function constructs the correct numerical value from big-endian bytes. The compiler and platform handle its in-memory 
representation. Using the biggest and smallest possible sentinel values for the first and last timestamps respectively to help with the comparison and at the end of the loop, passing the uint64_t values of first and 
last timestamps to the JSON conversion function before its printed to the screen

- Total messages number is significantly higher than what the individual message types sum up to since there are multiple unacceptable messages 
with varying lengths which have not been considered into the calculation


**Itch filter**:

Implementation: Using a std::map<uint64_t, uint16_t> to store the symbols given in the universe with their respective stock locate codes derived dynamically from the Stock Directory messages. Since codes are in Stock directory messages ('R') - so, picking up the stock directory 
messages after parsing and checking the value stored in the 'Stock' field against the map's keys -> if the value is also present in the universe set, its a match. In case of a match, we can get the stock locate of the matched 
message and store it as the particular key's value in the map. Since this is a **low-latency application where speed and performance are of paramount importance** - we are using uint64_t to store the key in the map instead of a string or a character array as in that case, it would 
involve a **complete comparison into every single character present taking the time complexity to O(m+n)** instead of a single instruction. 

The pointer arithmetic involved in the parsing of the mapped unfiltered binary file works perfectly right now

**Unmapping the mapped unfiltered file using the munmap system call is remaining** to be implemented. Currently, there is still memory leaking (fixed - now munmap syscall is added to the class destructor)

While parsing the unfiltered binary file for relevant data and writing it to the filtered one, the write operation was enclosed in a loop which caused the writes to be repeated continuously and corrupted the data
inside the filtered file. Removed the loop entirely inside the write function and the writes are no longer repeated now. 
The as_bytes() helper was unnecessary while writing since message_start was already in raw byte format (represented in char*) and the function had a bug which prevented it from compiling non-char types (c++ doesn't allow
static_cast to convert between unrelated pointer types like uint16_t* to char*)

Why message_start was already in raw byte format:
in C++, char = 1 byte and is the standard type used to represent raw memory / bytes. When we open a file in binary mode and pass message_start(char*) to ofs.write(), c++ writes the exact raw bytes from memory directly to the disk
without any text formatting or translation. Calling as_bytes() on the char turned a char back to a char*  

To ensure your process's RssAnon (Resident Set Size for anonymous memory, such as heap and stack allocations) in /proc/self/status stays ≤ 2 GiB (2,097,152 kB) at exit, we can use:
systemd-run --user --scope -p MemoryMax=2G -p MemorySwapMax=0 ./your_program command from the terminal

REQ-08 and 09 are not entirely done at this moment