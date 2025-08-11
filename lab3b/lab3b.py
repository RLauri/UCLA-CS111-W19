#!/bin/python

import csv
import re
import sys
from pathlib import Path


class file_parser:
    def __init__(self, fileName):
        # data objects user in parsing and checking the file
        self.fileName = fileName
        self.csvData = []
        self.freeInodes = []
        self.freeBlocks = []
        self.reservedInodes = []
        self.direntData = []
        self.inodeDirData = {}
        self.groupData = {"firstInode": 0, "set": False}
        self.superBlockData = {
            "blockCount": 0,
            "inodeCount": 0,
            "firstUnreservedInode": 0,
            "set": False,
        }
        self.returnStatus = 0
        self.inodeMap = []
        self.blockMap = []
        self.dirInodeNums = []
        self.indirectRefs = []

    def foundInconsistencies(self):
        self.returnStatus = 2

    def getReturnStatus(self):
        return self.returnStatus

    def set_grout_data(self, firstInode):
        # only one group cylinder in test cases
        self.groupData["firstInode"] = int(firstInode)
        self.groupData["set"] = True

    def addDirent(self, parentInodeNum, refInodeNum, name):
        direntData = {
            "parentInodeNum": int(parentInodeNum),
            "refInodeNum": int(refInodeNum),
            "name": name,
        }
        self.direntData.append(direntData)

    def add_reserved_inode(self, inodeNum, fileType, mode, linkCount, blockPointers):
        inodeData = {
            "inodeNum": int(inodeNum),
            "fileType": fileType,
            "mode": int(mode),
            "linkCount": int(linkCount),
            "blockPointers": blockPointers,
        }
        # adds an addition structure intended to be used for parent checking
        if fileType == "d":
            dirData = {"parent": 0, "self": 0}
            self.inodeDirData[int(inodeNum)] = dirData
            self.dirInodeNums.append(int(inodeNum))
        self.reservedInodes.append(inodeData)

    def add_free_inode(self, freeInodeNum):
        self.freeInodes.append(int(freeInodeNum))

    def add_free_block(self, freeBlockNum):
        self.freeBlocks.append(int(freeBlockNum))

    def store_super_block(self, blockCount, inodeCount, firstUnreservedInode):
        self.superBlockData["blockCount"] = int(blockCount)
        self.superBlockData["inodeCount"] = int(inodeCount)
        self.superBlockData["firstUnreservedInode"] = int(firstUnreservedInode)
        self.superBlockData["set"] = True

    def checkFilename(self):
        if bool(re.search(".csv$", self.fileName)) == False:
            print(
                "Error: program requires one argument exactly, a CVS file to process\n\nUsage: ./lab3b FILE.csv",
                file=sys.stderr,
            )
            sys.exit(1)

    def open_file(self):
        self.checkFilename()
        with open(self.fileName, newline="") as csvFile:
            self.csvData = list(csv.reader(csvFile, delimiter=",", quotechar="'"))

    def addIndirectReference(self, referencedBlock):
        self.indirectRefs.append(int(referencedBlock))

    def store_file(self):
        self.open_file()
        # stores all necessary data
        for row in self.csvData:
            if row[0] == "SUPERBLOCK":
                self.store_super_block(row[1], row[2], row[7])
            elif row[0] == "IFREE":
                self.add_free_inode(row[1])
            elif row[0] == "BFREE":
                self.add_free_block(row[1])
            elif row[0] == "INODE":
                if row[2] == "f" or row[2] == "d":
                    self.add_reserved_inode(row[1], row[2], row[3], row[6], row[12:27])
                else:
                    self.add_reserved_inode(row[1], row[2], row[3], row[6], [None])
            elif row[0] == "DIRENT":
                self.addDirent(row[1], row[3], row[6])
            elif row[0] == "GROUP":
                self.set_grout_data(row[8])
            elif row[0] == "INDIRECT":
                self.addIndirectReference(row[5])

    def perform_checks(self):
        # both of these are necessary to finish parsing, so they lead to a fatal error if not present in CSV
        if self.superBlockData["set"] == False:
            print(
                "Error: couldn't find superblock data in CSV file input",
                file=sys.stderr,
            )
            sys.exit(1)
        if self.groupData["set"] == False:
            print(
                "Error: couldn't find cylinder group data in CSV file input",
                file=sys.stderr,
            )
            sys.exit(1)
        self.check_inode_allocations()
        self.parse_dirents()
        self.check_block_consistency()

    # simple function used for block consistency error messages to determine which directness level we're at
    def getIndirectness(self, offset):
        # used to determine offset (set amounts for double and triple indirects) and potential error messages
        if offset < 12:
            # print(int(offset))
            return [offset, ""]
        elif offset == 12:
            return [offset, "INDIRECT "]
        elif offset == 13:
            return [268, "DOUBLE INDIRECT "]
        else:  # range only goes to 14 so it's a triple indirect offset
            return [65804, "TRIPLE INDIRECT "]

    def check_block_consistency(self):
        firstInode = self.groupData["firstInode"]
        inodeCount = self.superBlockData["inodeCount"]
        dataBlockStart = firstInode + inodeCount
        # firstNonReservedInode = self.superBlockData["firstUnreservedInode"]
        dataBlockCount = self.superBlockData["blockCount"] - dataBlockStart

        self.blockMap = [None] * dataBlockCount
        for blockNum in self.freeBlocks:
            # all blocks that aren't data should be allocated
            if blockNum < dataBlockStart:
                print("ALLOCATED BLOCK {0} ON FREELIST".format(blockNum))
                self.foundInconsistencies()
            else:
                self.blockMap[blockNum - dataBlockStart] = 1
        for ref in self.indirectRefs:
            # referenced but also free
            if self.blockMap[ref - dataBlockStart] == 1:
                print("ALLOCATED BLOCK {0} ON FREELIST".format(ref))
                self.foundInconsistencies()
            self.blockMap[ref - dataBlockStart] = 3

        blockReferences = {}
        for inode in self.reservedInodes:
            # only file and directory inodes contain block pointers
            if inode["fileType"] != "f" and inode["fileType"] != "d":
                continue
            # block pointers run from 0 to 14 0-indexed
            for i in range(0, 15):
                intBlockPtr = int(inode["blockPointers"][i])
                if intBlockPtr == 0:  # unused block pointer
                    continue
                # checks for invalid blocks
                if intBlockPtr < 0 or intBlockPtr > self.superBlockData["blockCount"]:
                    indirectness = self.getIndirectness(i)
                    print(
                        "INVALID {0}BLOCK {1} IN INODE {2} AT OFFSET {3}".format(
                            indirectness[1],
                            intBlockPtr,
                            inode["inodeNum"],
                            indirectness[0],
                        )
                    )
                    self.foundInconsistencies()
                    continue
                # checks for reserved pointers
                if intBlockPtr < firstInode:
                    indirectness = self.getIndirectness(i)
                    print(
                        "RESERVED {0}BLOCK {1} IN INODE {2} AT OFFSET {3}".format(
                            indirectness[1],
                            intBlockPtr,
                            inode["inodeNum"],
                            indirectness[0],
                        )
                    )
                    self.foundInconsistencies()
                if (
                    intBlockPtr >= dataBlockStart
                    and self.blockMap[intBlockPtr - dataBlockStart] == 1
                ):
                    # print(intBlockPtr - dataBlockStart)
                    print("ALLOCATED BLOCK {0} ON FREELIST".format(intBlockPtr))
                    self.foundInconsistencies()
                else:
                    # marks it as allocated
                    self.blockMap[intBlockPtr - dataBlockStart] = 2
                    indirectness = self.getIndirectness(i)
                    # stores references for double reference check
                    if intBlockPtr in blockReferences:
                        blockReferences[intBlockPtr].append(
                            [indirectness[0], indirectness[1], inode["inodeNum"]]
                        )
                    else:
                        blockReferences[intBlockPtr] = [
                            [indirectness[0], indirectness[1], inode["inodeNum"]]
                        ]

        # enumerates through lists of references to see if blocks are referenced multipl times
        for key in blockReferences.keys():
            # no parsing needed if only one reference
            if len(blockReferences[key]) == 1:
                continue
            else:
                self.foundInconsistencies()
                for ref in blockReferences[key]:
                    print(
                        "DUPLICATE {0}BLOCK {1} IN INODE {2} AT OFFSET {3}".format(
                            ref[1], key, ref[2], ref[0]
                        )
                    )

        # prints out any valid data block not marked as free or allocated
        i = dataBlockStart
        for block in self.blockMap:
            if block == None:
                print("UNREFERENCED BLOCK", i)
                self.foundInconsistencies()
            i += 1

    def check_inode_allocations(self):
        # adds 1 to count account for range difference
        self.inodeMap = [None] * (
            self.superBlockData["inodeCount"]
            - self.superBlockData["firstUnreservedInode"]
            + 1
        )
        # free inodes are marked as 1 to note that they were found in the bitmap
        for inodeNum in self.freeInodes:
            if inodeNum == 2 and self.superBlockData["firstUnreservedInode"] > 2:
                print("ALLOCATED INODE 2 ON FREELIST")
                self.foundInconsistencies()
            else:
                self.inodeMap[
                    inodeNum - self.superBlockData["firstUnreservedInode"]
                ] = 1
        # checks inodes with INODE rows for allocation and checks for inconsistencies if so
        for inode in self.reservedInodes:
            if inode["mode"] != 0 and inode["linkCount"] != 0:
                # print(inode["inodeNum"])
                if (
                    self.inodeMap[
                        inode["inodeNum"] - self.superBlockData["firstUnreservedInode"]
                    ]
                    == 1
                ):
                    print("ALLOCATED INODE %d ON FREELIST" % inode["inodeNum"])
                    self.foundInconsistencies()
                elif inode["inodeNum"] != 2:
                    self.inodeMap[
                        inode["inodeNum"] - self.superBlockData["firstUnreservedInode"]
                    ] = 2
        # checks that all nonreserved inodes have been accounted for
        i = self.superBlockData["firstUnreservedInode"]
        for inode in self.inodeMap:
            # print(inode)
            if inode == None:
                print("UNALLOCATED INODE %d NOT ON FREELIST" % i)
                self.foundInconsistencies()
            i += 1

    def parse_dirents(self):
        # dict of actual link counts for comparison
        actualLinkCount = {}
        for dirent in self.direntData:
            # accidentally created this error, not defined as an issue to check for but creates indexing errors
            if dirent["parentInodeNum"] > self.superBlockData["inodeCount"]:
                print(
                    "Error: undefined behavior in spec, parent inode {0} of dir entry too large".format(
                        dirent["parentInodeNum"], file=sys.stderr
                    )
                )
                sys.exit(1)
            # finding invalid inodes, greated than inode num or less than 1
            if dirent["refInodeNum"] > self.superBlockData["inodeCount"] or dirent["refInodeNum"] < 1:
                print(
                    "DIRECTORY INODE {0} NAME '{1}' INVALID INODE {2}".format(
                        dirent["parentInodeNum"], dirent["name"], dirent["refInodeNum"]
                    )
                )
                self.foundInconsistencies()
            elif (
                self.inodeMap[
                    dirent["refInodeNum"] - self.superBlockData["firstUnreservedInode"]
                ]
                != 2
            ):
                print(
                    "DIRECTORY INODE {0} NAME '{1}' UNALLOCATED INODE {2}".format(
                        dirent["parentInodeNum"], dirent["name"], dirent["refInodeNum"]
                    )
                )
                self.foundInconsistencies()
            else:
                if dirent["refInodeNum"] in actualLinkCount:
                    actualLinkCount[dirent["refInodeNum"]] += 1
                else:
                    actualLinkCount[dirent["refInodeNum"]] = 1
                if dirent["name"] == ".":
                    tempDict1 = self.inodeDirData[dirent["parentInodeNum"]]
                    tempDict1["self"] = dirent["refInodeNum"]
                    self.inodeDirData[dirent["parentInodeNum"]] = tempDict1
                elif dirent["name"] == "..":
                    tempDict1 = self.inodeDirData[dirent["parentInodeNum"]]
                    tempDict1["parent"] = dirent["refInodeNum"]
                    self.inodeDirData[dirent["parentInodeNum"]] = tempDict1
        for inode in self.reservedInodes:
            if inode["inodeNum"] in actualLinkCount:
                if inode["linkCount"] != actualLinkCount[inode["inodeNum"]]:
                    print(
                        "INODE {0} HAS {1} LINKS BUT LINKCOUNT IS {2}".format(
                            inode["inodeNum"],
                            actualLinkCount[inode["inodeNum"]],
                            inode["linkCount"],
                        )
                    )
                    self.foundInconsistencies()
            elif inode["linkCount"] != 0:
                print(
                    "INODE {0} HAS 0 LINKS BUT LINKCOUNT IS {1}".format(
                        inode["inodeNum"], inode["linkCount"]
                    )
                )
                self.foundInconsistencies()
        for inodeNum in self.dirInodeNums:
            data = self.inodeDirData[inodeNum]
            if data["self"] != inodeNum:
                print(
                    "DIRECTORY INODE {0} NAME '.' LINK TO INODE {1} SHOULD BE {0}".format(
                        inodeNum, data["self"]
                    )
                )
                self.foundInconsistencies()
            if inodeNum == 2 and data["parent"] != 2:
                print(
                    "DIRECTORY INODE 2 NAME '..' LINK TO INODE {0} SHOULD BE 2".format(
                        data["parent"]
                    )
                )
                self.foundInconsistencies()


def main():
    # checking that one argument was provided
    if len(sys.argv) != 2:
        print(
            "Error: program requires one argument exactly, a CVS file to process\n\nUsage: ./lab3b FILE.csv",
            file=sys.stderr,
        )
        sys.exit(1)
    parser = file_parser(sys.argv[1])
    parser.open_file()
    parser.store_file()
    parser.perform_checks()
    sys.exit(parser.getReturnStatus())


if __name__ == "__main__":
    main()
