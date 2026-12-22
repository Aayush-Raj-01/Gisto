#include <fstream>
#include <iostream>
#include <cstdint>
#include <string>
#include <sstream>
#include <vector>

using namespace std;

struct PartInfo{
    string filename;
    uint64_t size;
    string hash;

};

struct FolderInfo{
    uint64_t folderPartCount;
    uint64_t startPart;
    uint64_t endpart;
    vector<PartInfo> parts;
};

struct ArchiveInfo{
    string archiveName;
    uint64_t originalSize;
    uint64_t chunkSize;
    uint64_t totalParts;
    uint64_t totalFolders;
    vector<PartInfo> parts;
};

int main(){
    string line;
    while(getline(file,line));
}