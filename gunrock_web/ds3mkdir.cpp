#include <iostream>
#include <string>
#include <vector>

#include "LocalFileSystem.h"
#include "Disk.h"
#include "ufs.h"

using namespace std;
// ./ds3mkdir tests/disk_images/a.img 2 c.txt
int main(int argc, char *argv[]) {
  if (argc != 4) {
    cerr << argv[0] << ": diskImageFile parentInode directory" << endl;
    cerr << "For example:" << endl;
    cerr << "    $ " << argv[0] << " a.img 0 a" << endl;
    return 1;
  }

  // Parse command line arguments
  
  Disk *disk = new Disk(argv[1], UFS_BLOCK_SIZE);
  LocalFileSystem *fileSystem = new LocalFileSystem(disk);
  int parentInode = stoi(argv[2]);
  string directory = string(argv[3]);
  
  inode_t parentI;
    if (fileSystem->stat(parentInode, &parentI) < 0) {
        cerr << "Error creating directory" << endl;
        exit(1);
    }
    if (parentI.type == 1) {
        cerr << "Error creating directory" << endl;
        exit(1);
    }
  int result = fileSystem->create(parentInode, UFS_DIRECTORY, directory);
    if (result < 0) {
        cerr << "Error creating directory" << endl;
        exit(1);
    }
    return 0;
}
