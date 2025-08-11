#include <unistd.h>
#include <stdio.h>
#include <cstdint>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <iostream>
#include <fstream>
#include <cerrno>
#include <cstring>
#include <memory>
#include <time.h>
// #include <bitset>  // used for testing bitmaps
// #include <vector>
#include <cmath>
#include <string>
#include <algorithm>

#include "ext2_fs.h"
#include "parser.h"

const size_t SUPER_BLOCK_SIZE = sizeof(ext2_super_block);
const size_t GROUP_DESCRIPTOR_SIZE = sizeof(ext2_group_desc);
const size_t INODE_SIZE = sizeof(ext2_inode);
const uint16_t DIR_ENTRY_SIZE = sizeof(ext2_dir_entry);


using std::cout;
using std::cerr;
using std::endl;


long long getFileSize(int fd)
{
    struct stat fileStats;
    if (!fstat(fd, &fileStats))
        return fileStats.st_size;
    else
    {
        cerr << "Error encountered getting .img file size: " << std::strerror(errno) << endl;
        exit(EXIT_PROCESSING_ERROR);
    }
}

void readDirectories(const int& inodeNum, ext2_inode& inode, const extrapolatedData& fsData)
{
    uint32_t* blocks = inode.i_block;
    struct ext2_dir_entry dirEntry;
    uint16_t rec_len;
    uint16_t blockPos;
    auto nameStr = std::make_unique<char[]>(EXT2_NAME_LEN + 1);
    int numBlocks = inode.i_blocks / (2 << fsData.md.logBlockSize);
    // int blockCount = 0;
    // for (int i = 0; i != 12; i++)
    //     cerr << blocks[i] << ",";
    for (auto i = 0; i != std::min(EXT2_NDIR_BLOCKS, numBlocks); i++)
    {
        // this data block has a pointer of 0, continue to next
        if (blocks[i] == 0)
            continue;
        else
        {
            blockPos = 0;
        }
        while(blockPos <= fsData.md.blockSize - 8)
        {
            if (pread(fsData.imgFD, &rec_len, sizeof(uint16_t), (blocks[i] * fsData.md.blockSize) + blockPos + 4) == -1)
            {
                cerr << "Error reading length of directory entry: " << std::strerror(errno) << endl;
                exit(EXIT_PROCESSING_ERROR);
            }
            else if (rec_len < 8 || (rec_len + blockPos) > fsData.md.blockSize)
            {
                cerr << "Length of directory entry for directory block '" << i << "' is incorrect: " << rec_len << endl;
                break;
            }
            // cerr << rec_len << " " << blockPos << " " << i << endl;

            if (pread(fsData.imgFD, &dirEntry, std::min(rec_len, DIR_ENTRY_SIZE), (blocks[i] * fsData.md.blockSize) + blockPos) == -1)
            {
                cerr << "Error reading in directory entry: " << std::strerror(errno) << endl;
                exit(EXIT_PROCESSING_ERROR);
            }
            
            // unused OR name too long for correct struct
            if (dirEntry.inode == 0 || dirEntry.name_len > rec_len - 8)
            {
                blockPos += rec_len;
                if (blockPos % 4)
                    blockPos += 4 - (blockPos % 4);
                continue;
            }


            // 1. DIRENT
            cout << "DIRENT,";
            // 2. parent inode number (decimal) ... the I-node number of the directory that contains this entry
            cout << inodeNum << ",";
            // 3. logical byte offset (decimal) of this entry within the directory
            cout << blockPos << ",";
            // 4. inode number of the referenced file (decimal)
            cout << dirEntry.inode << ",";
            // 5. entry length
            cout << dirEntry.rec_len << ",";
            // 6. name length
            cout << (int) dirEntry.name_len << ",";
            // 7.name (string, surrounded by single-quotes).
            memcpy(nameStr.get(), dirEntry.name, dirEntry.name_len);
            nameStr[dirEntry.name_len] = '\0';
            cout << "'" << nameStr.get() << "'" << endl;


            blockPos += rec_len;
            // realigns to next 4 bytes for odd sized dirs
            if (blockPos % 4)
                blockPos += 4 - (blockPos % 4);
        }
    }
}

void readInodeTable(const int& inodeNum, const uint32_t& inodeTable, const extrapolatedData& fsData)
{
    auto localInodeIndex = (inodeNum - 1) % fsData.md.inodesPerGroup; // from nongnu.org
    struct ext2_inode inode;
    if (pread(fsData.imgFD, &inode, INODE_SIZE, (inodeTable * fsData.md.blockSize) + (localInodeIndex * INODE_SIZE)) == -1)
    {
        cerr << "Error reading Inode table: " << std::strerror(errno) << endl;
        exit(EXIT_PROCESSING_ERROR);
    }

    char fileType;
    if (S_ISDIR(inode.i_mode))
        fileType = 'd';
    else if (S_ISREG(inode.i_mode))
        fileType = 'f';
    else if (S_ISLNK(inode.i_mode))
        fileType = 's';
    else
        fileType = '?';


    if (fileType == 'd')
    {
        readDirectories(inodeNum, inode, fsData);
    }


    const time_t i_atime = inode.i_atime;
    const time_t i_ctime = inode.i_ctime;
    const time_t i_mtime = inode.i_mtime;
    cerr << i_atime << " " << i_ctime << " " << i_mtime << endl;
    auto timeLastAccessed = std::make_unique<struct tm*>(gmtime(&i_atime));
    auto timeLastChanged = std::make_unique<struct tm*>(gmtime(&i_ctime));
    auto timeLastModified = std::make_unique<struct tm*>(gmtime(&i_mtime));

    auto lastAccessedStr = std::make_unique<char[]>(TIME_STR_SIZE);
    auto lastChangedStr = std::make_unique<char[]>(TIME_STR_SIZE);
    auto lastModifiedStr = std::make_unique<char[]>(TIME_STR_SIZE);
    std::string timeFormat = "%D %T";
    
    strftime(lastAccessedStr.get(), TIME_STR_SIZE, timeFormat.c_str(), *timeLastAccessed.get());
    strftime(lastModifiedStr.get(), TIME_STR_SIZE, timeFormat.c_str(), *timeLastModified.get());
    strftime(lastChangedStr.get(), TIME_STR_SIZE, timeFormat.c_str(), *timeLastChanged.get());
    cerr << lastChangedStr.get() << " " << lastAccessedStr.get() << " " << lastModifiedStr.get() << endl;
    // outputs, separated for readability/debugging
    // 1. name
    cout << "INODE,";
    // 2. inode number
    cout << inodeNum << ",";
    // 3. file type ('f' for file, 'd' for directory, 's' for symbolic link, '?" for anything else)
    cout << fileType << ",";
    // 4. mode (low order 12-bits, octal ... suggested format "%o")
    uint16_t lower12Bits = inode.i_mode & 0b111111111111;
    cout << std::oct << lower12Bits << ",";
    // 5. owner (decimal)
    cout << std::dec << inode.i_uid << ",";
    // 6. group (decimal)
    cout << inode.i_gid << ",";
    // 7. link count (decimal)
    cout << inode.i_links_count << ",";
    // 8. time of last I-node change (mm/dd/yy hh:mm:ss, GMT)
    cout << lastChangedStr.get() << ",";
    // 9. modification time (mm/dd/yy hh:mm:ss, GMT)
    cout << lastModifiedStr.get() << ",";
    // 10. time of last access (mm/dd/yy hh:mm:ss, GMT)
    cout << lastAccessedStr.get() << ",";
    // 11. file size (decimal)
    cout << inode.i_size << ",";
    // 12. number of (512 byte) blocks of disk space (decimal) taken up by this file
    cout << inode.i_blocks << ",";
    // 15 fields of block addresses
    if (fileType == 's' && inode.i_size <= 60)
    {
        cout << endl;
        return;
    }
    else
    {
        for (int i = 0; i != EXT2_N_BLOCKS - 1; i++)
        {
            cout << inode.i_block[i] << ",";
        }
        cout << inode.i_block[EXT2_N_BLOCKS - 1] << endl;
        return;
    }
}

void readSuperBlock(extrapolatedData& fsData)
{
    struct ext2_super_block superBlock;
    if (pread(fsData.imgFD, &superBlock, SUPER_BLOCK_SIZE, SUPER_BLOCK_OFFSET) == -1)
    {
        cerr << "Error reading superblock: " << std::strerror(errno) << endl;
        exit(EXIT_PROCESSING_ERROR);
    }
    
    // magic number checking
    if (superBlock.s_magic != EXT2_SUPER_MAGIC)
    {
        cerr << "Error: Magic number '" << superBlock.s_magic << "' of img does not match EXT2_SUPER_MAGIC" << endl;
        exit(EXIT_PROCESSING_ERROR);
    }
    else
    {
        fsData.md.magic = superBlock.s_magic;
    }

    if (superBlock.s_state == EXT2_ERROR_FS)
    {
        cerr << "Error detected in file system state" << endl;
        exit(EXIT_PROCESSING_ERROR);
    }
    
    fsData.md.blocksCount = superBlock.s_blocks_count;
    fsData.md.inodesCount = superBlock.s_inodes_count;
    fsData.md.inodeSize   = superBlock.s_inode_size;
    fsData.md.blocksPerGroup = superBlock.s_blocks_per_group;
    fsData.md.inodesPerGroup = superBlock.s_inodes_per_group;
    fsData.md.firstNonReservedInode = superBlock.s_first_ino;
    fsData.md.logBlockSize = superBlock.s_log_block_size;
    fsData.md.blockSize = EXT2_MIN_BLOCK_SIZE << superBlock.s_log_block_size;
    fsData.md.firstDataBlock = superBlock.s_first_data_block;

    if (superBlock.s_log_frag_size > 0)
        fsData.md.fragSize = EXT2_MIN_BLOCK_SIZE << superBlock.s_log_frag_size;
    else
        fsData.md.fragSize = EXT2_MIN_BLOCK_SIZE >> -superBlock.s_log_frag_size;

    if (fsData.md.fragSize < EXT2_MIN_FRAG_SIZE || fsData.md.fragSize > EXT2_MAX_FRAG_SIZE)
    {
        cerr << "Error: invalid fragment size: " << fsData.md.fragSize << endl;
        exit(EXIT_PROCESSING_ERROR);
    }
    else if (fsData.md.blockSize < EXT2_MIN_BLOCK_SIZE || fsData.md.blockSize > EXT2_MAX_BLOCK_SIZE)
    {
        cerr << "Error: invalid block size: " << fsData.md.blockSize << endl;
        exit(EXIT_PROCESSING_ERROR);
    }
    else if (getFileSize(fsData.imgFD) < (long long) fsData.md.blockSize * fsData.md.blocksCount)
    {
        cerr << "Error: file stats say img file is smaller than block count results" << endl;
        exit(EXIT_PROCESSING_ERROR);
    }

    cout << "SUPERBLOCK," << fsData.md.blocksCount << "," << fsData.md.inodesCount << "," <<
        fsData.md.blockSize << "," << fsData.md.inodeSize << "," << fsData.md.blocksPerGroup <<
        "," << fsData.md.inodesPerGroup << "," << fsData.md.firstNonReservedInode << endl;

    return;
}

void readBitmap(const extrapolatedData& fsData, const uint32_t& bitmapBlock, const int& count, const int& groupNumber, const bool& isInodeBitmap, const uint32_t& inodeTable)
{
    int bitmapSize;
    bitmapSize = ceil((double) (count / 8));
    // cerr << bitmapSize << " " << bitmapBlock << " " << count <<endl;
    auto bitmap = std::make_unique<unsigned char[]>(bitmapSize);
    if (pread(fsData.imgFD, bitmap.get(), bitmapSize, fsData.md.blockSize * bitmapBlock) == -1)
    {
        cerr << "Error reading in bitmap: " << std::strerror(errno) << endl;
        exit(EXIT_PROCESSING_ERROR); 
    }

    // accomodates for multiple groups
    uint32_t blockNumber = 1 + (groupNumber * fsData.md.blocksPerGroup);
    unsigned char workingBit;
    for (auto i = 0; i != bitmapSize; i++)
    {
        for (auto j = 0; j != 8; j++, blockNumber++)
        {
            // if (j == 0)
            //     cerr << std::bitset<8>(bitmap[i]) << endl;
            workingBit = bitmap[i] >> j;
            // inode and block counts per block group are equivalent according to nongnu.org so this works to read them the same way
            if (!(workingBit & 0b1))
            {
                isInodeBitmap ? cout << "IFREE," << blockNumber << endl : cout << "BFREE," << blockNumber << endl;
            }
            else if (isInodeBitmap && (blockNumber == 2 || blockNumber >= fsData.md.firstNonReservedInode))
            {
                if (fsData.md.firstNonReservedInode == 0 && blockNumber < EXT2_GOOD_OLD_FIRST_INO && blockNumber != 2)
                    continue;
                else
                    readInodeTable(blockNumber, inodeTable, fsData);
            }
        }
    }
}

void readGroupDescriptors(const extrapolatedData& fsData)
{
    int groupCount = ceil((double) fsData.md.blocksCount / (double) fsData.md.blocksPerGroup);
    auto groupDescs = std::make_unique<ext2_group_desc[]>(groupCount);

    // group descriptor table starts on first block following superblock, so one past first data block
    if (pread(fsData.imgFD, groupDescs.get(), GROUP_DESCRIPTOR_SIZE * groupCount, (1 + fsData.md.firstDataBlock) * fsData.md.blockSize)  == -1)
    {
        cerr << "Error reading group descriptors: " << std::strerror(errno) << endl;
        exit(EXIT_PROCESSING_ERROR);
    }

    int groupNumber = 0;
    int inodesCount = fsData.md.inodesPerGroup;
    int blocksCount = fsData.md.blocksPerGroup;
    for (auto i = 0; i != groupCount; i++)
    {
        // cerr << groupCount << " " << groupNumber << endl;
        if (groupNumber == groupCount - 1)
        {
            if (fsData.md.blocksCount % fsData.md.blocksPerGroup != 0)
                blocksCount = fsData.md.blocksCount % fsData.md.blocksPerGroup;
            if (fsData.md.inodesCount % fsData.md.inodesPerGroup != 0)
                inodesCount = fsData.md.inodesCount % fsData.md.inodesPerGroup;
        }
        cout << "GROUP," <<  groupNumber << "," << blocksCount << "," << fsData.md.inodesPerGroup <<
            "," << groupDescs[i].bg_free_blocks_count << "," << groupDescs[i].bg_free_inodes_count << "," << groupDescs[i].bg_block_bitmap <<
            "," << groupDescs[i].bg_inode_bitmap << "," << groupDescs[i].bg_inode_table << endl;

        // cerr << blocksCount << " " << inodesCount << endl;
        readBitmap(fsData, groupDescs[i].bg_block_bitmap, blocksCount, groupNumber, 0, groupDescs[i].bg_inode_table);
        readBitmap(fsData, groupDescs[i].bg_inode_bitmap, inodesCount, groupNumber, 1, groupDescs[i].bg_inode_table);
    }
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "Error Encountered: Incorrept option count: %d.\n"
            "Usage: %s EXT2_image\n", argc, argv[0]);
        fflush(stderr);
        _exit(EXIT_BAD_ARGUMENTS);
    }
    
    struct extrapolatedData fsData;
    if ((fsData.imgFD = open(argv[1], O_RDONLY)) == -1)
    {
        fprintf(stderr, "Error Encountered: EXT2 image doesn't exist: %s.\n"
            "Usage: %s EXT2_image\n", argv[1], argv[0]);
        fflush(stderr);
        _exit(EXIT_BAD_ARGUMENTS);
    }
    
    readSuperBlock(fsData);
    readGroupDescriptors(fsData);

    return EXIT_SUCCESS;
}