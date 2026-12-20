#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <openssl/evp.h>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

struct PartInfo{
    string filename;
    uint64_t size ;
    string hash;
};
string calculateSHA256(const string &filename);
int main() {
  filesystem::create_directories("../partition");
  filesystem::create_directories("../partition/part1");

  uint64_t chunkSize = 20ULL * 1024 * 1024;
  const size_t bufferSize = 1ULL * 1024 * 1024;

  ifstream file("Project.zip", ios::binary);

  if (!file) {
    cout << "File Not found";
    return 1;
  }

  vector<PartInfo> parts;
  vector<char> buffer(bufferSize);

  uint64_t bytesWritten = 0;
  int partNumber = 1;
  int part = 1;
  ofstream output("../partition/part1/part_1.bin", ios::binary);

  if (!output) {
    cout << "Cannot Create output file";
    return 1;
  }
  int checkpoint = 0;
  while (true) {
    uint64_t remaining = chunkSize - bytesWritten;

    streamsize toRead = min(static_cast<uint64_t>(buffer.size()), remaining);

    file.read(buffer.data(), toRead);

    streamsize bytesRead = file.gcount();

    if (bytesRead == 0)
      break;

    output.write(buffer.data(), bytesRead);

    bytesWritten += bytesRead;

    cout << "Bytes read: " << bytesRead << endl;

    if (bytesWritten == chunkSize) {

      output.close();


      string hash = calculateSHA256(filename);

      if(hash.empty()){
        cerr << "Failed to hash: " << filename << endl;
        return 1;
      }

      parts.push_back({
        filename,
        filesystem::file_size(filename),
        hash
      });

      if (file.peek() == EOF)
        break;

      partNumber++;

      string filename = "../partition/part" + to_string(part) + "/part_" +
                        to_string(partNumber) + ".bin";

      output.open(filename, ios::binary);

      if (!output) {
        cout << "Cannot create next part";
        return 1;
      }
      bytesWritten = 0;
    }

    if (partNumber == checkpoint + 190) {
      checkpoint = partNumber;
      part++;
      filesystem::create_directories("../partition/part" + to_string(part));
    }
  }

  output.close();
  file.close();

  return 0;
}

string calculateSHA256(const string &filename) {
  EVP_MD_CTX *ctx = EVP_MD_CTX_new();
  EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr);

  if (!ctx)
    return "";

  ifstream file(filename, ios::binary);
  if (!file) {
    EVP_MD_CTX_free(ctx);
    return "";
  }
  vector<char> buffer(1ULL * 1024 * 1024);
  while (true) {
    file.read(buffer.data(), buffer.size());

    streamsize bytesRead = file.gcount();
    if (bytesRead == 0)
      break;

    EVP_DigestUpdate(ctx, buffer.data(), bytesRead);
  }

  unsigned char digest[EVP_MAX_MD_SIZE];
  unsigned int digestLength = 0;

  if (EVP_DigestFinal_ex(ctx, digest, &digestLength) != 1) {
    EVP_MD_CTX_free(ctx);
    return "";
  }

  EVP_MD_CTX_free(ctx);

  stringstream ss;
  for (unsigned int i = 0; i < digestLength; i++) {
    ss << hex << setw(2) << setfill('0') << static_cast<int>(digest[i]);
  }
  return ss.str();
}