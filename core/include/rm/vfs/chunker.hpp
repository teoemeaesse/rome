#include "rm/platform/platform.hpp"

namespace rome::core {
    class Chunker final {
        public:
        Chunker();
        ~Chunker() = default;
        Chunker(const Chunker&) = delete;
        Chunker(Chunker&&) noexcept = default;
        Chunker& operator=(const Chunker&) = delete;
        Chunker& operator=(Chunker&&) noexcept = default;

        private:
        class Sector final {
            public:
            Sector();
            ~Sector();
            Sector(const Sector&) = delete;
            Sector(Sector&&) noexcept;
            Sector& operator=(const Sector&) = delete;
            Sector& operator=(Sector&&) noexcept;

            /**
             * @brief Check if this sector is full.
             * @return True if full, false otherwise.
             */
            inline b8 isFull() { return chunks >= CHUNKS_PER_SECTOR; }

            private:
            byte* buffer;  ///< Pointer into the start of the sector.
            u64 chunks;    ///< Total number of chunks in the sector.

            u64 reservedChunks;
            u64 accessibleChunks;
            u64 allocatedChunks;
        };

        std::vector<Sector> sectors;  ///< A list of individual memory sectors.

        static constexpr u64 CHUNK_SIZE = 4 * 1024;                         ///< The size in bytes of each chunk (4 KiB).
        static constexpr u64 SECTOR_SIZE = 1 * 1024 * 1024 * 1024;          ///< The maximum mapped virtual size of each sector (1 GiB).
        static constexpr u64 CHUNKS_PER_SECTOR = SECTOR_SIZE / CHUNK_SIZE;  ///< The maxmimum number of chunks per sector.

        inline static const u64 PAGE_SIZE = Platform::getPageSize();  ///< Virtual page size for the OS.

        STATIC_ASSERT(SECTOR_SIZE % CHUNK_SIZE == 0);
    };
}  // namespace rome::core
