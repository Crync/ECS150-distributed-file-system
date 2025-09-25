#include <iostream>
#include <string>
#include <vector>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <unistd.h>

#include "LocalFileSystem.h"
#include "Disk.h"
#include "ufs.h"

using namespace std;
// "./ds3cp tests/disk_images/a.img dthread.cpp 3"
int main(int argc, char *argv[]) {
  if (argc != 4) {
    cerr << argv[0] << ": diskImageFile src_file dst_inode" << endl;
    cerr << "For example:" << endl;
    cerr << "    $ " << argv[0] << " tests/disk_images/a.img dthread.cpp 3" << endl;
    return 1;
  }

  // Parse command line arguments

  Disk *disk = new Disk(argv[1], UFS_BLOCK_SIZE);
  LocalFileSystem *fileSystem = new LocalFileSystem(disk);
  string srcFile = string(argv[2]);
  int dstInode = stoi(argv[3]);
  int srcFd = open(srcFile.c_str(), O_RDONLY);


  off_t fileSize = lseek(srcFd, 0, SEEK_END);
  lseek(srcFd, 0, SEEK_SET);
  vector<char> buffer(fileSize);
  read(srcFd, buffer.data(), fileSize);
  close(srcFd);
  
  int writeResult = fileSystem->write(dstInode, buffer.data(), fileSize);
  if (writeResult < 0) {
        cerr << "Could not write to dst_file" << endl;
        return 1;
    }
  return 0;
}
