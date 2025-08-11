#ifndef PARSER_H
#define PARSER_H

#include <cstdint>
#include <fstream>


struct metadata {
    uint32_t inodesCount;
    uint32_t blocksCount;
    uint32_t blockSize;
    uint32_t logBlockSize;
    int32_t  fragSize;
    uint32_t blocksPerGroup;
    uint32_t inodesPerGroup;
    uint32_t firstNonReservedInode;
    uint32_t firstDataBlock;
    uint16_t inodeSize;
    uint16_t magic;
};

struct extrapolatedData {
    int imgFD;
    std::ofstream outputData;
    struct metadata md;
};

const off_t  SUPER_BLOCK_OFFSET = 1024;

#define EXIT_PROCESSING_ERROR 2
#define EXIT_BAD_ARGUMENTS 1

// from nongnu.org EXT2 docs
const uint16_t EXT2_S_IFREG = 0x8000;  // regular file
const uint16_t EXT2_S_IFDIR = 0x4000;  // directory
const uint16_t EXT2_S_IFLNK = 0xA000;  // symbolic link

#define TIME_STR_SIZE 100

#endif