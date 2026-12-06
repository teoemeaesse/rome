#include "rm/prelude.hpp"

namespace rome::core {

    class Stream {
        public:
        Stream();
        virtual ~Stream();
        Stream(const Stream&);
        Stream(Stream&&);
        Stream& operator=(const Stream&);
        Stream& operator=(Stream&&);

        u64 seek(u64 offset);

        // Stream& operator<<(Stream& stream, const char* string) { return *this; }

        private:
        byte* buffer = nullptr;
        u64 offset = 0;
    };
}  // namespace rome::core
