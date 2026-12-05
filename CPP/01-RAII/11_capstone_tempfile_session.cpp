// [11] CAPSTONE (stage 5): a TempFile owner, and a Session built only from owners. Unassisted; review when done.
//
// PART 1: class TempFile (owns one temporary file: an open fd AND the file on disk)
//   1. TempFile(const char* dir): build the path  <dir>/raii_XXXXXX  and create the file with mkstemp() (it replaces
//      the XXXXXX in place and returns an open fd, or -1 with errno set). On -1, throw std::runtime_error with the
//      directory and strerror(errno). Keep the fd and the final path as members.
//   2. void write(std::string_view s): write() the bytes to the fd; throw std::runtime_error if it fails.
//   3. void close(): close the fd and unlink() the file. Throw std::runtime_error if either fails (this is how a
//      caller finds out about cleanup errors). Calling it twice must be safe: the second call does nothing.
//   4. ~TempFile(): if close() wasn't called, do the same cleanup but NEVER let an exception out.
//   5. const std::string& path() const.
//   6. Not copyable. (Moves are the next topics: leave them out.)
//
// PART 2: class Session (Rule of Zero)
//   Session(std::mutex& m, const char* dir, std::size_t n, char fill) builds three members, in this order:
//     - a std::lock_guard<std::mutex> on m         (held for the Session's whole life)
//     - a TempFile in dir
//     - a Buffer(n, fill)                          (copy your Buffer from 07 into this file, alloc() and all)
//   void save(): writes the Buffer's contents into the TempFile.
//   Session declares NONE of the five special members: no destructor, no copy, no = delete.
//
// TEST HARNESS (yours, in main). Helpers you write:
//   * open_fds(): the number of entries in /proc/self/fd (opendir / readdir / closedir).
//   * exists(path): access(path, F_OK) == 0.
//   * lock_is_free(m): start a std::thread that calls m.try_lock() (unlock if it got it), join, return the result.
//     (Never try_lock a mutex from a thread that might already hold it: that's undefined behaviour.)
//   Print open_fds() at the start and after each case: it must always come back to the starting number.
//   a. Normal: inside a scope, make a Session in "/tmp", save(), and print: the path exists, lock_is_free = 0.
//      After the scope: the path is gone, lock_is_free = 1.
//   b. The Buffer fails: set fail_next_alloc = true, then make a Session. Catch the exception. Print: the lock is
//      free, and no raii_* file was left behind (keep the path somewhere you can check, or list /tmp/raii_*).
//   c. The TempFile fails: dir = "/no/such/dir". Catch and print the message. The lock is free.
//   d. Explicit close: make a TempFile on its own, close() it, then let it go out of scope. Call close() twice in
//      a row as well. Nothing crashes, no error, the file is gone after the first close().
//   e. Leave one line commented out:  Session copy = s;  Uncomment it once, note the compiler error, comment it back.
//
// DONE WHEN
//   * a-e behave as described; the fd count is unchanged at the end; no raii_* files left in /tmp.
//   * Clean under ASan/UBSan, 0 warnings with -Wall -Wextra.
//   * Session still declares none of the five.
//
// PREDICT (before writing main)
//   * In a, list every destructor that runs when the scope ends, in order. What does each one release?
//   * In b, which destructors run, and which don't? Why is the lock released even though Session never finished?
//   * In e, Session has no "= delete" anywhere. Why can't it be copied? What does the error message point at?
//   * What would go wrong if the members were declared in the order Buffer, TempFile, lock_guard instead?
//
// PREDICTION:
//
// ACTUAL:
//
// Build: g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined 11_capstone_tempfile_session.cpp -pthread && ./a.out

#include <filesystem>
#include <iostream>
#include <mutex>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <cstring>
#include <thread>

bool lock_is_free(std::mutex& m) {
    bool got = false;
    std::thread([&] { 
        got = m.try_lock();
        if (got) m.unlock();
    }).join();
    return got;
}

bool exists(const std::string& path) {
    return (::access(path.c_str(), F_OK) == 0);
}

int open_fds() {
    int fdCount = 0;
    std::string dirPath = "/proc/self/fd";
    if(auto dir = ::opendir(dirPath.c_str()); dir != nullptr) {
        errno = 0;
        for(dirent* dirStruct = ::readdir(dir); dirStruct != nullptr; errno = 0, dirStruct = ::readdir(dir)) {
            if(std::strcmp(dirStruct->d_name, ".") != 0 && std::strcmp(dirStruct->d_name, "..") != 0) {
                fdCount++;
            }
        }
        int tempErrno = errno;
        closedir(dir);

        if(tempErrno != 0) {
            throw std::runtime_error(strerror(errno));
        }
    } else {
        throw std::runtime_error(strerror(errno));
    }
    return fdCount;
}

int count_entries(const std::string& dirPath, const std::string& prefix) {
    int fdCount = 0;
    if(auto dir = ::opendir(dirPath.c_str()); dir != nullptr) {
        errno = 0;
        for(dirent* dirStruct = ::readdir(dir); dirStruct != nullptr; errno = 0, dirStruct = ::readdir(dir)) {
            if(std::strncmp(dirStruct->d_name, prefix.data(), prefix.size()) == 0) {
                fdCount++;
            }
        }
        
        closedir(dir);

        if(errno != 0) {
            throw std::runtime_error(strerror(errno));
        }
    } else {
        throw std::runtime_error(strerror(errno));
    }
    return fdCount;
}

bool fail_next_alloc = false;

char* alloc(std::size_t n) {
    if(fail_next_alloc) {
        fail_next_alloc = false;
        throw std::bad_alloc();
    }
    char* ptr = new char[n];
    return ptr;
}

class Buffer {
    private:
        char* head_;
        std::size_t size_;
    public:
        Buffer(std::size_t n, char fill) : head_(alloc(n)), size_(n) {
            for(std::size_t i = 0; i < n; i++){
                head_[i] = fill;
            }
        }

        std::size_t size() const {
            return size_;
        }

        const char& operator[](std::size_t i) const {
            return *(head_ + i);
        }

        char& operator[](std::size_t i) {
            return *(head_ + i);
        }

        const char* data() const {
            return head_;
        }

        Buffer(const Buffer& buf) : head_(alloc(buf.size())), size_(buf.size()) {
            for(std::size_t i = 0; i < buf.size(); i++) {
                head_[i] = buf[i];
            }
        }

        Buffer& operator=(const Buffer& buf) {
            Buffer bufCopy(buf);
            std::swap(bufCopy.head_, head_);
            std::swap(bufCopy.size_, size_);
            return *this;
        }

        void print() const {
            for(std::size_t i = 0; i < size_; i++) {
                std::cout << head_[i];
            }
            std::cout << std::endl;
        }

        ~Buffer() {
            delete[] head_;
        }
};

class TempFile {
    private:
        std::string m_path;
        int m_fileFd;

    public:
        TempFile(const char* dir) : m_path(dir), m_fileFd(-1) {
            m_path.append("/raii_XXXXXX");
            if(m_fileFd = mkstemp(m_path.data()); m_fileFd == -1) {
                throw std::runtime_error(strerror(errno) + std::string(" : ") + m_path);
            }
        }

        TempFile (const TempFile&) = delete;
        TempFile& operator=(const TempFile&) = delete;

        void write(const char* beginPtr, std::size_t size_) {
            const char* currentPtr = beginPtr;
            ssize_t remaining = static_cast<ssize_t>(size_);
            while(remaining > 0) {
                if (ssize_t totalWritten = ::write(m_fileFd, currentPtr, remaining); totalWritten != -1) {
                    remaining -= totalWritten;
                    currentPtr += totalWritten;
                } else {
                    throw std::runtime_error(strerror(errno));
                }
            }
        }

        void close() {
            if(!m_path.empty()) {
                std::string tempPath = m_path;
                m_path = "";
                if(int status = ::unlink(tempPath.c_str()); status == -1) {
                    throw std::runtime_error(strerror(errno));
                }
            }

            if(m_fileFd != -1) {
                int tempFd = m_fileFd;
                m_fileFd = -1;
                if(int status = ::close(tempFd); status == -1) {
                    throw std::runtime_error(strerror(errno));
                }
            }
        }

        const std::string& path() const {
            return m_path;
        }

        ~TempFile() {
            try {
                this->close();
            } catch (const std::exception& ex) {
                std::cerr << ex.what() << std::endl;
            }
        }
};

class Session {
    private:
        std::lock_guard<std::mutex> m_lockVar;
        TempFile m_fileHandle;
        Buffer m_buffer;

    public:
        Session(std::mutex& m, const char* dir, std::size_t n, char fill) : m_lockVar(m), m_fileHandle(dir), m_buffer(n, fill) {}

        void save() {
            m_fileHandle.write(m_buffer.data(), m_buffer.size());
        }

        const std::string& filePath() const {
            return m_fileHandle.path();
        }
};

// TEST HARNESS (yours, in main). Helpers you write:
//   * open_fds(): the number of entries in /proc/self/fd (opendir / readdir / closedir).
//   * exists(path): access(path, F_OK) == 0.
//   * lock_is_free(m): start a std::thread that calls m.try_lock() (unlock if it got it), join, return the result.
//     (Never try_lock a mutex from a thread that might already hold it: that's undefined behaviour.)
//   Print open_fds() at the start and after each case: it must always come back to the starting number.
//   a. Normal: inside a scope, make a Session in "/tmp", save(), and print: the path exists, lock_is_free = 0.
//      After the scope: the path is gone, lock_is_free = 1.
//   b. The Buffer fails: set fail_next_alloc = true, then make a Session. Catch the exception. Print: the lock is
//      free, and no raii_* file was left behind (keep the path somewhere you can check, or list /tmp/raii_*).
//   c. The TempFile fails: dir = "/no/such/dir". Catch and print the message. The lock is free.
//   d. Explicit close: make a TempFile on its own, close() it, then let it go out of scope. Call close() twice in
//      a row as well. Nothing crashes, no error, the file is gone after the first close().
//   e. Leave one line commented out:  Session copy = s;  Uncomment it once, note the compiler error, comment it back.
//
// DONE WHEN
//   * a-e behave as described; the fd count is unchanged at the end; no raii_* files left in /tmp.
//   * Clean under ASan/UBSan, 0 warnings with -Wall -Wextra.
//   * Session still declares none of the five.

int main() {
    std::mutex lockVar;
    std::string tempPath;
    //   a. Normal: inside a scope, make a Session in "/tmp", save(), and print: the path exists, lock_is_free = 0.
    //      After the scope: the path is gone, lock_is_free = 1.
    std::cout << "Number of Open Fds before Session A scope : " << open_fds() << std::endl;
    {
        Session sessionObj(lockVar, "/tmp", 1010, 'A');
        sessionObj.save();
        tempPath = std::string(sessionObj.filePath());
        std::cout << "File exists during Session A scope : " << exists(tempPath) << std::endl;
        std::cout << "Is Lock free during Session A scope : " << lock_is_free(lockVar) << std::endl;
    }
    std::cout << "Number of Open Fds after Session A scope : " << open_fds() << std::endl;
    std::cout << "File exists after Session A scope : " << exists(tempPath) << std::endl;
    std::cout << "Is Lock free after Session A scope : " << lock_is_free(lockVar) << std::endl;

    //   b. The Buffer fails: set fail_next_alloc = true, then make a Session. Catch the exception. Print: the lock is
    //      free, and no raii_* file was left behind (keep the path somewhere you can check, or list /tmp/raii_*).
    fail_next_alloc = true;
    std::cout << "Number of Open Fds before Session B scope : " << open_fds() << std::endl;
    std::cout << "Number of Open RAII files before Session B scope : " << count_entries("/tmp", "raii") << std::endl;
    try {
        Session sessionObj(lockVar, "/tmp", 1010, 'B');
        sessionObj.save();
        tempPath = std::string(sessionObj.filePath());
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << std::endl;
        std::cout << "Number of Open RAII files after Session B scope : " << count_entries("/tmp", "raii") << std::endl;
        std::cout << "Is Lock free after Session B scope : " << lock_is_free(lockVar) << std::endl;
    }
    std::cout << "Number of Open Fds after Session B scope : " << open_fds() << std::endl;

    //   c. The TempFile fails: dir = "/no/such/dir". Catch and print the message. The lock is free.
    std::cout << "Number of Open Fds before Session C scope : " << open_fds() << std::endl;
    std::cout << "Number of Open RAII files before Session C scope : " << count_entries("/tmp", "raii") << std::endl;
    try {
        Session sessionObj(lockVar, "/no/such/dir", 1010, 'B');
        sessionObj.save();
        tempPath = std::string(sessionObj.filePath());
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << std::endl;
        std::cout << "Number of Open RAII files after Session C scope : " << count_entries("/tmp", "raii") << std::endl;
        std::cout << "Is Lock free after Session C scope : " << lock_is_free(lockVar) << std::endl;
    }
    std::cout << "Number of Open Fds after Session C scope : " << open_fds() << std::endl;

    //   d. Explicit close: make a TempFile on its own, close() it, then let it go out of scope. Call close() twice in
    //      a row as well. Nothing crashes, no error, the file is gone after the first close().
    {
        TempFile tempfileObj("/tmp");
        tempPath = std::string(tempfileObj.path());
        std::cout << "File exists during Session D scope : " << exists(tempPath) << std::endl;
        tempfileObj.close();
        std::cout << "File exists during Session D scope after close : " << exists(tempPath) << std::endl;
        tempfileObj.close();
        tempfileObj.close();
    }

    //   e. Leave one line commented out:  Session copy = s;  Uncomment it once, note the compiler error, comment it back.
    Session sessionObj(lockVar, "/tmp", 1010, 'B');
    // Session copy = sessionObj;
   
    return 0;
}