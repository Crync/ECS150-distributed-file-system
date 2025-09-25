#include <iostream>
#include <string>
#include <vector>
#include <assert.h>

#include "LocalFileSystem.h"
#include "ufs.h"
#include <string.h>

using namespace std;
#define SET_BIT(BF, N) BF |= ((uint32_t) 0x01 << N)
#define CLR_BIT(BF, N) BF &= ~((uint32_t) 0x01 << N)
#define IS_BIT_SET(BF, N) ((BF >> N) & 0x1)
//helper functions -> lookup -> stat -> read -> ds3ls
LocalFileSystem::LocalFileSystem(Disk *disk) {
  this->disk = disk;
}

void LocalFileSystem::readSuperBlock(super_t *super) {
    vector<char> tempBuffer(UFS_BLOCK_SIZE);
    disk->readBlock(0, tempBuffer.data());
    memcpy(super, tempBuffer.data(), sizeof(super_t));
}

void LocalFileSystem::readInodeBitmap(super_t *super, unsigned char *inodeBitmap) { //all in number of blocks
      disk->readBlock(super->inode_bitmap_addr, inodeBitmap);
}

void LocalFileSystem::writeInodeBitmap(super_t *super, unsigned char *inodeBitmap) {
    disk->writeBlock(super->inode_bitmap_addr, inodeBitmap);
}

void LocalFileSystem::readDataBitmap(super_t *super, unsigned char *dataBitmap) {
    for (int i =0; i<super->data_bitmap_len;i++){ //all in number of blocks
      disk->readBlock(super->data_bitmap_addr +i, dataBitmap+(i*UFS_BLOCK_SIZE));
    }
}

void LocalFileSystem::writeDataBitmap(super_t *super, unsigned char *dataBitmap) {
for (int i =0; i<super->data_bitmap_len;i++){ //all in number of blocks
      disk->writeBlock(super->data_bitmap_addr +i, dataBitmap+(i*UFS_BLOCK_SIZE));
    }
}
// vector<unsigned char> inodeBitmap(UFS_BLOCK_SIZE);

void LocalFileSystem::readInodeRegion(super_t *super, inode_t *inodes) {
    vector<char> tempBuffer(UFS_BLOCK_SIZE);
    for (int i = 0; i < super->inode_region_len; i++) { // all in number of blocks
        disk->readBlock(super->inode_region_addr + i, tempBuffer.data());
        memcpy(reinterpret_cast<unsigned char*>(inodes) + (i * UFS_BLOCK_SIZE), tempBuffer.data(), UFS_BLOCK_SIZE);
    }
}


void LocalFileSystem::writeInodeRegion(super_t *super, inode_t *inodes) {
for (int i =0; i<super->inode_region_len;i++){ //all in number of blocks
      disk->writeBlock(super->inode_region_addr +i, inodes+(i*UFS_BLOCK_SIZE));
    }
}

int LocalFileSystem::lookup(int parentInodeNumber, string name) {
  super_t super;
  readSuperBlock(&super);//get inode to super
  // vector<inode_t> inodes(super.num_inodes);
  vector<unsigned char> inodeBitmap(UFS_BLOCK_SIZE);
  readInodeBitmap(&super, inodeBitmap.data());

  inode_t *inodes = new inode_t[super.num_inodes];
  readInodeRegion(&super, inodes);
  if (parentInodeNumber < 0 || parentInodeNumber >= super.num_inodes||!IS_BIT_SET(inodeBitmap[int(parentInodeNumber/8)],(parentInodeNumber%8))) {//not exist InodeNumber
        delete[] inodes;
        return -EINVALIDINODE;
    }

  inode_t parentInode = inodes[parentInodeNumber];
  if (parentInode.type == 1){
      return -EINVALIDINODE;
  }
  // int offset = sizeof(parentInode) * parentInodeNumber;//calculate offset
  int blocks = parentInode.size / UFS_BLOCK_SIZE;
            if ((parentInode.size % UFS_BLOCK_SIZE) != 0) {
                  blocks += 1;
              }
  for(int i=0;i<blocks;i++){
        dir_ent_t *entry = new dir_ent_t[UFS_BLOCK_SIZE/sizeof(dir_ent_t)];
        disk->readBlock(parentInode.direct[i], entry);

        for(int j = 0, k = 0; j < 4096/32 && k<parentInode.size; j++){//loop through all blocks
                if (entry[j].inum < 0) {
                    continue;
                }
                k+=32;
                if (strcmp(entry[j].name, name.c_str()) == 0) {
                  int currentinode = entry[j].inum;
                  delete[] entry;
                  delete[] inodes;
                  return currentinode;  
        
        }
        
    }
    delete[] entry;
  }
  delete[] inodes;
  return -ENOTFOUND;
}

int LocalFileSystem::stat(int inodeNumber, inode_t *inode) {
 //first find the inodeNumber 
  super_t super;
  readSuperBlock(&super);
  inode_t *inodes = new inode_t[super.num_inodes];
  readInodeRegion(&super, inodes);
  vector<unsigned char> inodeBitmap(UFS_BLOCK_SIZE);
  readInodeBitmap(&super, inodeBitmap.data());
  if (inodeNumber < 0 || inodeNumber >= super.num_inodes||!IS_BIT_SET(inodeBitmap[inodeNumber/8],inodeNumber%8)){//not exist InodeNumber
        delete[] inodes;
        return -EINVALIDINODE;
    }
  *inode = inodes[inodeNumber];
    
  // inode.
  delete[] inodes;
  return 0;
}

int LocalFileSystem::read(int inodeNumber, void *buffer, int size) {
  super_t super;
  readSuperBlock(&super);//get inode to super
  inode_t *inodes = new inode_t[super.num_inodes];
  readInodeRegion(&super, inodes);
  vector<unsigned char> inodeBitmap(UFS_BLOCK_SIZE);
  readInodeBitmap(&super, inodeBitmap.data());
  inode_t Inode = inodes[inodeNumber];
  if (inodeNumber < 0 || inodeNumber >= super.num_inodes||!IS_BIT_SET(inodeBitmap[inodeNumber/8],inodeNumber%8)) {//not exist InodeNumber
        delete[] inodes;
        return -EINVALIDINODE;
  }
  if(size<0 ||size >Inode.size){//or Inodesize?
    delete[] inodes;
    return -EINVALIDSIZE;
  }
  if(size >Inode.size){
    size = Inode.size;
  }
    int blocks = Inode.size / UFS_BLOCK_SIZE;
            if ((Inode.size % UFS_BLOCK_SIZE) != 0) {
                  blocks += 1;
              }
  int bytesRead = 0;
  vector<char> tempBuffer(size);
  for(int i=0;i<blocks && bytesRead < size;i++){
    if (Inode.direct[i] > 0) {
            int blockNumber = Inode.direct[i];
            vector<char> blockBuffer(UFS_BLOCK_SIZE);
            disk->readBlock(blockNumber, blockBuffer.data());
            int bytesToRead = min(UFS_BLOCK_SIZE, size - bytesRead);
            memcpy(static_cast<char*>(buffer) + bytesRead, blockBuffer.data(), bytesToRead);
            bytesRead += bytesToRead;
        }
    }
  delete[] inodes;
  return bytesRead;
}
/* Bitfield manipulation */

int LocalFileSystem::create(int parentInodeNumber, int type, string name) {
    // update parent inode'datablock, create new inode with its datablocks
    // update inode map, update datamap
    super_t super;
    readSuperBlock(&super);
    vector<inode_t> inodes(super.num_inodes);
    readInodeRegion(&super, inodes.data());
    vector<unsigned char> inodeBitmap(UFS_BLOCK_SIZE);
    readInodeBitmap(&super, inodeBitmap.data());
    // inode_t inodes[inode_region_len * UFS_BLOCK_SIZE / sizeof(inode_t)];
    if (inodes[parentInodeNumber].type != UFS_DIRECTORY){
      return -EINVALIDTYPE;
    }
    if (parentInodeNumber < 0 || parentInodeNumber >= super.num_inodes||!IS_BIT_SET(inodeBitmap[parentInodeNumber/8],parentInodeNumber%8)) {//not exist InodeNumber
        return -EINVALIDINODE;
  }
    if (name.size() > 28){
      return -EINVALIDNAME;
    }
    if (name == "." || name == ".."){
      return -EINVALIDNAME;
    }
    int Inum = lookup(parentInodeNumber,name);
    if (Inum >=0){
        if (inodes[Inum].type !=type){
            return -EINVALIDTYPE;
        }
      return 0;//already created
    }
    int freeInode = -1;
    for (int i = 0; i < super.num_inodes; i++) {
            if (!IS_BIT_SET(inodeBitmap[i/8],i%8)) {
                freeInode = i;
                break;    
        }
    }
    if (freeInode == -1) {
        return -ENOTENOUGHSPACE;
    }
    // setinode map,round down
    SET_BIT(inodeBitmap[freeInode / 8], (freeInode % 8));
    // inodeBitmap[freeInode / 8] |= (1 << (freeInode % 8));
    
    
    int data_pos = inodes[parentInodeNumber].direct[0];//it could be in second
    dir_ent_t *entry = new dir_ent_t[UFS_BLOCK_SIZE/sizeof(dir_ent_t)];
    disk->readBlock(data_pos, entry);
    for (unsigned int i = 0; i < UFS_BLOCK_SIZE / sizeof(dir_ent_t); i++) {
          if(entry[i].inum == -1){
              entry[i].inum = freeInode;
              strcpy(entry[i].name, name.c_str());
              disk->writeBlock(data_pos, entry); // Write back changes
              inodes[parentInodeNumber].size+=32;
              break;
          }
    }
    delete[] entry;
    // till now, parentINode has updated.
    writeInodeBitmap(&super, inodeBitmap.data());
    //updated for curinode
    inodes[freeInode].type = type;
    inodes[freeInode].size = 0;//should be 0
    vector<unsigned char> dataBitmap(UFS_BLOCK_SIZE);
    readDataBitmap(&super, dataBitmap.data());
    int freebit = -1;
    for (int i = 0; i < super.num_data; i++) {//use freebit in data map
            if (!IS_BIT_SET(dataBitmap[i/8],i%8)) {
                freebit = i;
                break;    
        }
    }
    if (freebit == -1) {
        return -ENOTENOUGHSPACE;
    }
    if (type ==UFS_DIRECTORY){
      inodes[freeInode].size = 64;
      vector<dir_ent_t> blockBuffer(UFS_BLOCK_SIZE);
      blockBuffer[0].inum = freeInode;
      blockBuffer[1].inum = parentInodeNumber;
      strcpy(blockBuffer[0].name, ".");
      strcpy(blockBuffer[1].name, "..");
      for(int i = 2;i< 4096/32;i++){
          blockBuffer[i].inum = -1;
      }
      disk->writeBlock(freebit+super.data_region_addr, blockBuffer.data());
    }
    // set data map,round down
    SET_BIT(dataBitmap[freebit / 8], (freebit % 8));
    // dataBitmap[freeInode / 8] |=(1 << (freeInode % 8));
    inodes[freeInode].direct[0] = freebit+super.data_region_addr;
    writeInodeRegion(&super, inodes.data());
    writeDataBitmap(&super, dataBitmap.data());

        
    return 0;
}

int LocalFileSystem::write(int inodeNumber, const void *buffer, int size) {
    //only write to file, and inodemap is not changed, datamap is changed, 
    // direct of that inode changed.and datablocks changed
    super_t super;
    readSuperBlock(&super);
    vector<unsigned char> inodeBitmap(UFS_BLOCK_SIZE);
    readInodeBitmap(&super, inodeBitmap.data());
    vector<inode_t> inodes(super.num_inodes);
    readInodeRegion(&super, inodes.data());
    vector<unsigned char> dataBitmap(UFS_BLOCK_SIZE);
    readDataBitmap(&super, dataBitmap.data());
    if (inodeNumber < 0 || inodeNumber >= super.num_inodes||!IS_BIT_SET(inodeBitmap[inodeNumber/8],inodeNumber%8)) {
        return -EINVALIDINODE;
    }

    inode_t inode = inodes[inodeNumber];
    if (inode.type== UFS_DIRECTORY){
            return -EINVALIDTYPE;
    }//not valid type
    int cur_blocks = inode.size / UFS_BLOCK_SIZE;
            if ((inode.size % UFS_BLOCK_SIZE) != 0) {
                  cur_blocks += 1;
              }
    int blocks_to_write = size / UFS_BLOCK_SIZE;
            if ((size % UFS_BLOCK_SIZE) != 0) {
                  blocks_to_write += 1;
              }

    //get what to write
    
    int bytesWritten = 0;
    // IS_BIT_SET(dataBitmap[i],j)
    // SET_BIT(dataBitmap[freebit / 8], (freebit % 8));
    for (int i = 0; i < blocks_to_write && bytesWritten < size; i++) {
        if (i>(cur_blocks-1)) {//need to create new block, assign a new block
            // Allocate a new block
            int freeBlock = -1;
            for (int j = 0; j < super.data_region_len; j++) {
                if (!IS_BIT_SET(dataBitmap[int(j/8)],(j%8))) {// find a free spot
                    freeBlock = j;
                    break;
                }
            }
            if (freeBlock == -1) {
                // havent updated yet 
                writeInodeRegion(&super, inodes.data());
                writeDataBitmap(&super, dataBitmap.data());
                return bytesWritten;//no more space
            }
            SET_BIT(dataBitmap[freeBlock / 8], (freeBlock % 8));
            // dataBitmap[freeBlock / 8] |= (1 << (freeBlock % 8));
            inodes[inodeNumber].direct[i] = super.data_region_addr + freeBlock;
        }
        // Write data to the block
        vector<char> blockBuffer(UFS_BLOCK_SIZE);
        int bytesToWrite = min(UFS_BLOCK_SIZE, size - bytesWritten);
        memcpy(blockBuffer.data(), static_cast<const char*>(buffer) + bytesWritten, bytesToWrite);
        disk->writeBlock(inodes[inodeNumber].direct[i], blockBuffer.data());
        bytesWritten += bytesToWrite;
    }
    for (int i = blocks_to_write; i < cur_blocks; i++) {
        if (inodes[inodeNumber].direct[i] != 0) {
            CLR_BIT(dataBitmap[(inode.direct[i]-super.data_region_addr) / 8], ((inode.direct[i]-super.data_region_addr) % 8));
            inodes[inodeNumber].direct[i] = -1;
        }
    }
    
    inodes[inodeNumber].size = bytesWritten;
    //update all when everything finished
    writeInodeRegion(&super, inodes.data());
    writeDataBitmap(&super, dataBitmap.data());
    return bytesWritten;
}

int LocalFileSystem::unlink(int parentInodeNumber, string name) {
    super_t super;
    readSuperBlock(&super);
    vector<inode_t> inodes(super.num_inodes);
    readInodeRegion(&super, inodes.data());
    vector<unsigned char> dataBitmap(UFS_BLOCK_SIZE);
    readDataBitmap(&super, dataBitmap.data());
    vector<unsigned char> inodeBitmap(UFS_BLOCK_SIZE);
    readInodeBitmap(&super, inodeBitmap.data());
    if (name.size() > 28){
      return -EINVALIDNAME;
    }
    if (parentInodeNumber < 0 || !IS_BIT_SET(inodeBitmap[int(parentInodeNumber/8)],(parentInodeNumber%8))) {
        return -EINVALIDINODE;
    }
    inode_t parinode = inodes[parentInodeNumber];
    if (parinode.type !=UFS_DIRECTORY){
        return -EINVALIDTYPE;
    }
    if (name == "." || name == ".."){
      return -EUNLINKNOTALLOWED;
    }
    int Inum = lookup(parentInodeNumber,name);
    if (Inum <0){
        return 0;
        }
    inode_t curinode = inodes[Inum];
    if(curinode.type == UFS_DIRECTORY){//if it is a directory
        if (curinode.size>64){//not empty
          return -EDIRNOTEMPTY;
        }
        CLR_BIT(dataBitmap[(curinode.direct[0]-super.data_region_addr) / 8], (curinode.direct[0]-super.data_region_addr) % 8);
        //this is for empty dirtory
    }else{//it is a file
      int cur_blocks = curinode.size / UFS_BLOCK_SIZE;
            if ((curinode.size % UFS_BLOCK_SIZE) != 0) {
                  cur_blocks += 1;
              }
      for (int j = 0; j < cur_blocks; ++j) {
            CLR_BIT(dataBitmap[((curinode.direct[j]-super.data_region_addr) / 8)], (curinode.direct[j]-super.data_region_addr) % 8); 
             //do we need to Clear the direct pointer?
              }
    }
      CLR_BIT(inodeBitmap[Inum / 8], Inum % 8);
      //Inode cleared,databitmap undated
      //do we need to update that removed Inode?

    dir_ent_t *entry = new dir_ent_t[UFS_BLOCK_SIZE/sizeof(dir_ent_t)];
    disk->readBlock(parinode.direct[0], entry);
    for (int i=0;i<(4096/32);i++){
      if (entry[i].inum == Inum){//find it delete it
            inodes[parentInodeNumber].size -=32;
            entry[i].inum = -1;
            break;
      }
    }
    disk->writeBlock(parinode.direct[0], entry);
    writeInodeRegion(&super, inodes.data());
    writeDataBitmap(&super, dataBitmap.data());
    writeInodeBitmap(&super, inodeBitmap.data());
    delete[] entry;
    return 0;
}

