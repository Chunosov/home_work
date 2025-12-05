#include <iostream>
#include <mutex>

using namespace std;

class InputBuffer
{
public:    
    InputBuffer(size_t buf_size) : _buf_size(buf_size)
    {
        _buf = new char[_buf_size];
    }

    ~InputBuffer()
    {
        delete[] _buf;
    }

    /// <summary>
    /// This is method to be asynchronously called by a data producer
    /// for putting new data to the buffer.
    /// </summary>
    /// <param name="buf">A new piece of data to be put</param>
    /// <param name="size">A number of bytes in the put data</param>
    /// <returns>Returns true if successfully written, false if buffer is overflown</returns>
    bool write(const char *in_buf, size_t in_size)
    {
        // We only need to lock for a little time for checking if there is available block to write.
        // Readable and writeable memory blocks are never intersect, so no need to lock for reading.
        {
            lock_guard<mutex> locker(_locker);

            if (in_size > available_write_size())
            {
                // Alternatively we could implement a more complex solution
                // to block the producer until the required space gets available.
                // This is how the terminal input buffer works, for example.
                return false;
            }
        }

        auto size_to_end = _buf_size - _write_pos;
        if (size_to_end == 0)
        {
            _write_pos = 0;
            size_to_end = _buf_size;
        }
        if (size_to_end >= in_size)
        {
            memcpy(_buf + _write_pos, in_buf, in_size);
            _write_pos += in_size;
        }
        else
        {
            memcpy(_buf + _write_pos, in_buf, size_to_end);
            memcpy(_buf, in_buf + size_to_end, in_size - size_to_end);
            _write_pos = in_size - size_to_end;
        }
        return true;
    }

    /// <summary>
    /// This method is synchrounously called by a data consumer 
    /// for extracting available data from the bufer.
    /// </summary>
    /// <param name="out_buf">Target buffer to be filled</param>
    /// <param name="out_size">Target buffer size</param>
    /// <returns>A number of actually read bytes</returns>
    int read(char *out_buf, size_t out_size)
    {
        auto read_size = 0;

        // We only need to lock for a little time for checking if there is something available to read.
        // Readable and writeable memory blocks are never intersect, so no need to lock for reading.
        {
            lock_guard<mutex> locker(_locker);

            read_size = min(out_size, available_read_size());
            if (read_size == 0)
                return 0;
        }

        auto old_read_pos = _read_pos;

        auto size_to_end = _buf_size - _read_pos;
        if (size_to_end == 0)
        {
            _read_pos = 0;
            size_to_end = _buf_size;
        }
        if (size_to_end >= read_size)
        {
            memcpy(out_buf, _buf + _read_pos, read_size);
            _read_pos += read_size;
        }
        else
        {
            memcpy(out_buf, _buf + _read_pos, size_to_end);
            memcpy(out_buf + size_to_end, _buf, read_size - size_to_end);
            _read_pos = read_size - size_to_end;
        }

        return read_size;
    }

    const char* raw_buf() const { return _buf; }

    void print_state() const
    {
        cout
            << "_buf=" << string(_buf, _buf_size)
            << "|_write_pos=" << _write_pos
            << "|_read_pos=" << _read_pos
            << "|available_write_size=" << available_write_size()
            << "|available_read_size=" << available_read_size()
            << endl;
    }

private:
    // Use character array for this example
    // to be able to easy interpret it as a pieces of string
    // which is useful for testing and demos.
    char *_buf;
    size_t _buf_size;
    size_t _write_pos = 0;
    size_t _read_pos = 0;
    mutex _locker;

    size_t available_write_size() const
    {
        if (_write_pos < _read_pos)
            return _read_pos - _write_pos;
        return _buf_size - _write_pos + _read_pos;
    }

    size_t available_read_size() const
    {
        if (_write_pos < _read_pos)
            return _buf_size - _read_pos + _write_pos;
        return _write_pos - _read_pos;
    }
};

// One-liner test framework
#define TEST_BEG(name) static void name() { cout << "TEST: " << #name << endl; 
#define TEST_END cout << "PASS" << endl; }
#define ASSERT_EQ(expected, statement) { \
    auto v = (statement); \
    if (v != (expected)) { \
        cout << "FAILED at " << __LINE__ << ": " << #statement << " expected to be " << #expected << " but actually is " << v << endl; \
        return; \
    }}

TEST_BEG(test_simple_write_and_read)
    InputBuffer b(10);
    ASSERT_EQ(true, b.write("hello", 5));
    char out[10];
    ASSERT_EQ(5, b.read(out, 10));
    ASSERT_EQ(0, strncmp(out, "hello", 5));
TEST_END

TEST_BEG(test_write_and_partial_read)
    InputBuffer b(10);
    ASSERT_EQ(true, b.write("helloworld", 10));
    char out[5];
    ASSERT_EQ(5, b.read(out, 5));
    ASSERT_EQ(0, strncmp(out, "hello", 5));
    ASSERT_EQ(5, b.read(out, 5));
    ASSERT_EQ(0, strncmp(out, "world", 5));
    TEST_END

TEST_BEG(test_write_with_overflow)
    InputBuffer b(10);
    ASSERT_EQ(true, b.write("hello", 5));
    ASSERT_EQ(true, b.write("world", 5));
    ASSERT_EQ(false, b.write("!", 1));
TEST_END

TEST_BEG(test_write_and_read_with_wrapping)
    InputBuffer b(10);
    char out[4];
    ASSERT_EQ(true, b.write("hello", 5));
    ASSERT_EQ(true, b.write("world", 5));

    ASSERT_EQ(4, b.read(out, 4));
    ASSERT_EQ(0, strncmp(out, "hell", 4));
    //b.print_state();

    ASSERT_EQ(true, b.write("!", 1));
    ASSERT_EQ(0, strncmp("!elloworld", b.raw_buf(), 10));
    //b.print_state();

    ASSERT_EQ(4, b.read(out, 4));
    ASSERT_EQ(0, strncmp(out, "owor", 4));
    //b.print_state();

    ASSERT_EQ(3, b.read(out, 4));
    ASSERT_EQ(0, strncmp(out, "ld!", 3));
    //b.print_state();
TEST_END

int main()
{
    test_simple_write_and_read();
    test_write_and_partial_read();
    test_write_with_overflow();
    test_write_and_read_with_wrapping();
}
