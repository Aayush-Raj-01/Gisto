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

struct PartInfo {
  string filename;
  uint64_t size;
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
  string filename = "../partition/part1/part_1.bin";
  ofstream output(filename, ios::binary);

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

      if (hash.empty()) {
        cerr << "Failed to hash: " << filename << endl;
        return 1;
      }

      string relativePath =
          filesystem::relative(filename, "../partition").generic_string();

      parts.push_back({relativePath, filesystem::file_size(filename), hash});

      if (file.peek() == EOF) {
        bytesWritten = 0;
        break;
      }

      partNumber++;

      if (partNumber == checkpoint + 190) {
        checkpoint = partNumber;
        part++;
        filesystem::create_directories("../partition/part" + to_string(part));
      }
      filename = "../partition/part" + to_string(part) + "/part_" +
                 to_string(partNumber) + ".bin";

      output.open(filename, ios::binary);

      if (!output) {
        cout << "Cannot create next part";
        return 1;
      }
      bytesWritten = 0;
    }
  }

  output.close();
  if (bytesWritten > 0) {
    string hash = calculateSHA256(filename);

    if (hash.empty()) {
      cerr << "Failed to hash: " << filename << endl;
      return 1;
    }

    string relativePath =
        filesystem::relative(filename, "../partition").generic_string();

    parts.push_back({relativePath, filesystem::file_size(filename), hash});
  }
  file.close();
  ofstream metadata("../partition");
  metadata << "FORMAT_VERSION=1\n";
  metadata << "ARCHIVE_NAME=Project.zip\n";
  metadata << "ORIGINAL_SIZE=" << filesystem::file_size("Project.zip") << "\n";
  metadata << "CHUNK_SIZE=" << chunkSize << "\n";
  metadata << "TOTAL_PARTS=" <<partNumber << "\n";
  metadata << "TOTAL_FOLDERS=" <<part << "\n";
  metadata << "\n[PARTS]\n";
  metadata.close();

  int tempp = 1;
  int tempp1 = 0;
  part = 1;
  ofstream metadata("../partition/part" + to_string(part) + "manifest.txt");
  for (const auto &p : parts) {
    if (tempp == tempp1 + 190) {
      metadata.close();
      part++;
      ofstream metadata("../partition/part" + to_string(part) + "manifest.txt");

      if (!metadata) {
        cerr << "Cannot create metadata file";
        return 1;
      }

      metadata << "FORMAT_VERSION=1\n";
      metadata << "ARCHIVE_NAME=Project.zip\n";
      metadata << "ORIGINAL_SIZE=" << filesystem::file_size("Project.zip")
               << "\n";
      metadata << "CHUNK_SIZE=" << chunkSize << "\n";
      metadata << "TOTAL_PARTS=" << tempp1 << "-" << tempp << "\n";
      metadata << "\n[PARTS]\n";
      tempp1 += 190;
    }
    metadata << p.filename << "|" << p.size << "|" << p.hash << "\n";
  }
  metadata.close();

  return 0;
}

string calculateSHA256(const string &filename) {
  EVP_MD_CTX *ctx = EVP_MD_CTX_new();

  if (!ctx)
    return "";

  if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1) {
    EVP_MD_CTX_free(ctx);
    return "";
  }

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