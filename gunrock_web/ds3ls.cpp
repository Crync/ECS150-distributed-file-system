#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>
#include <sstream>
#include "shared/include/StringUtils.h"
#include "include/LocalFileSystem.h"
#include "include/Disk.h"
#include "include/ufs.h"

using namespace std;
void printError() {
    cerr << "Directory not found" << endl;
    exit(1);
}

  // Use this function with std::sort for directory entries
bool compareByName(const dir_ent_t &a, const dir_ent_t &b) {
    return std::strcmp(a.name, b.name) < 0;
}

// ./ds3ls tests/disk_images/a.img /a/b
int main(int argc, char *argv[]) {
  if (argc != 3) {
    cerr << argv[0] << ": diskImageFile directory" << endl;
    cerr << "For example:" << endl;
    cerr << "    $ " << argv[0] << " tests/disk_images/a.img /a/b" << endl;
    return 1;
  }

  // parse command line arguments

  Disk *disk = new Disk(argv[1], UFS_BLOCK_SIZE);
  LocalFileSystem *fileSystem = new LocalFileSystem(disk);
  string directory = string(argv[2]);

  // parse line
  vector<string> path;
  std::stringstream ss(directory);
  string segment;
  while (std::getline(ss, segment, '/')) {
      if (!segment.empty()) {
            path.push_back(segment);
        }
  }
//   the root inode number is 2. Thus, to begin the process, the FS reads in the
// block that contains inode number 2
   int currentInode = 0;
   if (directory !="/"){
    for (const string &component : path) {
        currentInode = fileSystem->lookup(currentInode, component);
        if (currentInode < 0) {//not exist
            printError();
        }
    }
    }
    inode_t Inode;
    if (fileSystem->stat(currentInode, &Inode) < 0) {
        printError();
    }
    if (Inode.type == UFS_DIRECTORY){//is directory
        vector<dir_ent_t> entries;
        // dir_ent_t *entries = new dir_ent_t[4096/32];
        int blocks = Inode.size / UFS_BLOCK_SIZE;
            if ((Inode.size % UFS_BLOCK_SIZE) != 0) {
                  blocks += 1;
              }

        for(int i=0;i<blocks;i++){
        //   dir_ent_t *dirEntries = new dir_ent_t[4096/32];
          vector<dir_ent_t> dirEntries(4096/32);
          disk->readBlock(Inode.direct[i], dirEntries.data());
          int Entryblocks = 4096/32 ;
          for(int j = 0, k = 0; j < Entryblocks && k<(Inode.size-i*UFS_BLOCK_SIZE); j++){//loop through all blocks
                entries.push_back(dirEntries[j]);
                k+=32;
          }
        //   delete[] dirEntries;
        }       
        sort(entries.begin(), entries.end(), compareByName);
        for (const dir_ent_t &entry : entries) {
                cout << entry.inum << "\t" << entry.name << "\n";
            }
    
    }
    else if(Inode.type == UFS_REGULAR_FILE){
          cout << currentInode << "\t" << path.back() << "\n";
    }
    else {
        printError();
    }
  return 0;
}
