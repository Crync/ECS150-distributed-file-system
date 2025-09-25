#include <iostream>
#include <string>
#include <algorithm>
#include <cstring>

#include "LocalFileSystem.h"
#include "Disk.h"
#include "ufs.h"

using namespace std;

// ./ds3cat tests/disk_images/a.img 3
int main(int argc, char *argv[]) {
  if (argc != 3) {
    cerr << argv[0] << ": diskImageFile inodeNumber" << endl;
    return 1;
  }

  // Parse command line arguments
  
  Disk *disk = new Disk(argv[1], UFS_BLOCK_SIZE);
  LocalFileSystem *fileSystem = new LocalFileSystem(disk);
  int inodeNumber = stoi(argv[2]);
  inode_t inode;
    if (fileSystem->stat(inodeNumber, &inode) < 0) {
        // printFileError();
    }

    if (inode.type != UFS_REGULAR_FILE) {
        cerr << "Error reading file" << endl;
        exit(1);
    }

    // Print file block numbers
    int blocks = inode.size / UFS_BLOCK_SIZE;
            if ((inode.size % UFS_BLOCK_SIZE) != 0) {
                  blocks += 1;
              }
    if (blocks==0){
      blocks = 1;
    }
    cout << "File blocks" << endl;
    for (int i = 0; i < blocks; i++) {

            cout << inode.direct[i] << endl;
        
    }
    cout << endl;

    // Print file data
    cout << "File data" << endl;
    vector<char> buffer(inode.size);
    for (int i = 0; i < blocks; i++) {
        if (inode.direct[i] != 0) {
          fileSystem->read(inodeNumber, buffer.data(), inode.size);
    }
    }
    cout.write(buffer.data(), inode.size);

    delete fileSystem;
    delete disk;

  return 0;
}
